#include "physics_link.h"

#include "gekko_body_2d.h"
#include "gekko_body_3d.h"
#include "gekko_physics_world.h"
#include "state_codec.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;
using namespace GekkoPhysics;

PhysicsLink* godot::as_physics_link(Node* node) {
    return as_body_link(node);
}

BodyLink* godot::as_body_link(Node* node) {
    if (GekkoBody2D* body = Object::cast_to<GekkoBody2D>(node)) {
        return body;
    }
    if (GekkoBody3D* body = Object::cast_to<GekkoBody3D>(node)) {
        return body;
    }
    return nullptr;
}

ColliderLink* godot::as_collider_link(Node* node) {
    if (GekkoCollider2D* collider = Object::cast_to<GekkoCollider2D>(node)) {
        return collider;
    }
    if (GekkoCollider3D* collider = Object::cast_to<GekkoCollider3D>(node)) {
        return collider;
    }
    return nullptr;
}

void ColliderLink::collider_changed(Node* collider) {
    if (BodyLink* body = as_body_link(collider->get_parent())) {
        body->reshape(collider);
    }
}

void ColliderLink::collider_parented(Node* collider) {
    Node* parent = collider->get_parent();
    owner = parent ? parent->get_instance_id() : ObjectID();
    if (BodyLink* body = as_body_link(parent)) {
        body->reshape_all();
    }
}

bool ColliderLink::is_leaving() const {
    return leaving;
}

void ColliderLink::collider_unparented() {
    Node* parent = Object::cast_to<Node>(ObjectDB::get_instance(owner));
    owner = ObjectID();
    if (BodyLink* body = as_body_link(parent)) {
        leaving = true;
        body->reshape_all();
        leaving = false;
    }
}

BodyType BodyLink::body_type() const {
    return settings.type;
}

bool BodyLink::is_trigger() const {
    return false;
}

BodyDef BodyLink::describe_body() {
    return BodyDef{
        .type = body_type(),
        .position = settings.position.value_or(authored_position()),
        .rotation = authored_rotation(),
        .velocity = settings.velocity,
        .mass = std::max(authored_unit(settings.mass), MIN_MASS),
        .gravity_scale = authored_unit(settings.gravity_scale),
        .linear_damping = authored_unit(settings.damping),
        .can_sleep = settings.can_sleep,
        .manual = settings.manual,
    };
}

void BodyLink::describe_groups(std::vector<ColliderGroup>& groups) {
    ColliderGroup own{
        .def = {.layer = settings.layer, .mask = settings.mask, .is_trigger = is_trigger()}};
    if (describe_colliders(link_node(), own.shapes)) {
        groups.push_back(own);
    }

    for (ColliderGroup& group : groups) {
        for (ColliderShape& shape : group.shapes) {
            shape.def.friction = authored_unit(settings.friction);
            shape.def.restitution = authored_unit(settings.bounce);
        }
    }
}

bool BodyLink::describe_colliders(Node* parent, std::vector<ColliderShape>& shapes) {
    int index = 0;
    for (int i = 0; i < parent->get_child_count() && index < MAX_COLLIDERS; i++) {
        ColliderLink* collider = as_collider_link(parent->get_child(i));
        if (!collider || collider->is_leaving()) {
            continue;
        }

        ColliderShape shape{.collider = uint8_t(index++)};
        if (collider->describe(shape.def)) {
            shapes.push_back(shape);
        }
    }
    return index > 0;
}

int BodyLink::collider_index(Node* parent, Node* collider) {
    int index = 0;
    for (int i = 0; i < parent->get_child_count() && index < MAX_COLLIDERS; i++) {
        Node* child = parent->get_child(i);
        if (child == collider) {
            return index;
        }
        ColliderLink* sibling = as_collider_link(child);
        index += sibling && !sibling->is_leaving();
    }
    return ALL_COLLIDERS;
}

void BodyLink::reshape(Node* collider) {
    int index = collider_index(link_node(), collider);
    if (space && index != ALL_COLLIDERS) {
        space->reshape(this, 0, index);
    }
}

void BodyLink::reshape_all() {
    if (space) {
        space->reshape(this, 0, ALL_COLLIDERS);
    }
}

GekkoPhysicsWorld* BodyLink::find_world() const {
    for (Node* node = const_cast<BodyLink*>(this)->link_node()->get_parent(); node;
         node = node->get_parent()) {
        if (GekkoPhysicsWorld* world = Object::cast_to<GekkoPhysicsWorld>(node)) {
            return world;
        }
    }
    return nullptr;
}

void BodyLink::enter_world(bool want_2d) {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    Node* node = link_node();
    GekkoPhysicsWorld* world = find_world();
    if (!world || !world->get_space()) {
        UtilityFunctions::push_error(
            vformat("%s needs a GekkoPhysicsWorld above it.", node->get_name()));
        return;
    }
    if (world->is_2d() != want_2d) {
        UtilityFunctions::push_error(
            vformat("%s and its GekkoPhysicsWorld are not both 2D or both 3D.", node->get_name()));
        return;
    }

    space = world->get_space();
    space->attach(this, StateCodec::node_id(String(world->get_path_to(node))));
}

void BodyLink::exit_world() {
    if (space) {
        space->detach(this);
        space = nullptr;
    }
}

bool BodyLink::is_bound() const {
    return space && body != INVALID_ID;
}

Vec3 BodyLink::get_fixed_position() const {
    if (is_bound()) {
        return space->world().GetBody(body).position;
    }
    return settings.position.value_or(authored_position());
}

void BodyLink::set_fixed_position(const Vec3& value) {
    if (!is_bound()) {
        settings.position = value;
        shown = value;
        follow(value);
        return;
    }

    space->world().GetBody(body).position = value;
    space->world().WakeBody(body);
    space->show(this);
}

Vec3 BodyLink::get_fixed_velocity() const {
    return is_bound() ? space->world().GetBody(body).velocity : settings.velocity;
}

void BodyLink::set_fixed_velocity(const Vec3& value) {
    if (!is_bound()) {
        settings.velocity = value;
        return;
    }

    space->world().GetBody(body).velocity = value;
    space->world().WakeBody(body);
}

const ShapeGroup* BodyLink::bound_group(int group) const {
    if (!is_bound()) {
        return nullptr;
    }
    ShapeGroupId id = space->group_of(this, group);
    return id == INVALID_ID ? nullptr : &space->world().GetShapeGroup(id);
}

uint32_t BodyLink::get_layer() const {
    const ShapeGroup* own = bound_group(0);
    return own ? own->layer : settings.layer;
}

void BodyLink::set_layer(uint32_t value) {
    settings.layer = value;
    apply_filter();
}

uint32_t BodyLink::get_mask() const {
    const ShapeGroup* own = bound_group(0);
    return own ? own->mask : settings.mask;
}

void BodyLink::set_mask(uint32_t value) {
    settings.mask = value;
    apply_filter();
}

void BodyLink::apply_filter() {
    if (!is_bound()) {
        return;
    }

    ShapeGroupId own = space->group_of(this, 0);
    if (own != INVALID_ID) {
        space->world().SetGroupFilter(own, settings.layer, settings.mask, is_trigger());
    }
}

void BodyLink::wake_body() {
    if (is_bound()) {
        space->world().WakeBody(body);
    }
}

bool BodyLink::is_body_sleeping() const {
    return is_bound() && space->world().GetBody(body).IsSleeping();
}

MoveResult BodyLink::move_body(const MoveDef& def) {
    if (!is_bound()) {
        return MoveResult();
    }

    World& world = space->world();
    MoveResult result = space->move(this, world.GetBody(body).velocity, def);
    world.GetBody(body).velocity = result.velocity;
    space->show(this);
    return result;
}

MoveResult BodyLink::last_move() const {
    return is_bound() ? space->last_move(this) : MoveResult();
}

Array BodyLink::describe_hits(Variant (*convert)(const Vec3&)) const {
    Array hits;
    if (!is_bound()) {
        return hits;
    }

    for (const MoveHit& hit : space->hits_of(this)) {
        Dictionary entry;
        entry["body"] = space->node_of(hit.body);
        entry["point"] = convert(hit.point);
        entry["normal"] = convert(hit.normal);
        entry["travel"] = convert(hit.travel);
        entry["remainder"] = convert(hit.remainder);
        hits.push_back(entry);
    }
    return hits;
}

TypedArray<Node> BodyLink::overlapping_nodes() const {
    TypedArray<Node> nodes;
    if (!is_bound()) {
        return nodes;
    }

    for (const Contact& contact : space->world().GetContacts()) {
        BodyId other = contact.body_a == body   ? contact.body_b
                       : contact.body_b == body ? contact.body_a
                                                : INVALID_ID;
        Node* node = space->node_of(other);
        if (node && !nodes.has(node)) {
            nodes.push_back(node);
        }
    }
    return nodes;
}
