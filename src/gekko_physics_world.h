#pragma once

#include "gekko_shape.h"
#include "gekko_state_node.h"
#include "physics_space.h"

#include <memory>

namespace godot {

class GekkoPhysicsWorld : public GekkoStateNode {
    GDCLASS(GekkoPhysicsWorld, GekkoStateNode)

  public:
    PhysicsSpace* get_space() const;
    virtual bool is_2d() const;

    void set_solver_iterations(int value);
    int get_solver_iterations() const;

    Dictionary raycast(const Variant& from,
                       const Variant& to,
                       int64_t mask = GekkoPhysics::ALL_LAYERS,
                       Node* exclude = nullptr) const;
    Dictionary cast_shape(const Ref<GekkoShape>& shape,
                          const Variant& from,
                          const Variant& to,
                          int64_t mask = GekkoPhysics::ALL_LAYERS,
                          Node* exclude = nullptr) const;
    TypedArray<Node> overlap_shape(const Ref<GekkoShape>& shape,
                                   const Variant& position,
                                   int64_t mask = GekkoPhysics::ALL_LAYERS,
                                   Node* exclude = nullptr) const;
    int64_t get_checksum() const;
    int get_body_count() const;
    int get_state_bytes() const;

    void advance() override;
    void post_advance() override;
    Array save_state() const override;
    void load_state(const Array& state) override;
    void pre_load() override;
    void post_load() override;

  protected:
    static void _bind_methods();
    void _notification(int what);

    virtual Vec3 initial_gravity() const;
    Vec3 to_vec3(const Variant& value) const;
    Variant to_variant(const Vec3& value) const;
    void set_gravity_fixed(const Vec3& value);
    Vec3 get_gravity_fixed() const;

  private:
    GekkoPhysics::QueryFilter filter_for(int64_t mask, Node* exclude) const;
    Dictionary describe_hit(bool found, const GekkoPhysics::RayHit& hit) const;
    int session_ticks_per_second() const;
    void check_state_bytes(int bytes) const;

    int solver_iterations = 8;
    mutable bool warned_near_limit = false;
    mutable bool warned_over_limit = false;
    std::unique_ptr<PhysicsSpace> space;
};

class GekkoPhysicsWorld2D : public GekkoPhysicsWorld {
    GDCLASS(GekkoPhysicsWorld2D, GekkoPhysicsWorld)

  public:
    bool is_2d() const override;

    void set_gravity(const Vector2& value);
    Vector2 get_gravity() const;
    void set_fixed_gravity(const Vector2i& value);
    Vector2i get_fixed_gravity() const;

  protected:
    static void _bind_methods();
    Vec3 initial_gravity() const override;

  private:
    Vector2 gravity = Vector2(0.0, 980.0);
};

class GekkoPhysicsWorld3D : public GekkoPhysicsWorld {
    GDCLASS(GekkoPhysicsWorld3D, GekkoPhysicsWorld)

  public:
    void set_gravity(const Vector3& value);
    Vector3 get_gravity() const;
    void set_fixed_gravity(const Vector3i& value);
    Vector3i get_fixed_gravity() const;

  protected:
    static void _bind_methods();
    Vec3 initial_gravity() const override;

  private:
    Vector3 gravity = Vector3(0.0, -9.8, 0.0);
};

} // namespace godot
