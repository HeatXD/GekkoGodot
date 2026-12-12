#include "gekko_input_schema.h"

#include <algorithm>
#include <cmath>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/input_map.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

static const int DEFAULT_AXIS_BITS = 2;
static const int MAX_AXIS_BITS = 8;

static int axis_limit(int bits) {
    return (1 << (bits - 1)) - 1;
}

static void write_bits(PackedByteArray& bytes, int offset, int bits, uint32_t value) {
    for (int i = 0; i < bits; i++) {
        int bit = offset + i;
        if (value & (1u << i)) {
            bytes[bit / 8] = bytes[bit / 8] | uint8_t(1u << (bit % 8));
        }
    }
}

static uint32_t read_bits(const PackedByteArray& bytes, int offset, int bits) {
    uint32_t value = 0;
    for (int i = 0; i < bits; i++) {
        int bit = offset + i;
        if (bit / 8 < bytes.size() && (bytes[bit / 8] & (1u << (bit % 8)))) {
            value |= 1u << i;
        }
    }
    return value;
}

static Variant
value_for(const Dictionary& values, const StringName& name, const Variant& fallback) {
    if (values.has(name)) {
        return values[name];
    }

    return values.get(String(name), fallback);
}

static bool is_action_pressed(const StringName& action) {
    if (!InputMap::get_singleton()->has_action(action)) {
        return false;
    }

    return Input::get_singleton()->is_action_pressed(action);
}

static float action_strength(const StringName& action) {
    if (!InputMap::get_singleton()->has_action(action)) {
        return 0.0f;
    }

    return Input::get_singleton()->get_action_strength(action);
}

void GekkoInputSchema::set_buttons(const TypedArray<StringName>& value) {
    buttons = value;
    rebuild_fields();
    emit_changed();
}

TypedArray<StringName> GekkoInputSchema::get_buttons() const {
    return buttons;
}

void GekkoInputSchema::set_axes(const TypedArray<Dictionary>& value) {
    axes = value;
    rebuild_fields();
    emit_changed();
}

TypedArray<Dictionary> GekkoInputSchema::get_axes() const {
    return axes;
}

int GekkoInputSchema::get_input_size() const {
    return std::max(1, (total_bits + 7) / 8);
}

PackedByteArray GekkoInputSchema::sample(int local_index, const String& prefix) const {
    Dictionary values;
    if (!GDVIRTUAL_CALL(_sample, local_index, prefix, values)) {
        values = sample_input_map(prefix);
    }

    return pack(values);
}

PackedByteArray GekkoInputSchema::pack(const Dictionary& values) const {
    PackedByteArray bytes;
    bytes.resize(get_input_size());
    bytes.fill(0);

    for (const Field& field : fields) {
        if (!field.axis) {
            write_bits(bytes, field.offset, 1, bool(value_for(values, field.name, false)) ? 1 : 0);
            continue;
        }

        int limit = axis_limit(field.bits);
        int value = std::clamp(int(value_for(values, field.name, 0)), -limit, limit);
        write_bits(bytes, field.offset, field.bits, uint32_t(value) & ((1u << field.bits) - 1));
    }

    return bytes;
}

bool GekkoInputSchema::read_button(const PackedByteArray& input, const StringName& action) const {
    const Field* field = find_field(action);
    if (!field || field->axis) {
        return false;
    }

    return read_bits(input, field->offset, 1) != 0;
}

int GekkoInputSchema::read_axis(const PackedByteArray& input, const StringName& name) const {
    const Field* field = find_field(name);
    if (!field || !field->axis) {
        return 0;
    }

    uint32_t raw = read_bits(input, field->offset, field->bits);
    uint32_t sign_bit = 1u << (field->bits - 1);

    if (raw & sign_bit) {
        return int(raw) - int(1u << field->bits);
    }

    return int(raw);
}

void GekkoInputSchema::rebuild_fields() {
    fields.clear();
    total_bits = 0;

    for (int i = 0; i < buttons.size(); i++) {
        fields.push_back({buttons[i], StringName(), StringName(), total_bits, 1, false});
        total_bits += 1;
    }

    for (int i = 0; i < axes.size(); i++) {
        Dictionary axis = axes[i];
        int bits = std::clamp(int(axis.get("bits", DEFAULT_AXIS_BITS)), 2, MAX_AXIS_BITS);

        fields.push_back({axis.get("name", ""),
                          axis.get("negative", ""),
                          axis.get("positive", ""),
                          total_bits,
                          bits,
                          true});
        total_bits += bits;
    }
}

const GekkoInputSchema::Field* GekkoInputSchema::find_field(const StringName& name) const {
    for (const Field& field : fields) {
        if (field.name == name) {
            return &field;
        }
    }

    return nullptr;
}

Dictionary GekkoInputSchema::sample_input_map(const String& prefix) const {
    Dictionary values;

    for (const Field& field : fields) {
        if (!field.axis) {
            values[field.name] = is_action_pressed(prefix + field.name);
            continue;
        }

        float strength =
            action_strength(prefix + field.positive) - action_strength(prefix + field.negative);
        values[field.name] = int(std::round(strength * axis_limit(field.bits)));
    }

    return values;
}

void GekkoInputSchema::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_buttons", "buttons"), &GekkoInputSchema::set_buttons);
    ClassDB::bind_method(D_METHOD("get_buttons"), &GekkoInputSchema::get_buttons);
    ClassDB::bind_method(D_METHOD("set_axes", "axes"), &GekkoInputSchema::set_axes);
    ClassDB::bind_method(D_METHOD("get_axes"), &GekkoInputSchema::get_axes);
    ClassDB::bind_method(D_METHOD("get_input_size"), &GekkoInputSchema::get_input_size);
    ClassDB::bind_method(D_METHOD("sample", "local_index", "prefix"), &GekkoInputSchema::sample);
    ClassDB::bind_method(D_METHOD("pack", "values"), &GekkoInputSchema::pack);
    ClassDB::bind_method(D_METHOD("read_button", "input", "action"),
                         &GekkoInputSchema::read_button);
    ClassDB::bind_method(D_METHOD("read_axis", "input", "name"), &GekkoInputSchema::read_axis);

    ADD_PROPERTY(PropertyInfo(Variant::ARRAY,
                              "buttons",
                              PROPERTY_HINT_TYPE_STRING,
                              String::num_int64(Variant::STRING_NAME) + ":"),
                 "set_buttons",
                 "get_buttons");
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY,
                              "axes",
                              PROPERTY_HINT_TYPE_STRING,
                              String::num_int64(Variant::DICTIONARY) + ":"),
                 "set_axes",
                 "get_axes");

    GDVIRTUAL_BIND(_sample, "local_index", "prefix");
}
