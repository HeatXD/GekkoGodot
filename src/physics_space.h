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

class PhysicsLink {
  public:
    virtual ~PhysicsLink() = default;

    virtual Node* link_node() = 0;
    virtual GekkoPhysics::BodyDef describe_body() = 0;
    virtual void describe_shapes(std::vector<GekkoPhysics::ShapeDef>& shapes) = 0;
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

    void step();
    void show(PhysicsLink* link);
    void show_all();

    PackedByteArray save() const;
    void begin_load();
    void load(const PackedByteArray& data);
    void end_load();

  private:
    void create_body(PhysicsLink* link);
    void bind(PhysicsLink* link, BodyId body);
    void dispatch(const std::vector<GekkoPhysics::ContactEvent>& events,
                  const std::vector<GekkoPhysics::ContactEvent>& opposite,
                  bool began);

    std::unique_ptr<GekkoPhysics::World> physics;
    HashMap<uint64_t, PhysicsLink*> links_by_id;
    std::vector<PhysicsLink*> links_by_body;
    std::map<BodyId, GekkoPhysics::MoveResult> moves;
    std::map<BodyId, std::vector<GekkoPhysics::MoveHit>> hits;
    bool loading = false;
};

} // namespace godot
