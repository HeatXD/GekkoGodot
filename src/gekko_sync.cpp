#include "gekko_sync.h"

#include "gekko.h"
#include "gekko_settings.h"

#include <godot_cpp/classes/script.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/templates/hash_set.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static const char* TICK_METHOD = "_gekko_tick";
static const char* SAVE_METHOD = "_gekko_save";
static const char* LOAD_METHOD = "_gekko_load";
static const int HISTORY_TICKS = 128;
static const char* TRANSFORM_PROPERTIES[] = {"position", "rotation", "scale"};

static bool lists_property(const TypedArray<Dictionary>& list, const String& name) {
    for (int i = 0; i < list.size(); i++) {
        Dictionary property = list[i];
        if (String(property["name"]) == name) {
            return true;
        }
    }

    return false;
}

static bool has_property(const Object* object, const String& name) {
    if (lists_property(object->get_property_list(), name)) {
        return true;
    }

    Ref<Script> script = object->get_script();
    return script.is_valid() && lists_property(script->get_script_property_list(), name);
}

void GekkoSync::set_properties(const PackedStringArray& value) {
    properties = value;
    watched_names_ready = false;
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

void GekkoSync::set_ignored(const PackedStringArray& value) {
    ignored = value;
    watched_names_ready = false;
}

PackedStringArray GekkoSync::get_ignored() const {
    return ignored;
}

void GekkoSync::tick(const Ref<GekkoInput>& input) {
    Node* entity = get_parent();
    if (!entity || !entity->has_method(TICK_METHOD)) {
        return;
    }

    if (!GekkoSettings::unsynced_detector()) {
        entity->call(TICK_METHOD, input);
        return;
    }

    Dictionary before = read_watched();
    entity->call(TICK_METHOD, input);
    check_unsynced(Gekko::get_singleton()->get_tick(), input, before);
}

Dictionary GekkoSync::read_watched() {
    Node* entity = get_parent();

    if (!watched_names_ready) {
        watched_names.clear();
        TypedArray<Dictionary> list = entity->get_property_list();
        for (int i = 0; i < list.size(); i++) {
            Dictionary property = list[i];
            String name = property["name"];
            bool script_variable = int(property["usage"]) & PROPERTY_USAGE_SCRIPT_VARIABLE;
            bool transform = false;
            for (const char* transform_property : TRANSFORM_PROPERTIES) {
                transform = transform || name == transform_property;
            }

            if ((script_variable || transform) && !properties.has(name) && !ignored.has(name)) {
                watched_names.push_back(name);
            }
        }
        watched_names_ready = true;
    }

    Dictionary values;
    for (const StringName& name : watched_names) {
        values[name] = entity->get(name);
    }
    return values;
}

void GekkoSync::check_unsynced(int frame, const Ref<GekkoInput>& input, const Dictionary& before) {
    const void* session = Gekko::get_singleton()->get_session();
    if (session != history_session) {
        history.clear();
        history_session = session;
    }

    TickRecord record;
    record.saved = save_state();
    record.input = input.is_valid() ? input->get_bytes() : PackedByteArray();
    record.watched = read_watched();

    auto previous = history.find(frame);
    if (previous != history.end() && previous->second.saved == record.saved &&
        previous->second.input == record.input) {
        for (const StringName& name : watched_names) {
            Variant after = record.watched[name];
            if (after != before[name] && after != previous->second.watched[name]) {
                report_unsynced(name);
            }
        }
    }

    history[frame] = record;
    history.erase(history.begin(), history.lower_bound(frame - HISTORY_TICKS));
}

void GekkoSync::report_unsynced(const StringName& name) const {
    static HashSet<String> reported;

    Node* entity = get_parent();
    Ref<Script> script = entity->get_script();
    String owner = script.is_valid() ? script->get_path().get_file() : String();
    if (owner.is_empty()) {
        owner = entity->get_name();
    }
    String key = owner + ":" + String(name);

    if (reported.has(key)) {
        return;
    }
    reported.insert(key);

    UtilityFunctions::push_warning(
        vformat("%s: %s changed inside _gekko_tick but is not saved. Add it to "
                "GekkoSync.properties, or to GekkoSync.ignored if it is display-only.",
                owner,
                name));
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
    ClassDB::bind_method(D_METHOD("set_ignored", "ignored"), &GekkoSync::set_ignored);
    ClassDB::bind_method(D_METHOD("get_ignored"), &GekkoSync::get_ignored);

    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "properties"),
                 "set_properties",
                 "get_properties");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "player", PROPERTY_HINT_RANGE, "-1,7,1,or_greater"),
                 "set_player",
                 "get_player");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "active"), "set_active", "is_active");

    ADD_GROUP("Debug", "");
    ADD_PROPERTY(
        PropertyInfo(Variant::PACKED_STRING_ARRAY, "ignored"), "set_ignored", "get_ignored");
}
