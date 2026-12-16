#pragma once

#include "gekko_shape.h"
#include "physics_link.h"

#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>

namespace godot {

class GekkoBody3D : public Node3D, public BodyLink {
    GDCLASS(GekkoBody3D, Node3D)

  public:
    enum Type {
        STATIC,
        KINEMATIC,
        DYNAMIC,
    };

    void set_type(Type value);
    Type get_type() const;
    void set_manual(bool value);
    bool is_manual() const;
    void set_mass(double value);
    double get_mass() const;
    void set_gravity_scale(double value);
    double get_gravity_scale() const;
    void set_damping(double value);
    double get_damping() const;
    void set_can_sleep(bool value);
    bool get_can_sleep() const;
    void set_friction(double value);
    double get_friction() const;
    void set_bounce(double value);
    double get_bounce() const;
    void set_collision_layer(int64_t value);
    int64_t get_collision_layer() const;
    void set_collision_mask(int64_t value);
    int64_t get_collision_mask() const;

    void set_fixed_position(const Vector3i& value);
    Vector3i get_fixed_position() const;
    void set_velocity(const Vector3i& value);
    Vector3i get_velocity() const;
    void wake();
    bool is_sleeping() const;
    GekkoPhysicsWorld* get_physics_world() const;

    Node* link_node() override;
    void follow(const Vec3& position) override;
    PackedStringArray _get_configuration_warnings() const override;

  protected:
    static void _bind_methods();
    void _notification(int what);

    Vec3 authored_position() const override;
    GekkoPhysics::Mat3 authored_rotation() const override;

    Vector3 offset_to_world() const;
};

class GekkoCharacter3D : public GekkoBody3D {
    GDCLASS(GekkoCharacter3D, GekkoBody3D)

  public:
    GekkoCharacter3D();

    void set_up_direction(const Vector3i& value);
    Vector3i get_up_direction() const;
    void set_floor_max_angle(int value);
    int get_floor_max_angle() const;
    void set_max_slides(int value);
    int get_max_slides() const;
    void set_snap_length(double value);
    double get_snap_length() const;

    bool move();
    bool is_on_floor() const;
    bool is_on_wall() const;
    bool is_on_ceiling() const;
    Vector3i get_floor_normal() const;
    Vector3i get_wall_normal() const;
    Array get_hits() const;

  protected:
    static void _bind_methods();
    void _validate_property(PropertyInfo& property) const;
    GekkoPhysics::BodyType body_type() const override;

  private:
    Vector3i up_direction = Vector3i(0, FX_ONE, 0);
    int floor_max_angle = 45;
    int max_slides = 4;
    double snap_length = 0.1;
};

class GekkoArea3D : public GekkoBody3D {
    GDCLASS(GekkoArea3D, GekkoBody3D)

  public:
    GekkoArea3D();

    TypedArray<Node> get_overlapping_bodies() const;
    void touched(PhysicsLink* other, bool began) override;

  protected:
    static void _bind_methods();
    void _validate_property(PropertyInfo& property) const;
    GekkoPhysics::BodyType body_type() const override;
    bool is_trigger() const override;
};

class GekkoCollider3D : public Node3D, public ColliderLink {
    GDCLASS(GekkoCollider3D, Node3D)

  public:
    GekkoCollider3D();

    void set_shape(const Ref<GekkoShape3D>& value);
    Ref<GekkoShape3D> get_shape() const;
    void set_disabled(bool value);
    bool is_disabled() const;

    bool is_drawn_disabled() const;

    bool describe(GekkoPhysics::ShapeDef& shape) const override;
    void redraw() override;
    PackedStringArray _get_configuration_warnings() const override;

  protected:
    static void _bind_methods();
    void _notification(int what);

  private:
    void shape_changed();
    void update_debug_mesh();
    void update_debug_visibility();

    Ref<GekkoShape3D> shape;
    bool disabled = false;
    MeshInstance3D* debug_mesh = nullptr;
};

class GekkoColliderGroup3D : public Node3D, public ColliderGroupLink {
    GDCLASS(GekkoColliderGroup3D, Node3D)

  public:
    GekkoColliderGroup3D();

    void set_collision_layer(int64_t value);
    int64_t get_collision_layer() const;
    void set_collision_mask(int64_t value);
    int64_t get_collision_mask() const;
    void set_trigger(bool value);
    bool is_trigger() const;
    void set_disabled(bool value);
    bool is_disabled() const;

    Node* group_node() override;
    void place(GekkoPhysics::ShapeDef& shape) const override;
    void touched(Node* other, bool began) override;
    PackedStringArray _get_configuration_warnings() const override;

  protected:
    static void _bind_methods();
    void _notification(int what);
};

} // namespace godot

VARIANT_ENUM_CAST(GekkoBody3D::Type);
