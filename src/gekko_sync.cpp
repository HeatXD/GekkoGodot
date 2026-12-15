#include "gekko_sync.h"

#include "gekko.h"
#include "gekko_settings.h"
#include "physics_link.h"

#include <cstring>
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

static bool warn_once(const String& key, const String& message) {
    static HashSet<String> reported;
    if (reported.has(key)) {
        return false;
    }

    reported.insert(key);
    UtilityFunctions::push_warning(message);
    return true;
}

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
    property_names.clear();
    for (const String& property : value) {
        property_names.push_back(property);
    }
    saved_bytes_current = false;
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
    if (value != active) {
        saved_bytes_current = false;
    }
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
    static const StringName tick_method = TICK_METHOD;

    Node* entity = get_parent();
    if (!entity || !entity->has_method(tick_method)) {
        return;
    }

    if (!GekkoSettings::unsynced_detector()) {
        entity->call(tick_method, input);
        return;
    }

    Dictionary before = read_watched();
    entity->call(tick_method, input);
    check_unsynced(Gekko::get_singleton()->get_tick(), input, before);
}

Dictionary GekkoSync::read_watched() {
    Node* entity = get_parent();

    if (!watched_names_ready) {
        watched_names.clear();
        bool physics_body = as_physics_link(entity);
        TypedArray<Dictionary> list = entity->get_property_list();
        for (int i = 0; i < list.size(); i++) {
            Dictionary property = list[i];
            String name = property["name"];
            bool script_variable = int(property["usage"]) & PROPERTY_USAGE_SCRIPT_VARIABLE;
            bool transform = false;
            for (const char* transform_property : TRANSFORM_PROPERTIES) {
                transform = transform || name == transform_property;
            }

            if ((script_variable || (transform && !physics_body)) && !properties.has(name) &&
                !ignored.has(name)) {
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
    StateWriter saved;
    encode_state(saved);
    record.saved.assign(saved.data(), saved.data() + saved.size());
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

String GekkoSync::owner_name() const {
    Node* entity = get_parent();
    Ref<Script> script = entity->get_script();
    String owner = script.is_valid() ? script->get_path().get_file() : String();
    return owner.is_empty() ? String(entity->get_name()) : owner;
}

void GekkoSync::report_unsynced(const StringName& name) const {
    String owner = owner_name();
    warn_once(owner + ":" + String(name),
              vformat("%s: %s changed inside _gekko_tick but is not saved. Add it to "
                      "GekkoSync.properties, or to GekkoSync.ignored if it is display-only.",
                      owner,
                      name));
}

void GekkoSync::encode_state(StateWriter& writer) const {
    static const StringName save_method = SAVE_METHOD;
    Node* entity = get_parent();

    writer.write_u8(active);
    writer.write_u16(uint16_t(property_names.size()));
    for (const StringName& property : property_names) {
        writer.write_variant(entity->get(property));
    }

    if (!entity->has_method(save_method)) {
        writer.write_u32(0);
        return;
    }

    Dictionary custom;
    entity->call(save_method, custom);
    writer.write_blob(custom.is_empty() ? PackedByteArray()
                                        : UtilityFunctions::var_to_bytes(custom));
}

void GekkoSync::write_state(StateWriter& writer, bool check_idle) {
    if (!active && saved_bytes_current) {
        if (check_idle) {
            check_idle_state();
        }
        writer.write_bytes(saved_bytes.data(), saved_bytes.size());
        return;
    }

    size_t start = writer.size();
    encode_state(writer);
    saved_bytes.assign(writer.data() + start, writer.data() + writer.size());
    saved_bytes_current = true;
}

void GekkoSync::check_idle_state() const {
    StateWriter fresh;
    encode_state(fresh);
    if (fresh.size() == saved_bytes.size() &&
        std::memcmp(fresh.data(), saved_bytes.data(), saved_bytes.size()) == 0) {
        return;
    }

    Array saved = StateCodec::decode_node(saved_bytes.data(), saved_bytes.size());
    Array now = StateCodec::decode_node(fresh.data(), fresh.size());
    Array saved_values = saved[1];
    Array now_values = now[1];

    PackedStringArray changed;
    for (int i = 0; i < now_values.size() && i < properties.size(); i++) {
        if (i >= saved_values.size() || saved_values[i] != now_values[i]) {
            changed.push_back(properties[i]);
        }
    }
    if (Dictionary(saved[2]) != Dictionary(now[2])) {
        changed.push_back("_gekko_save data");
    }

    String owner = owner_name();
    String names = String(", ").join(changed);
    warn_once(owner + ":idle:" + names,
              vformat("%s: %s changed while its GekkoSync was inactive, so rollback will undo "
                      "it. Set active = true before changing an inactive node.",
                      owner,
                      names));
}

void GekkoSync::read_state(const uint8_t* data, size_t length) {
    if (!active && saved_bytes_current && saved_bytes.size() == length &&
        std::memcmp(saved_bytes.data(), data, length) == 0) {
        return;
    }

    static const StringName load_method = LOAD_METHOD;
    Node* entity = get_parent();
    StateReader reader(data, length);

    active = reader.read_u8() != 0;
    uint16_t count = reader.read_u16();
    for (uint16_t i = 0; i < count && reader.ok(); i++) {
        Variant value = reader.read_variant();
        if (i < property_names.size()) {
            entity->set(property_names[i], value);
        }
    }

    PackedByteArray custom = reader.read_blob();
    if (entity->has_method(load_method)) {
        entity->call(load_method,
                     custom.is_empty() ? Dictionary()
                                       : Dictionary(UtilityFunctions::bytes_to_var(custom)));
    }

    saved_bytes.assign(data, data + length);
    saved_bytes_current = true;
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
    if (what == NOTIFICATION_ENTER_TREE || what == NOTIFICATION_EXIT_TREE ||
        what == NOTIFICATION_PATH_RENAMED) {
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
