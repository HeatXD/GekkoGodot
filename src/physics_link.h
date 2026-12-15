#pragma once

#include "physics_space.h"

#include <optional>

namespace godot {

class BodyLink;
class GekkoPhysicsWorld;

struct BodySettings {
    GekkoPhysics::BodyType type = GekkoPhysics::BodyType::Dynamic;
    bool manual = false;
    double mass = 1.0;
    double gravity_scale = 1.0;
    double damping = 0.0;
    bool can_sleep = true;
    uint32_t layer = 1;
    uint32_t mask = 1;
    double friction = 0.5;
    double bounce = 0.0;
    Vec3 velocity;
    std::optional<Vec3> position;
};

class ColliderLink {
  public:
    virtual ~ColliderLink() = default;

    virtual bool describe(GekkoPhysics::ShapeDef& shape) const = 0;
    virtual void redraw() = 0;
    bool is_leaving() const;

  protected:
    void collider_changed(Node* collider);
    void collider_parented(Node* collider);
    void collider_unparented();
    static bool in_disabled_group(const Node* collider);

  private:
    ObjectID owner;
    bool leaving = false;
};

class ColliderGroupLink {
  public:
    virtual ~ColliderGroupLink() = default;

    virtual Node* group_node() = 0;
    virtual void place(GekkoPhysics::ShapeDef& shape) const = 0;
    virtual void touched(Node* other, bool began) = 0;
    GekkoPhysics::ShapeGroupDef describe_group(bool body_trigger) const;
    bool draws_disabled() const;
    bool is_leaving() const;

  protected:
    void group_changed();
    void group_parented();
    void group_unparented();

    uint32_t get_group_layer() const;
    void set_group_layer(uint32_t value);
    uint32_t get_group_mask() const;
    void set_group_mask(uint32_t value);
    bool get_group_trigger() const;
    void set_group_trigger(bool value);
    bool get_group_disabled() const;
    void set_group_disabled(bool value);

  private:
    BodyLink* body_link() const;
    const GekkoPhysics::ShapeGroup* bound() const;
    void apply_filter();

    uint32_t layer = 1;
    uint32_t mask = 1;
    bool trigger = false;
    bool disabled = false;
    ObjectID owner;
    bool leaving = false;
};

class BodyLink : public PhysicsLink {
  public:
    GekkoPhysics::BodyDef describe_body() override;
    void describe_groups(std::vector<ColliderGroup>& groups) override;
    Node* group_node(int group) override;
    void group_touched(int group, PhysicsLink* other, bool began) override;
    void reshape(Node* collider);
    void reshape_group(Node* container);
    void reshape_all();
    const GekkoPhysics::ShapeGroup* bound_group(Node* container);
    void apply_group_filter(Node* group);

    BodySettings settings;

  protected:
    virtual GekkoPhysics::BodyType body_type() const;
    virtual bool is_trigger() const;
    virtual Vec3 authored_position() const = 0;
    virtual GekkoPhysics::Mat3 authored_rotation() const = 0;

    void enter_world(bool want_2d);
    void exit_world();
    GekkoPhysicsWorld* find_world() const;
    bool is_bound() const;

    Vec3 get_fixed_position() const;
    void set_fixed_position(const Vec3& value);
    Vec3 get_fixed_velocity() const;
    void set_fixed_velocity(const Vec3& value);
    uint32_t get_layer() const;
    void set_layer(uint32_t value);
    uint32_t get_mask() const;
    void set_mask(uint32_t value);
    void wake_body();
    bool is_body_sleeping() const;

    GekkoPhysics::MoveResult move_body(const GekkoPhysics::MoveDef& def);
    GekkoPhysics::MoveResult last_move() const;
    Array describe_hits(Variant (*convert)(const Vec3&)) const;
    TypedArray<Node> overlapping_nodes() const;

    PhysicsSpace* space = nullptr;

  private:
    void apply_filter();
    const GekkoPhysics::ShapeGroup* bound_group(int group) const;
    std::optional<int> group_index(Node* container);
    static bool describe_colliders(Node* parent, std::vector<ColliderShape>& shapes);
    static int collider_index(Node* parent, Node* collider);
};

PhysicsLink* as_physics_link(Node* node);
BodyLink* as_body_link(Node* node);
ColliderLink* as_collider_link(Node* node);
ColliderGroupLink* as_group_link(Node* node);
BodyLink* owning_body(Node* container);

} // namespace godot
