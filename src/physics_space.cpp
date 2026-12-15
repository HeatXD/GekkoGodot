#include "physics_space.h"

#include "state_codec.h"

#include <algorithm>
#include <cstring>
#include <godot_cpp/variant/utility_functions.hpp>
#include <set>

using namespace godot;
using GekkoPhysics::Contact;
using GekkoPhysics::ContactEvent;
using GekkoPhysics::MoveDef;
using GekkoPhysics::MoveHit;
using GekkoPhysics::MoveResult;
using GekkoPhysics::QueryFilter;
using GekkoPhysics::ShapeDef;
using GekkoPhysics::World;
using GekkoPhysics::WorldDef;

void PhysicsLink::touched(PhysicsLink* other, bool began) {}

PhysicsSpace::PhysicsSpace(const WorldDef& def) : physics(std::make_unique<World>(def)) {}

World& PhysicsSpace::world() {
    return *physics;
}

bool PhysicsSpace::is_loading() const {
    return loading;
}

void PhysicsSpace::attach(PhysicsLink* link, uint64_t id) {
    if (links_by_id.has(id)) {
        UtilityFunctions::push_error(
            vformat("%s has the same physics id as another body. Rename one of them.",
                    link->link_node()->get_path()));
    }

    link->link_id = id;
    links_by_id[id] = link;
    if (!loading) {
        create_body(link);
    }
}

void PhysicsSpace::detach(PhysicsLink* link) {
    PhysicsLink** registered = links_by_id.getptr(link->link_id);
    if (registered && *registered == link) {
        links_by_id.erase(link->link_id);
    }

    BodyId body = link->body;
    link->body = INVALID_ID;
    if (body == INVALID_ID || loading) {
        return;
    }

    for (ShapeGroupId group : physics->BodyGroups(body)) {
        groups.erase(group);
    }
    for (ShapeId shape : physics->BodyShapes(body)) {
        colliders.erase(shape);
    }
    physics->DestroyBody(body);
    moves.erase(body);
    hits.erase(body);
    if (body < BodyId(links_by_body.size())) {
        links_by_body[body] = nullptr;
    }
}

PhysicsLink* PhysicsSpace::link_of(BodyId body) const {
    if (body < 0 || body >= BodyId(links_by_body.size())) {
        return nullptr;
    }
    return links_by_body[body];
}

Node* PhysicsSpace::node_of(BodyId body) const {
    PhysicsLink* link = link_of(body);
    return link ? link->link_node() : nullptr;
}

MoveResult PhysicsSpace::move(PhysicsLink* link, const Vec3& velocity, const MoveDef& def) {
    if (link->body == INVALID_ID) {
        return MoveResult();
    }

    MoveResult result = physics->MoveAndSlide(link->body, velocity, def);
    std::span<const MoveHit> move_hits = physics->GetMoveHits();
    moves[link->body] = result;
    hits[link->body].assign(move_hits.begin(), move_hits.end());
    return result;
}

MoveResult PhysicsSpace::last_move(const PhysicsLink* link) const {
    auto found = moves.find(link->body);
    return found == moves.end() ? MoveResult() : found->second;
}

const std::vector<MoveHit>& PhysicsSpace::hits_of(const PhysicsLink* link) const {
    static const std::vector<MoveHit> none;
    auto found = hits.find(link->body);
    return found == hits.end() ? none : found->second;
}

void PhysicsSpace::begin_tick() {
    ticking = true;
    std::vector<std::tuple<uint64_t, int, int>> queued;
    queued.swap(reshapes);
    for (const auto& [id, group, collider] : queued) {
        PhysicsLink** link = links_by_id.getptr(id);
        if (link && (*link)->body != INVALID_ID) {
            apply_reshape(*link, group, collider);
        }
    }
}

void PhysicsSpace::step() {
    physics->Step();
    hits.clear();

    std::span<const ContactEvent> begins = physics->GetContactBegins();
    std::span<const ContactEvent> ends = physics->GetContactEnds();
    std::vector<ContactEvent> began(begins.begin(), begins.end());
    std::vector<ContactEvent> ended(ends.begin(), ends.end());

    for (PhysicsLink* link : links_by_body) {
        if (link) {
            show(link);
        }
    }

    dispatch(began, ended, true);
    dispatch(ended, began, false);
    ticking = false;
}

void PhysicsSpace::reshape(PhysicsLink* link, int group, int collider) {
    if (loading || link->body == INVALID_ID) {
        return;
    }
    if (ticking) {
        apply_reshape(link, group, collider);
        return;
    }

    std::tuple<uint64_t, int, int> request(link->link_id, group, collider);
    if (std::find(reshapes.begin(), reshapes.end(), request) == reshapes.end()) {
        reshapes.push_back(request);
    }
}

ShapeGroupId PhysicsSpace::group_of(const PhysicsLink* link, int group) const {
    for (ShapeGroupId id : physics->BodyGroups(link->body)) {
        if (group_index(id) == group) {
            return id;
        }
    }
    return INVALID_ID;
}

void PhysicsSpace::apply_reshape(PhysicsLink* link, int group, int collider) {
    std::vector<ColliderGroup> described;
    link->describe_groups(described);

    if (group == ALL_GROUPS) {
        GekkoPhysics::GroupList existing = physics->BodyGroups(link->body);
        std::vector<ShapeGroupId> removed(existing.begin(), existing.end());
        for (ShapeGroupId id : removed) {
            remove_group(id);
        }
        for (const ColliderGroup& wanted : described) {
            add_group(link, wanted);
        }
        return;
    }

    ShapeGroupId id = group_of(link, group);
    auto wanted = std::find_if(described.begin(), described.end(), [&](const ColliderGroup& entry) {
        return entry.index == group;
    });
    if (wanted == described.end()) {
        if (id != INVALID_ID) {
            remove_group(id);
        }
    } else if (id == INVALID_ID) {
        add_group(link, *wanted);
    } else {
        remove_shapes(id, collider);
        add_shapes(id, *wanted, collider);
    }
}

void PhysicsSpace::add_group(PhysicsLink* link, const ColliderGroup& group) {
    ShapeGroupId id = physics->AddShapeGroup(link->body, group.def);
    if (id != INVALID_ID) {
        groups[id] = group.index;
        add_shapes(id, group, ALL_COLLIDERS);
    }
}

void PhysicsSpace::remove_group(ShapeGroupId group) {
    for (ShapeId shape : physics->GroupShapes(group)) {
        colliders.erase(shape);
    }
    groups.erase(group);
    physics->RemoveShapeGroup(group);
}

void PhysicsSpace::add_shapes(ShapeGroupId group, const ColliderGroup& described, int collider) {
    BodyId body = physics->GetShapeGroup(group).body;
    for (const ColliderShape& shape : described.shapes) {
        if (collider != ALL_COLLIDERS && shape.collider != collider) {
            continue;
        }
        ShapeId id = physics->AddGroupShape(group, shape.def);
        if (id != INVALID_ID) {
            colliders[id] = shape.collider;
            wake_overlapping(body, shape.def);
        }
    }
}

void PhysicsSpace::remove_shapes(ShapeGroupId group, int collider) {
    std::vector<ShapeId> removed;
    for (ShapeId shape : physics->GroupShapes(group)) {
        if (collider == ALL_COLLIDERS || collider_of(shape) == collider) {
            removed.push_back(shape);
        }
    }
    for (ShapeId shape : removed) {
        physics->RemoveShape(shape);
        colliders.erase(shape);
    }
}

void PhysicsSpace::wake_overlapping(BodyId body, const ShapeDef& shape) {
    const GekkoPhysics::Body& owner = physics->GetBody(body);
    QueryFilter filter;
    filter.exclude_body = body;
    std::span<const ShapeId> found =
        physics->OverlapShape(shape, owner.position, owner.rotation, filter);
    std::vector<ShapeId> overlapping(found.begin(), found.end());
    for (ShapeId other : overlapping) {
        BodyId touched = physics->GetShape(other).body;
        if (physics->GetBody(touched).IsDynamic()) {
            physics->WakeBody(touched);
        }
    }
}

int PhysicsSpace::group_index(ShapeGroupId group) const {
    auto found = groups.find(group);
    return found == groups.end() ? ALL_GROUPS : found->second;
}

int PhysicsSpace::collider_of(ShapeId shape) const {
    auto found = colliders.find(shape);
    return found == colliders.end() ? ALL_COLLIDERS : found->second;
}

template <typename Visit> void PhysicsSpace::each_body(Visit visit) const {
    uint32_t count = physics->BodyCount();
    for (BodyId body = 0, found = 0; uint32_t(found) < count; body++) {
        if (physics->IsValid(body)) {
            found++;
            visit(body);
        }
    }
}

void PhysicsSpace::dispatch(const std::vector<ContactEvent>& events,
                            const std::vector<ContactEvent>& opposite,
                            bool began) {
    std::span<const Contact> current = physics->GetContacts();
    std::vector<Contact> contacts(current.begin(), current.end());

    auto pair_of = [](BodyId a, BodyId b) {
        return std::make_pair(std::min(a, b), std::max(a, b));
    };
    auto touching = [&](BodyId a, BodyId b) {
        int count = 0;
        for (const Contact& contact : contacts) {
            count += pair_of(contact.body_a, contact.body_b) == pair_of(a, b);
        }
        return count;
    };
    auto count_in = [&](const std::vector<ContactEvent>& list, std::pair<BodyId, BodyId> pair) {
        int count = 0;
        for (const ContactEvent& event : list) {
            count += pair_of(event.body_a, event.body_b) == pair;
        }
        return count;
    };

    std::set<std::pair<BodyId, BodyId>> reported;
    for (const ContactEvent& event : events) {
        std::pair<BodyId, BodyId> pair = pair_of(event.body_a, event.body_b);
        if (!reported.insert(pair).second) {
            continue;
        }

        int remaining = touching(event.body_a, event.body_b);
        bool continued = began ? remaining != count_in(events, pair) || count_in(opposite, pair) > 0
                               : remaining != 0;
        if (continued) {
            continue;
        }

        PhysicsLink* a = link_of(event.body_a);
        PhysicsLink* b = link_of(event.body_b);
        if (a && b) {
            a->touched(b, began);
        }
        a = link_of(event.body_a);
        b = link_of(event.body_b);
        if (a && b) {
            b->touched(a, began);
        }
    }
}

void PhysicsSpace::show(PhysicsLink* link) {
    Vec3 position = physics->GetBody(link->body).position;
    if (position != link->shown) {
        link->shown = position;
        link->follow(position);
    }
}

void PhysicsSpace::show_all() {
    for (PhysicsLink* link : links_by_body) {
        if (link) {
            link->shown = physics->GetBody(link->body).position;
            link->follow(link->shown);
        }
    }
}

static void write_vec3(StateWriter& writer, const Vec3& value) {
    writer.write_u64(uint64_t(value.x.raw_value()));
    writer.write_u64(uint64_t(value.y.raw_value()));
    writer.write_u64(uint64_t(value.z.raw_value()));
}

static Vec3 read_vec3(StateReader& reader) {
    Unit x = Unit::from_raw_value(int64_t(reader.read_u64()));
    Unit y = Unit::from_raw_value(int64_t(reader.read_u64()));
    Unit z = Unit::from_raw_value(int64_t(reader.read_u64()));
    return Vec3(x, y, z);
}

PackedByteArray PhysicsSpace::save() const {
    StateWriter writer;
    std::span<const uint8_t> state = physics->Save();
    writer.write_u32(uint32_t(state.size()));
    writer.write_bytes(state.data(), state.size());

    writer.write_u32(uint32_t(moves.size()));
    for (const auto& [body, result] : moves) {
        writer.write_u32(uint32_t(body));
        writer.write_u8(uint8_t(result.on_floor) | uint8_t(result.on_wall) << 1 |
                        uint8_t(result.on_ceiling) << 2);
        writer.write_u32(result.collisions);
        write_vec3(writer, result.velocity);
        write_vec3(writer, result.floor_normal);
        write_vec3(writer, result.wall_normal);
    }

    each_body([&](BodyId body) {
        for (ShapeGroupId group : physics->BodyGroups(body)) {
            writer.write_u8(uint8_t(group_index(group)));
            for (ShapeId shape : physics->GroupShapes(group)) {
                writer.write_u8(uint8_t(collider_of(shape)));
            }
        }
    });

    PackedByteArray bytes;
    bytes.resize(int64_t(writer.size()));
    std::memcpy(bytes.ptrw(), writer.data(), writer.size());
    return bytes;
}

void PhysicsSpace::begin_load() {
    loading = true;
}

void PhysicsSpace::load(const PackedByteArray& data) {
    StateReader reader(data.ptr(), size_t(data.size()));
    uint32_t length = reader.read_u32();
    const uint8_t* state = reader.read_bytes(length);
    if (!state || !physics->Load(std::span<const uint8_t>(state, length))) {
        UtilityFunctions::push_error("GekkoPhysics could not load a saved world.");
        return;
    }

    moves.clear();
    hits.clear();
    uint32_t count = reader.read_u32();
    for (uint32_t i = 0; i < count && reader.ok(); i++) {
        BodyId body = BodyId(reader.read_u32());
        uint8_t flags = reader.read_u8();
        MoveResult result;
        result.on_floor = flags & 1;
        result.on_wall = flags & 2;
        result.on_ceiling = flags & 4;
        result.collisions = reader.read_u32();
        result.velocity = read_vec3(reader);
        result.floor_normal = read_vec3(reader);
        result.wall_normal = read_vec3(reader);
        moves[body] = result;
    }

    groups.clear();
    colliders.clear();
    each_body([&](BodyId body) {
        for (ShapeGroupId group : physics->BodyGroups(body)) {
            groups[group] = reader.read_u8();
            for (ShapeId shape : physics->GroupShapes(group)) {
                colliders[shape] = reader.read_u8();
            }
        }
    });
}

void PhysicsSpace::end_load() {
    loading = false;
    hits.clear();

    links_by_body.clear();
    for (const KeyValue<uint64_t, PhysicsLink*>& entry : links_by_id) {
        entry.value->body = INVALID_ID;
    }

    each_body([&](BodyId body) {
        PhysicsLink** link = links_by_id.getptr(physics->GetBody(body).user_data);
        if (link) {
            bind(*link, body);
        }
    });

    for (const KeyValue<uint64_t, PhysicsLink*>& entry : links_by_id) {
        if (entry.value->body == INVALID_ID) {
            create_body(entry.value);
        }
    }

    show_all();
}

void PhysicsSpace::create_body(PhysicsLink* link) {
    GekkoPhysics::BodyDef def = link->describe_body();
    def.user_data = link->link_id;
    BodyId body = physics->CreateBody(def);
    bind(link, body);

    std::vector<ColliderGroup> described;
    link->describe_groups(described);
    for (const ColliderGroup& group : described) {
        add_group(link, group);
    }

    link->shown = def.position;
    link->follow(def.position);
}

void PhysicsSpace::bind(PhysicsLink* link, BodyId body) {
    if (body >= BodyId(links_by_body.size())) {
        links_by_body.resize(size_t(body) + 1, nullptr);
    }
    links_by_body[body] = link;
    link->body = body;
}
