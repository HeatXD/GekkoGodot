#include "gekko_smoothing.h"

#include "gekko.h"

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

static Vector3 to_vector3(const Vector2& value) {
    return Vector3(value.x, value.y, 0.0);
}

void GekkoSmoothing::set_visual(const NodePath& value) {
    visual = value;
    if (is_inside_tree()) {
        capture_rest_position();
    }
    update_configuration_warnings();
}

NodePath GekkoSmoothing::get_visual() const {
    return visual;
}

void GekkoSmoothing::set_blend_ticks(int value) {
    blend_ticks = MAX(value, 1);
}

int GekkoSmoothing::get_blend_ticks() const {
    return blend_ticks;
}

void GekkoSmoothing::set_snap_distance(double value) {
    snap_distance = MAX(value, 0.0);
}

double GekkoSmoothing::get_snap_distance() const {
    return snap_distance;
}

void GekkoSmoothing::set_interpolate(bool value) {
    interpolate = value;
}

bool GekkoSmoothing::is_interpolating() const {
    return interpolate;
}

Vector3 GekkoSmoothing::get_offset() const {
    return offset;
}

bool GekkoSmoothing::is_blending() const {
    return remaining_ticks > 0;
}

void GekkoSmoothing::record(int tick) {
    if (tick == presented_tick) {
        corrected_position = entity_position();
        corrected = true;
    }
}

void GekkoSmoothing::present(int tick) {
    if (remaining_ticks > 0) {
        offset -= offset / remaining_ticks;
        remaining_ticks--;
    }

    previous_position = presented_position;

    if (corrected) {
        Vector3 error = presented_position - corrected_position;
        previous_position = corrected_position;
        corrected = false;

        if (error.length() > snap_distance) {
            offset = Vector3();
            remaining_ticks = 0;
            previous_position = entity_position();
        } else if (!error.is_zero_approx()) {
            offset += error;
            remaining_ticks = blend_ticks;
        }
    }

    presented_tick = tick;
    presented_position = entity_position();
}

void GekkoSmoothing::draw(double fraction) {
    Vector3 behind =
        interpolate ? (previous_position - presented_position) * (1.0 - fraction) : Vector3();
    apply_offset(behind + offset);
}

void GekkoSmoothing::reset() {
    offset = Vector3();
    remaining_ticks = 0;
    corrected = false;
    presented_position = entity_position();
    previous_position = presented_position;
    apply_offset(offset);
}

Vector3 GekkoSmoothing::entity_position() const {
    Node* entity = get_parent();

    if (Node2D* entity_2d = Object::cast_to<Node2D>(entity)) {
        return to_vector3(entity_2d->get_global_position());
    }

    if (Node3D* entity_3d = Object::cast_to<Node3D>(entity)) {
        return entity_3d->get_global_position();
    }

    return Vector3();
}

Node* GekkoSmoothing::visual_node() const {
    if (visual.is_empty()) {
        return nullptr;
    }

    return get_node_or_null(visual);
}

void GekkoSmoothing::capture_rest_position() {
    Node* node = visual_node();

    if (Node2D* visual_2d = Object::cast_to<Node2D>(node)) {
        rest_position = to_vector3(visual_2d->get_position());
    } else if (Node3D* visual_3d = Object::cast_to<Node3D>(node)) {
        rest_position = visual_3d->get_position();
    }
}

void GekkoSmoothing::apply_offset(const Vector3& total) {
    Node* node = visual_node();

    if (Node2D* visual_2d = Object::cast_to<Node2D>(node)) {
        Vector2 local = Vector2(total.x, total.y);
        if (Node2D* holder = Object::cast_to<Node2D>(visual_2d->get_parent())) {
            local = holder->get_global_transform().affine_inverse().basis_xform(local);
        }
        visual_2d->set_position(Vector2(rest_position.x, rest_position.y) + local);
    } else if (Node3D* visual_3d = Object::cast_to<Node3D>(node)) {
        Vector3 local = total;
        if (Node3D* holder = Object::cast_to<Node3D>(visual_3d->get_parent())) {
            local = holder->get_global_transform().affine_inverse().basis.xform(local);
        }
        visual_3d->set_position(rest_position + local);
    }
}

PackedStringArray GekkoSmoothing::_get_configuration_warnings() const {
    PackedStringArray warnings;
    Node* entity = get_parent();

    if (!Object::cast_to<Node2D>(entity) && !Object::cast_to<Node3D>(entity)) {
        warnings.push_back(
            "GekkoSmoothing follows its parent, so it needs a Node2D or Node3D one.");
    }

    Node* node = visual_node();
    if (!Object::cast_to<Node2D>(node) && !Object::cast_to<Node3D>(node)) {
        warnings.push_back("Set visual to the Node2D or Node3D that draws the entity.");
    }

    return warnings;
}

void GekkoSmoothing::_notification(int what) {
    switch (what) {
    case NOTIFICATION_READY:
        capture_rest_position();
        presented_position = entity_position();
        previous_position = presented_position;
        break;
    case NOTIFICATION_ENTER_TREE:
    case NOTIFICATION_EXIT_TREE:
        Gekko::get_singleton()->notify_sync_nodes_changed();
        break;
    default:
        break;
    }
}

void GekkoSmoothing::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_visual", "visual"), &GekkoSmoothing::set_visual);
    ClassDB::bind_method(D_METHOD("get_visual"), &GekkoSmoothing::get_visual);
    ClassDB::bind_method(D_METHOD("set_blend_ticks", "ticks"), &GekkoSmoothing::set_blend_ticks);
    ClassDB::bind_method(D_METHOD("get_blend_ticks"), &GekkoSmoothing::get_blend_ticks);
    ClassDB::bind_method(D_METHOD("set_snap_distance", "distance"),
                         &GekkoSmoothing::set_snap_distance);
    ClassDB::bind_method(D_METHOD("get_snap_distance"), &GekkoSmoothing::get_snap_distance);
    ClassDB::bind_method(D_METHOD("set_interpolate", "enabled"), &GekkoSmoothing::set_interpolate);
    ClassDB::bind_method(D_METHOD("is_interpolating"), &GekkoSmoothing::is_interpolating);
    ClassDB::bind_method(D_METHOD("get_offset"), &GekkoSmoothing::get_offset);
    ClassDB::bind_method(D_METHOD("is_blending"), &GekkoSmoothing::is_blending);
    ClassDB::bind_method(D_METHOD("reset"), &GekkoSmoothing::reset);

    ADD_PROPERTY(
        PropertyInfo(
            Variant::NODE_PATH, "visual", PROPERTY_HINT_NODE_PATH_VALID_TYPES, "Node2D,Node3D"),
        "set_visual",
        "get_visual");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "blend_ticks", PROPERTY_HINT_RANGE, "1,60"),
                 "set_blend_ticks",
                 "get_blend_ticks");
    ADD_PROPERTY(
        PropertyInfo(
            Variant::FLOAT, "snap_distance", PROPERTY_HINT_RANGE, "0,1000,0.01,or_greater"),
        "set_snap_distance",
        "get_snap_distance");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "interpolate"), "set_interpolate", "is_interpolating");
}
