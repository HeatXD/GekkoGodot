#include "gekko.h"

#include "gekko_session.h"

#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/audio_stream_player2d.hpp>
#include <godot_cpp/classes/audio_stream_player3d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

Gekko* Gekko::singleton = nullptr;

static const int COSMETIC_MEMORY_TICKS = 256;

Gekko::Gekko() {
    singleton = this;
}

Gekko::~Gekko() {
    if (singleton == this) {
        singleton = nullptr;
    }
}

Gekko* Gekko::get_singleton() {
    return singleton;
}

void Gekko::set_running_session(GekkoSession* running) {
    if (session && session != running) {
        UtilityFunctions::push_error("Only one GekkoSession can run at a time. Stop the running "
                                     "one before starting another.");
    }

    session = running;
    played_cosmetics.clear();
    cosmetic_calls.clear();
}

void Gekko::clear_running_session(GekkoSession* stopped) {
    if (session == stopped) {
        session = nullptr;
    }
}

GekkoSession* Gekko::get_session() const {
    return session;
}

int Gekko::get_tick() const {
    return session ? session->get_tick() : 0;
}

bool Gekko::is_resimulating() const {
    return session && session->is_resimulating();
}

Ref<GekkoInput> Gekko::get_input(int handle) const {
    if (!require_session("get_input")) {
        return Ref<GekkoInput>();
    }

    return session->get_input(handle);
}

int64_t Gekko::randi() {
    if (!require_session("randi")) {
        return 0;
    }

    return session->get_random().next();
}

int64_t Gekko::randi_range(int64_t from, int64_t to) {
    if (!require_session("randi_range")) {
        return from;
    }

    return session->get_random().range(from, to);
}

double Gekko::randf() {
    if (!require_session("randf")) {
        return 0.0;
    }

    return session->get_random().unit();
}

Node* Gekko::play_sound(const Ref<AudioStream>& stream,
                        const Variant& position,
                        double volume_db,
                        const StringName& bus) {
    if (stream.is_null() || !claim_cosmetic(stream->get_instance_id())) {
        return nullptr;
    }

    Node* player = nullptr;
    if (position.get_type() == Variant::VECTOR2) {
        AudioStreamPlayer2D* player_2d = memnew(AudioStreamPlayer2D);
        player_2d->set_stream(stream);
        player_2d->set_volume_db(volume_db);
        player_2d->set_bus(bus);
        player_2d->set_position(position);
        player_2d->set_autoplay(true);
        player = player_2d;
    } else if (position.get_type() == Variant::VECTOR3) {
        AudioStreamPlayer3D* player_3d = memnew(AudioStreamPlayer3D);
        player_3d->set_stream(stream);
        player_3d->set_volume_db(volume_db);
        player_3d->set_bus(bus);
        player_3d->set_position(position);
        player_3d->set_autoplay(true);
        player = player_3d;
    } else {
        AudioStreamPlayer* player_flat = memnew(AudioStreamPlayer);
        player_flat->set_stream(stream);
        player_flat->set_volume_db(volume_db);
        player_flat->set_bus(bus);
        player_flat->set_autoplay(true);
        player = player_flat;
    }

    player->connect("finished", Callable(player, "queue_free"));
    default_parent()->add_child(player);
    return player;
}

Node* Gekko::spawn_effect(const Ref<PackedScene>& scene, Node* parent, const Variant& position) {
    if (scene.is_null() || !claim_cosmetic(scene->get_instance_id())) {
        return nullptr;
    }

    Node* effect = scene->instantiate();
    if (!effect) {
        return nullptr;
    }

    if (position.get_type() != Variant::NIL) {
        effect->set("position", position);
    }

    (parent ? parent : default_parent())->add_child(effect);
    return effect;
}

void Gekko::reset_physics_interpolation(Node* node) {
    if (!node) {
        return;
    }

    if (session) {
        session->reset_physics_interpolation(node);
    } else {
        node->reset_physics_interpolation();
    }
}

void Gekko::notify_sync_nodes_changed() {
    if (session) {
        session->mark_sync_nodes_changed();
    }
}

void Gekko::begin_tick(int tick) {
    cosmetic_calls.clear();

    auto end = played_cosmetics.lower_bound({tick - COSMETIC_MEMORY_TICKS, 0, 0});
    played_cosmetics.erase(played_cosmetics.begin(), end);
}

bool Gekko::claim_cosmetic(uint64_t key) {
    if (!session) {
        return true;
    }

    int call = cosmetic_calls[key]++;
    bool first_time = played_cosmetics.insert({session->get_tick(), key, call}).second;
    return first_time || !session->is_resimulating();
}

Node* Gekko::default_parent() const {
    if (session && session->get_parent()) {
        return session->get_parent();
    }

    SceneTree* tree = Object::cast_to<SceneTree>(Engine::get_singleton()->get_main_loop());
    return tree->get_root();
}

bool Gekko::require_session(const char* method) const {
    if (session) {
        return true;
    }

    UtilityFunctions::push_error(vformat("Gekko.%s() needs a running GekkoSession.", method));
    return false;
}

void Gekko::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_session"), &Gekko::get_session);
    ClassDB::bind_method(D_METHOD("get_tick"), &Gekko::get_tick);
    ClassDB::bind_method(D_METHOD("is_resimulating"), &Gekko::is_resimulating);
    ClassDB::bind_method(D_METHOD("get_input", "handle"), &Gekko::get_input);
    ClassDB::bind_method(D_METHOD("randi"), &Gekko::randi);
    ClassDB::bind_method(D_METHOD("randi_range", "from", "to"), &Gekko::randi_range);
    ClassDB::bind_method(D_METHOD("randf"), &Gekko::randf);
    ClassDB::bind_method(D_METHOD("play_sound", "stream", "position", "volume_db", "bus"),
                         &Gekko::play_sound,
                         DEFVAL(Variant()),
                         DEFVAL(0.0),
                         DEFVAL("Master"));
    ClassDB::bind_method(D_METHOD("spawn_effect", "scene", "parent", "position"),
                         &Gekko::spawn_effect,
                         DEFVAL(Variant()),
                         DEFVAL(Variant()));
    ClassDB::bind_method(D_METHOD("reset_physics_interpolation", "node"),
                         &Gekko::reset_physics_interpolation);

    ADD_PROPERTY(PropertyInfo(Variant::INT, "tick", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NONE),
                 "",
                 "get_tick");
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT,
                              "session",
                              PROPERTY_HINT_NODE_TYPE,
                              "GekkoSession",
                              PROPERTY_USAGE_NONE),
                 "",
                 "get_session");
}
