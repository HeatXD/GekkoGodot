#include "gekko_input.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

Ref<GekkoInput> GekkoInput::create(const Ref<GekkoInputSchema>& schema,
                                   int handle,
                                   const PackedByteArray& current,
                                   const PackedByteArray& previous) {
    Ref<GekkoInput> input;
    input.instantiate();
    input->schema = schema;
    input->handle = handle;
    input->current = current;
    input->previous = previous;
    return input;
}

bool GekkoInput::is_pressed(const StringName& action) const {
    return schema.is_valid() && schema->read_button(current, action);
}

bool GekkoInput::is_just_pressed(const StringName& action) const {
    return is_pressed(action) && !was_pressed(action);
}

bool GekkoInput::is_just_released(const StringName& action) const {
    return !is_pressed(action) && was_pressed(action);
}

int GekkoInput::get_axis(const StringName& name) const {
    if (schema.is_null()) {
        return 0;
    }

    return schema->read_axis(current, name);
}

int GekkoInput::get_handle() const {
    return handle;
}

PackedByteArray GekkoInput::get_bytes() const {
    PackedByteArray bytes = current;
    bytes.append_array(previous);
    return bytes;
}

bool GekkoInput::was_pressed(const StringName& action) const {
    return schema.is_valid() && schema->read_button(previous, action);
}

void GekkoInput::_bind_methods() {
    ClassDB::bind_method(D_METHOD("is_pressed", "action"), &GekkoInput::is_pressed);
    ClassDB::bind_method(D_METHOD("is_just_pressed", "action"), &GekkoInput::is_just_pressed);
    ClassDB::bind_method(D_METHOD("is_just_released", "action"), &GekkoInput::is_just_released);
    ClassDB::bind_method(D_METHOD("get_axis", "name"), &GekkoInput::get_axis);
    ClassDB::bind_method(D_METHOD("get_handle"), &GekkoInput::get_handle);
}
