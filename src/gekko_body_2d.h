#pragma once

#include "gekko_shape.h"
#include "physics_link.h"

#include <godot_cpp/classes/node2d.hpp>

namespace godot {

class GekkoBody2D : public Node2D, public BodyLink {
    GDCLASS(GekkoBody2D, Node2D)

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

    void set_fixed_position(const Vector2i& value);
    Vector2i get_fixed_position() const;
    void set_velocity(const Vector2i& value);
    Vector2i get_velocity() const;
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

    Vector2 offset_to_world() const;
};

class GekkoCharacter2D : public GekkoBody2D {
    GDCLASS(GekkoCharacter2D, GekkoBody2D)

  public:
    GekkoCharacter2D();

    void set_up_direction(const Vector2i& value);
    Vector2i get_up_direction() const;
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
    Vector2i get_floor_normal() const;
    Vector2i get_wall_normal() const;
    Array get_hits() const;

  protected:
    static void _bind_methods();
    void _validate_property(PropertyInfo& property) const;
    GekkoPhysics::BodyType body_type() const override;

  private:
    Vector2i up_direction = Vector2i(0, -FX_ONE);
    int floor_max_angle = 45;
    int max_slides = 4;
    double snap_length = 4.0;
};

class GekkoArea2D : public GekkoBody2D {
    GDCLASS(GekkoArea2D, GekkoBody2D)

  public:
    GekkoArea2D();

    TypedArray<Node> get_overlapping_bodies() const;
    void touched(PhysicsLink* other, bool began) override;

  protected:
    static void _bind_methods();
    void _validate_property(PropertyInfo& property) const;
    GekkoPhysics::BodyType body_type() const override;
    bool is_trigger() const override;
};

class GekkoCollider2D : public Node2D, public ColliderLink {
    GDCLASS(GekkoCollider2D, Node2D)

  public:
    GekkoCollider2D();

    void set_shape(const Ref<GekkoShape2D>& value);
    Ref<GekkoShape2D> get_shape() const;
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

    Ref<GekkoShape2D> shape;
    bool disabled = false;
};

class GekkoColliderGroup2D : public Node2D, public ColliderGroupLink {
    GDCLASS(GekkoColliderGroup2D, Node2D)

  public:
    GekkoColliderGroup2D();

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

VARIANT_ENUM_CAST(GekkoBody2D::Type);
