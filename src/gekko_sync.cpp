#include "gekko_sync.h"

#include "gekko.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

static const char* TICK_METHOD = "_gekko_tick";
static const char* SAVE_METHOD = "_gekko_save";
static const char* LOAD_METHOD = "_gekko_load";

static bool has_property(const Object* object, const String& name) {
    TypedArray<Dictionary> list = object->get_property_list();
    for (int i = 0; i < list.size(); i++) {
        Dictionary property = list[i];
        if (String(property["name"]) == name) {
            return true;
        }
    }

    return false;
}

void GekkoSync::set_properties(const PackedStringArray& value) {
    properties = value;
    update_configuration_warnings();
}

PackedStringArray GekkoSync::get_properties() const {
    return properties;
}

void GekkoSync::set_player(int value) {
    player = value;
    update_configuration_warnings();
}

int GekkoSync::get_player() const {
    return player;
}

void GekkoSync::set_active(bool value) {
    active = value;
}

bool GekkoSync::is_active() const {
    return active;
}

void GekkoSync::tick(const Ref<GekkoInput>& input) {
    Node* entity = get_parent();
    if (entity && entity->has_method(TICK_METHOD)) {
        entity->call(TICK_METHOD, input);
    }
}

Array GekkoSync::save_state() const {
    Node* entity = get_parent();

    Array values;
    for (const String& property : properties) {
        values.push_back(entity->get(property));
    }

    Dictionary custom;
    if (entity->has_method(SAVE_METHOD)) {
        entity->call(SAVE_METHOD, custom);
    }

    Array state;
    state.push_back(active);
    state.push_back(values);
    state.push_back(custom);
    return state;
}

void GekkoSync::load_state(const Array& state) {
    Node* entity = get_parent();

    active = state[0];

    Array values = state[1];
    for (int i = 0; i < values.size() && i < properties.size(); i++) {
        entity->set(properties[i], values[i]);
    }

    if (entity->has_method(LOAD_METHOD)) {
        entity->call(LOAD_METHOD, Dictionary(state[2]));
    }
}

PackedStringArray GekkoSync::_get_configuration_warnings() const {
    PackedStringArray warnings;
    Node* entity = get_parent();

    if (!entity) {
        warnings.push_back("GekkoSync syncs its parent, so it needs one.");
        return warnings;
    }

    for (const String& property : properties) {
        if (!has_property(entity, property)) {
            warnings.push_back(
                vformat("%s has no property named \"%s\".", entity->get_name(), property));
        }
    }

    if (player >= 0 && entity->get_script() && !entity->has_method(TICK_METHOD)) {
        warnings.push_back(vformat("%s receives input for player %d but has no _gekko_tick(input).",
                                   entity->get_name(),
                                   player));
    }

    return warnings;
}

void GekkoSync::_notification(int what) {
    if (what == NOTIFICATION_ENTER_TREE || what == NOTIFICATION_EXIT_TREE) {
        Gekko::get_singleton()->notify_sync_nodes_changed();
    }
}

void GekkoSync::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_properties", "properties"), &GekkoSync::set_properties);
    ClassDB::bind_method(D_METHOD("get_properties"), &GekkoSync::get_properties);
    ClassDB::bind_method(D_METHOD("set_player", "player"), &GekkoSync::set_player);
    ClassDB::bind_method(D_METHOD("get_player"), &GekkoSync::get_player);
    ClassDB::bind_method(D_METHOD("set_active", "active"), &GekkoSync::set_active);
    ClassDB::bind_method(D_METHOD("is_active"), &GekkoSync::is_active);

    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "properties"),
                 "set_properties",
                 "get_properties");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "player", PROPERTY_HINT_RANGE, "-1,7"),
                 "set_player",
                 "get_player");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "active"), "set_active", "is_active");
}
