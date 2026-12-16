#include "gekko_body_3d.h"

#include "gekko_physics_world.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;
using GekkoPhysics::BodyType;
using GekkoPhysics::Mat3;
using GekkoPhysics::ShapeDef;

static const char* AREA_HIDDEN[] = {
    "manual", "mass", "gravity_scale", "damping", "can_sleep", "friction", "bounce"};
static const char* CHARACTER_HIDDEN[] = {"type", "manual", "mass", "gravity_scale", "damping"};

static Vector3 display_vector3(const Vec3& value) {
    return Vector3(real_t(double(value.x.raw_value()) / 65536.0),
                   real_t(double(value.y.raw_value()) / 65536.0),
                   real_t(double(value.z.raw_value()) / 65536.0));
}

static Mat3 authored_basis(const Vector3& degrees) {
    return Mat3::RotateY(authored_degrees(degrees.y)) * Mat3::RotateX(authored_degrees(degrees.x)) *
           Mat3::RotateZ(authored_degrees(degrees.z));
}

static Variant fixed_vector3(const Vec3& value) {
    return fx_vector3i(value);
}

template <size_t N> static void hide_properties(PropertyInfo& property, const char* (&names)[N]) {
    for (const char* name : names) {
        if (property.name == StringName(name)) {
            property.usage = PROPERTY_USAGE_NONE;
        }
    }
}

void GekkoBody3D::set_type(Type value) {
    static const BodyType types[] = {BodyType::Static, BodyType::Kinematic, BodyType::Dynamic};
    settings.type = types[CLAMP(int(value), 0, 2)];
}

GekkoBody3D::Type GekkoBody3D::get_type() const {
    return settings.type == BodyType::Static      ? STATIC
           : settings.type == BodyType::Kinematic ? KINEMATIC
                                                  : DYNAMIC;
}

void GekkoBody3D::set_manual(bool value) {
    settings.manual = value;
}

bool GekkoBody3D::is_manual() const {
    return settings.manual;
}

void GekkoBody3D::set_mass(double value) {
    settings.mass = value;
}

double GekkoBody3D::get_mass() const {
    return settings.mass;
}

void GekkoBody3D::set_gravity_scale(double value) {
    settings.gravity_scale = value;
}

double GekkoBody3D::get_gravity_scale() const {
    return settings.gravity_scale;
}

void GekkoBody3D::set_damping(double value) {
    settings.damping = value;
}

double GekkoBody3D::get_damping() const {
    return settings.damping;
}

void GekkoBody3D::set_can_sleep(bool value) {
    settings.can_sleep = value;
}

bool GekkoBody3D::get_can_sleep() const {
    return settings.can_sleep;
}

void GekkoBody3D::set_friction(double value) {
    settings.friction = value;
}

double GekkoBody3D::get_friction() const {
    return settings.friction;
}

void GekkoBody3D::set_bounce(double value) {
    settings.bounce = value;
}

double GekkoBody3D::get_bounce() const {
    return settings.bounce;
}

void GekkoBody3D::set_collision_layer(int64_t value) {
    set_layer(uint32_t(value));
}

int64_t GekkoBody3D::get_collision_layer() const {
    return get_layer();
}

void GekkoBody3D::set_collision_mask(int64_t value) {
    set_mask(uint32_t(value));
}

int64_t GekkoBody3D::get_collision_mask() const {
    return get_mask();
}

void GekkoBody3D::set_fixed_position(const Vector3i& value) {
    BodyLink::set_fixed_position(fx_vec3(value));
}

Vector3i GekkoBody3D::get_fixed_position() const {
    return fx_vector3i(BodyLink::get_fixed_position());
}

void GekkoBody3D::set_velocity(const Vector3i& value) {
    set_fixed_velocity(fx_vec3(value));
}

Vector3i GekkoBody3D::get_velocity() const {
    return fx_vector3i(get_fixed_velocity());
}

void GekkoBody3D::wake() {
    wake_body();
}

bool GekkoBody3D::is_sleeping() const {
    return is_body_sleeping();
}

GekkoPhysicsWorld* GekkoBody3D::get_physics_world() const {
    return find_world();
}

Node* GekkoBody3D::link_node() {
    return this;
}

void GekkoBody3D::follow(const Vec3& position) {
    set_position(display_vector3(position) - offset_to_world());
}

Vector3 GekkoBody3D::offset_to_world() const {
    Vector3 offset;
    for (Node* node = get_parent(); node && !Object::cast_to<GekkoPhysicsWorld>(node);
         node = node->get_parent()) {
        if (Node3D* node_2d = Object::cast_to<Node3D>(node)) {
            offset += node_2d->get_position();
        }
    }
    return offset;
}

Vec3 GekkoBody3D::authored_position() const {
    return authored_vec3(offset_to_world() + get_position());
}

Mat3 GekkoBody3D::authored_rotation() const {
    return authored_basis(get_rotation_degrees());
}

PackedStringArray GekkoBody3D::_get_configuration_warnings() const {
    PackedStringArray warnings;
    if (!find_world()) {
        warnings.push_back("Bodies need a GekkoPhysicsWorld3D above them.");
    }

    bool has_collider = false;
    for (int i = 0; i < get_child_count(); i++) {
        Node* child = get_child(i);
        has_collider = has_collider || Object::cast_to<GekkoCollider3D>(child) ||
                       Object::cast_to<GekkoColliderGroup3D>(child);
    }
    if (!has_collider) {
        warnings.push_back("Add a GekkoCollider3D child to give the body a shape.");
    }
    return warnings;
}

void GekkoBody3D::_notification(int what) {
    if (what == NOTIFICATION_ENTER_TREE) {
        enter_world(false);
    } else if (what == NOTIFICATION_EXIT_TREE) {
        exit_world();
    } else if (what == NOTIFICATION_CHILD_ORDER_CHANGED) {
        update_configuration_warnings();
    }
}

void GekkoBody3D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_type", "type"), &GekkoBody3D::set_type);
    ClassDB::bind_method(D_METHOD("get_type"), &GekkoBody3D::get_type);
    ClassDB::bind_method(D_METHOD("set_manual", "manual"), &GekkoBody3D::set_manual);
    ClassDB::bind_method(D_METHOD("is_manual"), &GekkoBody3D::is_manual);
    ClassDB::bind_method(D_METHOD("set_mass", "mass"), &GekkoBody3D::set_mass);
    ClassDB::bind_method(D_METHOD("get_mass"), &GekkoBody3D::get_mass);
    ClassDB::bind_method(D_METHOD("set_gravity_scale", "scale"), &GekkoBody3D::set_gravity_scale);
    ClassDB::bind_method(D_METHOD("get_gravity_scale"), &GekkoBody3D::get_gravity_scale);
    ClassDB::bind_method(D_METHOD("set_damping", "damping"), &GekkoBody3D::set_damping);
    ClassDB::bind_method(D_METHOD("get_damping"), &GekkoBody3D::get_damping);
    ClassDB::bind_method(D_METHOD("set_can_sleep", "enabled"), &GekkoBody3D::set_can_sleep);
    ClassDB::bind_method(D_METHOD("get_can_sleep"), &GekkoBody3D::get_can_sleep);
    ClassDB::bind_method(D_METHOD("set_friction", "friction"), &GekkoBody3D::set_friction);
    ClassDB::bind_method(D_METHOD("get_friction"), &GekkoBody3D::get_friction);
    ClassDB::bind_method(D_METHOD("set_bounce", "bounce"), &GekkoBody3D::set_bounce);
    ClassDB::bind_method(D_METHOD("get_bounce"), &GekkoBody3D::get_bounce);
    ClassDB::bind_method(D_METHOD("set_collision_layer", "layer"),
                         &GekkoBody3D::set_collision_layer);
    ClassDB::bind_method(D_METHOD("get_collision_layer"), &GekkoBody3D::get_collision_layer);
    ClassDB::bind_method(D_METHOD("set_collision_mask", "mask"), &GekkoBody3D::set_collision_mask);
    ClassDB::bind_method(D_METHOD("get_collision_mask"), &GekkoBody3D::get_collision_mask);
    ClassDB::bind_method(D_METHOD("set_fixed_position", "position"),
                         &GekkoBody3D::set_fixed_position);
    ClassDB::bind_method(D_METHOD("get_fixed_position"), &GekkoBody3D::get_fixed_position);
    ClassDB::bind_method(D_METHOD("set_velocity", "velocity"), &GekkoBody3D::set_velocity);
    ClassDB::bind_method(D_METHOD("get_velocity"), &GekkoBody3D::get_velocity);
    ClassDB::bind_method(D_METHOD("wake"), &GekkoBody3D::wake);
    ClassDB::bind_method(D_METHOD("is_sleeping"), &GekkoBody3D::is_sleeping);
    ClassDB::bind_method(D_METHOD("get_physics_world"), &GekkoBody3D::get_physics_world);

    ADD_PROPERTY(PropertyInfo(Variant::INT, "type", PROPERTY_HINT_ENUM, "Static,Kinematic,Dynamic"),
                 "set_type",
                 "get_type");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "manual"), "set_manual", "is_manual");
    ADD_PROPERTY(
        PropertyInfo(Variant::VECTOR3I, "velocity", PROPERTY_HINT_NONE, "suffix:/1024 m/s"),
        "set_velocity",
        "get_velocity");
    ADD_PROPERTY(
        PropertyInfo(
            Variant::VECTOR3I, "fixed_position", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NONE),
        "set_fixed_position",
        "get_fixed_position");

    ADD_GROUP("Material", "");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "mass", PROPERTY_HINT_RANGE, "0.01,1000,0.01"),
                 "set_mass",
                 "get_mass");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "gravity_scale", PROPERTY_HINT_RANGE, "-8,8,0.01"),
                 "set_gravity_scale",
                 "get_gravity_scale");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "damping", PROPERTY_HINT_RANGE, "0,100,0.01"),
                 "set_damping",
                 "get_damping");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "can_sleep"), "set_can_sleep", "get_can_sleep");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "friction", PROPERTY_HINT_RANGE, "0,4,0.01"),
                 "set_friction",
                 "get_friction");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "bounce", PROPERTY_HINT_RANGE, "0,1,0.01"),
                 "set_bounce",
                 "get_bounce");

    ADD_GROUP("Collision", "collision_");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "collision_layer", PROPERTY_HINT_LAYERS_3D_PHYSICS),
                 "set_collision_layer",
                 "get_collision_layer");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "collision_mask", PROPERTY_HINT_LAYERS_3D_PHYSICS),
                 "set_collision_mask",
                 "get_collision_mask");

    BIND_ENUM_CONSTANT(STATIC);
    BIND_ENUM_CONSTANT(KINEMATIC);
    BIND_ENUM_CONSTANT(DYNAMIC);
}

GekkoCharacter3D::GekkoCharacter3D() {
    settings.type = BodyType::Kinematic;
    settings.manual = true;
}

void GekkoCharacter3D::set_up_direction(const Vector3i& value) {
    up_direction = value;
}

Vector3i GekkoCharacter3D::get_up_direction() const {
    return up_direction;
}

void GekkoCharacter3D::set_floor_max_angle(int value) {
    floor_max_angle = CLAMP(value, 0, 180);
}

int GekkoCharacter3D::get_floor_max_angle() const {
    return floor_max_angle;
}

void GekkoCharacter3D::set_max_slides(int value) {
    max_slides = CLAMP(value, 1, 16);
}

int GekkoCharacter3D::get_max_slides() const {
    return max_slides;
}

void GekkoCharacter3D::set_snap_length(double value) {
    snap_length = MAX(value, 0.0);
}

double GekkoCharacter3D::get_snap_length() const {
    return snap_length;
}

bool GekkoCharacter3D::move() {
    GekkoPhysics::MoveDef def{
        .up = GekkoPhysics::normalize(fx_vec3(up_direction)),
        .floor_max_angle = floor_max_angle,
        .max_slides = uint8_t(max_slides),
        .snap_length = authored_unit(snap_length),
    };
    return move_body(def).collisions > 0;
}

bool GekkoCharacter3D::is_on_floor() const {
    return last_move().on_floor;
}

bool GekkoCharacter3D::is_on_wall() const {
    return last_move().on_wall;
}

bool GekkoCharacter3D::is_on_ceiling() const {
    return last_move().on_ceiling;
}

Vector3i GekkoCharacter3D::get_floor_normal() const {
    return fx_vector3i(last_move().floor_normal);
}

Vector3i GekkoCharacter3D::get_wall_normal() const {
    return fx_vector3i(last_move().wall_normal);
}

Array GekkoCharacter3D::get_hits() const {
    return describe_hits(fixed_vector3);
}

BodyType GekkoCharacter3D::body_type() const {
    return BodyType::Kinematic;
}

void GekkoCharacter3D::_validate_property(PropertyInfo& property) const {
    hide_properties(property, CHARACTER_HIDDEN);
}

void GekkoCharacter3D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_up_direction", "direction"),
                         &GekkoCharacter3D::set_up_direction);
    ClassDB::bind_method(D_METHOD("get_up_direction"), &GekkoCharacter3D::get_up_direction);
    ClassDB::bind_method(D_METHOD("set_floor_max_angle", "degrees"),
                         &GekkoCharacter3D::set_floor_max_angle);
    ClassDB::bind_method(D_METHOD("get_floor_max_angle"), &GekkoCharacter3D::get_floor_max_angle);
    ClassDB::bind_method(D_METHOD("set_max_slides", "slides"), &GekkoCharacter3D::set_max_slides);
    ClassDB::bind_method(D_METHOD("get_max_slides"), &GekkoCharacter3D::get_max_slides);
    ClassDB::bind_method(D_METHOD("set_snap_length", "length"), &GekkoCharacter3D::set_snap_length);
    ClassDB::bind_method(D_METHOD("get_snap_length"), &GekkoCharacter3D::get_snap_length);
    ClassDB::bind_method(D_METHOD("move"), &GekkoCharacter3D::move);
    ClassDB::bind_method(D_METHOD("is_on_floor"), &GekkoCharacter3D::is_on_floor);
    ClassDB::bind_method(D_METHOD("is_on_wall"), &GekkoCharacter3D::is_on_wall);
    ClassDB::bind_method(D_METHOD("is_on_ceiling"), &GekkoCharacter3D::is_on_ceiling);
    ClassDB::bind_method(D_METHOD("get_floor_normal"), &GekkoCharacter3D::get_floor_normal);
    ClassDB::bind_method(D_METHOD("get_wall_normal"), &GekkoCharacter3D::get_wall_normal);
    ClassDB::bind_method(D_METHOD("get_hits"), &GekkoCharacter3D::get_hits);

    ADD_GROUP("Movement", "");
    ADD_PROPERTY(
        PropertyInfo(Variant::VECTOR3I, "up_direction"), "set_up_direction", "get_up_direction");
    ADD_PROPERTY(
        PropertyInfo(Variant::INT, "floor_max_angle", PROPERTY_HINT_RANGE, "0,180,1,suffix:°"),
        "set_floor_max_angle",
        "get_floor_max_angle");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "max_slides", PROPERTY_HINT_RANGE, "1,16,1"),
                 "set_max_slides",
                 "get_max_slides");
    ADD_PROPERTY(
        PropertyInfo(Variant::FLOAT, "snap_length", PROPERTY_HINT_RANGE, "0,64,0.01,suffix:m"),
        "set_snap_length",
        "get_snap_length");
}

GekkoArea3D::GekkoArea3D() {
    settings.type = BodyType::Static;
}

TypedArray<Node> GekkoArea3D::get_overlapping_bodies() const {
    return overlapping_nodes();
}

void GekkoArea3D::touched(PhysicsLink* other, bool began) {
    emit_signal(began ? "body_entered" : "body_exited", other->link_node());
}

BodyType GekkoArea3D::body_type() const {
    return settings.type == BodyType::Static ? BodyType::Static : BodyType::Kinematic;
}

bool GekkoArea3D::is_trigger() const {
    return true;
}

void GekkoArea3D::_validate_property(PropertyInfo& property) const {
    hide_properties(property, AREA_HIDDEN);
    if (property.name == StringName("type")) {
        property.hint_string = "Static,Kinematic";
    }
}

void GekkoArea3D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_overlapping_bodies"), &GekkoArea3D::get_overlapping_bodies);

    ADD_SIGNAL(MethodInfo("body_entered", PropertyInfo(Variant::OBJECT, "body")));
    ADD_SIGNAL(MethodInfo("body_exited", PropertyInfo(Variant::OBJECT, "body")));
}

GekkoCollider3D::GekkoCollider3D() {
    set_notify_local_transform(true);
}

void GekkoCollider3D::set_shape(const Ref<GekkoShape3D>& value) {
    Callable changed = callable_mp(this, &GekkoCollider3D::shape_changed);
    if (shape.is_valid() && shape->is_connected("changed", changed)) {
        shape->disconnect("changed", changed);
    }
    shape = value;
    if (shape.is_valid()) {
        shape->connect("changed", changed);
    }
    shape_changed();
}

Ref<GekkoShape3D> GekkoCollider3D::get_shape() const {
    return shape;
}

void GekkoCollider3D::set_disabled(bool value) {
    disabled = value;
    redraw();
    collider_changed(this);
}

bool GekkoCollider3D::is_disabled() const {
    return disabled;
}

bool GekkoCollider3D::is_drawn_disabled() const {
    return disabled || in_disabled_group(this);
}

void GekkoCollider3D::redraw() {
    update_gizmos();
    update_debug_visibility();
}

bool GekkoCollider3D::describe(ShapeDef& described) const {
    if (shape.is_null() || disabled) {
        return false;
    }

    described = shape->shape_def();
    described.center = authored_vec3(get_position());
    described.rotation = authored_basis(get_rotation_degrees());
    return true;
}

void GekkoCollider3D::shape_changed() {
    update_gizmos();
    update_debug_mesh();
    update_configuration_warnings();
    collider_changed(this);
}

void GekkoCollider3D::update_debug_mesh() {
    if (!debug_mesh) {
        return;
    }

    update_debug_visibility();
    if (shape.is_valid()) {
        debug_mesh->set_mesh(shape->debug_shape()->get_debug_mesh());
    }
}

void GekkoCollider3D::update_debug_visibility() {
    if (debug_mesh) {
        debug_mesh->set_visible(shape.is_valid() && !is_drawn_disabled());
    }
}

PackedStringArray GekkoCollider3D::_get_configuration_warnings() const {
    PackedStringArray warnings;
    Node* parent = get_parent();
    if (!Object::cast_to<GekkoBody3D>(parent) && !Object::cast_to<GekkoColliderGroup3D>(parent)) {
        warnings.push_back("A GekkoCollider3D shapes its parent GekkoBody3D or "
                           "GekkoColliderGroup3D, so put it under one.");
    }
    if (shape.is_null()) {
        warnings.push_back("Pick a shape.");
    }
    return warnings;
}

void GekkoCollider3D::_notification(int what) {
    if (what == NOTIFICATION_PARENTED) {
        update_configuration_warnings();
        collider_parented(this);
    } else if (what == NOTIFICATION_UNPARENTED) {
        collider_unparented();
    } else if (what == NOTIFICATION_LOCAL_TRANSFORM_CHANGED) {
        collider_changed(this);
    } else if (what == NOTIFICATION_ENTER_TREE && !debug_mesh &&
               !Engine::get_singleton()->is_editor_hint() &&
               get_tree()->is_debugging_collisions_hint()) {
        debug_mesh = memnew(MeshInstance3D);
        add_child(debug_mesh, false, INTERNAL_MODE_FRONT);
        update_debug_mesh();
    }
}

void GekkoCollider3D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_shape", "shape"), &GekkoCollider3D::set_shape);
    ClassDB::bind_method(D_METHOD("get_shape"), &GekkoCollider3D::get_shape);
    ClassDB::bind_method(D_METHOD("set_disabled", "disabled"), &GekkoCollider3D::set_disabled);
    ClassDB::bind_method(D_METHOD("is_disabled"), &GekkoCollider3D::is_disabled);

    ADD_PROPERTY(
        PropertyInfo(Variant::OBJECT, "shape", PROPERTY_HINT_RESOURCE_TYPE, "GekkoShape3D"),
        "set_shape",
        "get_shape");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "disabled"), "set_disabled", "is_disabled");
}

GekkoColliderGroup3D::GekkoColliderGroup3D() {
    set_notify_local_transform(true);
}

void GekkoColliderGroup3D::set_collision_layer(int64_t value) {
    set_group_layer(uint32_t(value));
}

int64_t GekkoColliderGroup3D::get_collision_layer() const {
    return get_group_layer();
}

void GekkoColliderGroup3D::set_collision_mask(int64_t value) {
    set_group_mask(uint32_t(value));
}

int64_t GekkoColliderGroup3D::get_collision_mask() const {
    return get_group_mask();
}

void GekkoColliderGroup3D::set_trigger(bool value) {
    set_group_trigger(value);
}

bool GekkoColliderGroup3D::is_trigger() const {
    return get_group_trigger();
}

void GekkoColliderGroup3D::set_disabled(bool value) {
    set_group_disabled(value);
}

bool GekkoColliderGroup3D::is_disabled() const {
    return get_group_disabled();
}

Node* GekkoColliderGroup3D::group_node() {
    return this;
}

void GekkoColliderGroup3D::place(ShapeDef& shape) const {
    Mat3 turn = authored_basis(get_rotation_degrees());
    shape.center = turn * shape.center + authored_vec3(get_position());
    shape.rotation = turn * shape.rotation;
}

void GekkoColliderGroup3D::touched(Node* other, bool began) {
    emit_signal(began ? "body_entered" : "body_exited", other);
}

PackedStringArray GekkoColliderGroup3D::_get_configuration_warnings() const {
    PackedStringArray warnings;
    if (!Object::cast_to<GekkoBody3D>(get_parent())) {
        warnings.push_back(
            "A GekkoColliderGroup3D belongs to its parent GekkoBody3D, so put it under one.");
    }

    bool has_collider = false;
    for (int i = 0; i < get_child_count(); i++) {
        has_collider = has_collider || Object::cast_to<GekkoCollider3D>(get_child(i));
    }
    if (!has_collider) {
        warnings.push_back("Add GekkoCollider3D children to give the group shapes.");
    }
    return warnings;
}

void GekkoColliderGroup3D::_notification(int what) {
    if (what == NOTIFICATION_PARENTED) {
        update_configuration_warnings();
        group_parented();
    } else if (what == NOTIFICATION_UNPARENTED) {
        group_unparented();
    } else if (what == NOTIFICATION_LOCAL_TRANSFORM_CHANGED) {
        group_changed();
    } else if (what == NOTIFICATION_CHILD_ORDER_CHANGED) {
        update_configuration_warnings();
    }
}

void GekkoColliderGroup3D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_collision_layer", "layer"),
                         &GekkoColliderGroup3D::set_collision_layer);
    ClassDB::bind_method(D_METHOD("get_collision_layer"),
                         &GekkoColliderGroup3D::get_collision_layer);
    ClassDB::bind_method(D_METHOD("set_collision_mask", "mask"),
                         &GekkoColliderGroup3D::set_collision_mask);
    ClassDB::bind_method(D_METHOD("get_collision_mask"), &GekkoColliderGroup3D::get_collision_mask);
    ClassDB::bind_method(D_METHOD("set_trigger", "trigger"), &GekkoColliderGroup3D::set_trigger);
    ClassDB::bind_method(D_METHOD("is_trigger"), &GekkoColliderGroup3D::is_trigger);
    ClassDB::bind_method(D_METHOD("set_disabled", "disabled"), &GekkoColliderGroup3D::set_disabled);
    ClassDB::bind_method(D_METHOD("is_disabled"), &GekkoColliderGroup3D::is_disabled);

    ADD_SIGNAL(MethodInfo("body_entered", PropertyInfo(Variant::OBJECT, "body")));
    ADD_SIGNAL(MethodInfo("body_exited", PropertyInfo(Variant::OBJECT, "body")));

    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "trigger"), "set_trigger", "is_trigger");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "disabled"), "set_disabled", "is_disabled");

    ADD_GROUP("Collision", "collision_");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "collision_layer", PROPERTY_HINT_LAYERS_3D_PHYSICS),
                 "set_collision_layer",
                 "get_collision_layer");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "collision_mask", PROPERTY_HINT_LAYERS_3D_PHYSICS),
                 "set_collision_mask",
                 "get_collision_mask");
}
