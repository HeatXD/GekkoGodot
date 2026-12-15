#pragma once

#include "gekko_fx.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <map>
#include <memory>
#include <vector>

namespace godot {

using GekkoPhysics::BodyId;
using GekkoPhysics::INVALID_ID;
using GekkoPhysics::ShapeId;

const int ALL_COLLIDERS = -1;
const int MAX_COLLIDERS = 256;

struct ColliderShape {
    uint8_t collider = 0;
    GekkoPhysics::ShapeDef def;
};

class PhysicsLink {
  public:
    virtual ~PhysicsLink() = default;

    virtual Node* link_node() = 0;
    virtual GekkoPhysics::BodyDef describe_body() = 0;
    virtual void describe_shapes(std::vector<ColliderShape>& shapes) = 0;
    virtual void follow(const Vec3& position) = 0;
    virtual void touched(PhysicsLink* other, bool began);

    BodyId body = INVALID_ID;
    uint64_t link_id = 0;
    Vec3 shown;
};

class PhysicsSpace {
  public:
    explicit PhysicsSpace(const GekkoPhysics::WorldDef& def);

    GekkoPhysics::World& world();
    bool is_loading() const;

    void attach(PhysicsLink* link, uint64_t id);
    void detach(PhysicsLink* link);
    PhysicsLink* link_of(BodyId body) const;
    Node* node_of(BodyId body) const;

    GekkoPhysics::MoveResult
    move(PhysicsLink* link, const Vec3& velocity, const GekkoPhysics::MoveDef& def);
    GekkoPhysics::MoveResult last_move(const PhysicsLink* link) const;
    const std::vector<GekkoPhysics::MoveHit>& hits_of(const PhysicsLink* link) const;

    void begin_tick();
    void step();
    void reshape(PhysicsLink* link, int collider);
    void show(PhysicsLink* link);
    void show_all();

    PackedByteArray save() const;
    void begin_load();
    void load(const PackedByteArray& data);
    void end_load();

  private:
    void create_body(PhysicsLink* link);
    void bind(PhysicsLink* link, BodyId body);
    void add_shapes(PhysicsLink* link, int collider);
    void remove_shapes(BodyId body, int collider);
    void apply_reshape(PhysicsLink* link, int collider);
    void wake_overlapping(BodyId body, const GekkoPhysics::ShapeDef& shape);
    int collider_of(ShapeId shape) const;
    template <typename Visit> void each_body(Visit visit) const;
    void dispatch(const std::vector<GekkoPhysics::ContactEvent>& events,
                  const std::vector<GekkoPhysics::ContactEvent>& opposite,
                  bool began);

    std::unique_ptr<GekkoPhysics::World> physics;
    HashMap<uint64_t, PhysicsLink*> links_by_id;
    std::vector<PhysicsLink*> links_by_body;
    std::map<BodyId, GekkoPhysics::MoveResult> moves;
    std::map<BodyId, std::vector<GekkoPhysics::MoveHit>> hits;
    std::map<ShapeId, uint8_t> colliders;
    std::vector<std::pair<uint64_t, int>> reshapes;
    bool loading = false;
    bool ticking = false;
};

} // namespace godot
