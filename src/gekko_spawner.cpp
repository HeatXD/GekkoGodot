#include "gekko_spawner.h"

#include "gekko.h"

#include <algorithm>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static const char* SPAWN_METHOD = "_gekko_spawn";

Node* GekkoSpawner::spawn(const Ref<PackedScene>& scene, const Variant& data) {
    if (scene.is_null() || scene->get_path().is_empty()) {
        UtilityFunctions::push_error("GekkoSpawner can only spawn scenes saved to a file.");
        return nullptr;
    }

    Spawn spawn{String(), scene->get_path(), data.duplicate(true)};
    spawn.name = vformat("Spawn%d", next_id++);

    Node* node = instantiate(spawn);
    if (node) {
        spawns.push_back(spawn);
    }

    return node;
}

void GekkoSpawner::despawn(Node* node) {
    if (!node || node->get_parent() != this || !is_spawned(node->get_name())) {
        UtilityFunctions::push_error("GekkoSpawner can only despawn nodes it spawned.");
        return;
    }

    String name = node->get_name();
    std::erase_if(spawns, [&](const Spawn& spawn) { return spawn.name == name; });
    remove(node);
}

int GekkoSpawner::get_spawn_count() const {
    return int(spawns.size());
}

Array GekkoSpawner::save_state() const {
    Array entries;
    for (const Spawn& spawn : spawns) {
        Array entry;
        entry.push_back(spawn.name);
        entry.push_back(spawn.scene_path);
        entry.push_back(spawn.data);
        entries.push_back(entry);
    }

    Array state;
    state.push_back(next_id);
    state.push_back(entries);
    return state;
}

void GekkoSpawner::load_state(const Array& state) {
    next_id = state[0];

    std::vector<Spawn> loaded;
    Array entries = state[1];
    for (int i = 0; i < entries.size(); i++) {
        Array entry = entries[i];
        loaded.push_back({entry[0], entry[1], entry[2]});
    }

    for (const Spawn& spawn : spawns) {
        bool kept = std::any_of(loaded.begin(), loaded.end(), [&](const Spawn& other) {
            return other.name == spawn.name;
        });
        Node* node = get_node_or_null(NodePath(spawn.name));
        if (!kept && node) {
            remove(node);
        }
    }

    spawns.clear();
    for (const Spawn& spawn : loaded) {
        Node* node = get_node_or_null(NodePath(spawn.name));
        if (!node) {
            node = instantiate(spawn);
        }

        if (node) {
            move_child(node, -1);
            spawns.push_back(spawn);
        }
    }

    Gekko::get_singleton()->notify_sync_nodes_changed();
}

Node* GekkoSpawner::instantiate(const Spawn& spawn) {
    Ref<PackedScene> scene = ResourceLoader::get_singleton()->load(spawn.scene_path);
    Node* node = scene.is_valid() ? scene->instantiate() : nullptr;
    if (!node) {
        UtilityFunctions::push_error(
            vformat("GekkoSpawner could not instantiate %s.", spawn.scene_path));
        return nullptr;
    }

    node->set_name(spawn.name);
    if (node->has_method(SPAWN_METHOD)) {
        node->call(SPAWN_METHOD, spawn.data);
    }

    add_child(node);
    return node;
}

void GekkoSpawner::remove(Node* node) {
    remove_child(node);
    node->queue_free();
}

bool GekkoSpawner::is_spawned(const String& name) const {
    return std::any_of(
        spawns.begin(), spawns.end(), [&](const Spawn& spawn) { return spawn.name == name; });
}

void GekkoSpawner::_bind_methods() {
    ClassDB::bind_method(
        D_METHOD("spawn", "scene", "data"), &GekkoSpawner::spawn, DEFVAL(Variant()));
    ClassDB::bind_method(D_METHOD("despawn", "node"), &GekkoSpawner::despawn);
    ClassDB::bind_method(D_METHOD("get_spawn_count"), &GekkoSpawner::get_spawn_count);

    ADD_PROPERTY(
        PropertyInfo(Variant::INT, "spawn_count", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NONE),
        "",
        "get_spawn_count");
}
