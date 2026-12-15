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

ColliderGroupLink* godot::as_group_link(Node* node) {
    if (GekkoColliderGroup2D* group = Object::cast_to<GekkoColliderGroup2D>(node)) {
        return group;
    }
    if (GekkoColliderGroup3D* group = Object::cast_to<GekkoColliderGroup3D>(node)) {
        return group;
    }
    return nullptr;
}

BodyLink* godot::owning_body(Node* container) {
    if (!container) {
        return nullptr;
    }
    if (BodyLink* body = as_body_link(container)) {
        return body;
    }
    return as_group_link(container) ? as_body_link(container->get_parent()) : nullptr;
}

void ColliderLink::collider_changed(Node* collider) {
    if (BodyLink* body = owning_body(collider->get_parent())) {
        body->reshape(collider);
    }
}

void ColliderLink::collider_parented(Node* collider) {
    Node* parent = collider->get_parent();
    owner = parent ? parent->get_instance_id() : ObjectID();
    if (BodyLink* body = owning_body(parent)) {
        body->reshape_group(parent);
    }
}

bool ColliderLink::is_leaving() const {
    return leaving;
}

void ColliderLink::collider_unparented() {
    Node* parent = Object::cast_to<Node>(ObjectDB::get_instance(owner));
    owner = ObjectID();
    if (BodyLink* body = owning_body(parent)) {
        leaving = true;
        body->reshape_group(parent);
        leaving = false;
    }
}

bool ColliderLink::in_disabled_group(const Node* collider) {
    ColliderGroupLink* group = as_group_link(collider->get_parent());
    return group && group->draws_disabled();
}

ShapeGroupDef ColliderGroupLink::describe_group(bool body_trigger) const {
    return ShapeGroupDef{
        .layer = layer,
        .mask = mask,
        .is_trigger = trigger || body_trigger,
        .enabled = !disabled,
    };
}

bool ColliderGroupLink::draws_disabled() const {
    return disabled;
}

bool ColliderGroupLink::is_leaving() const {
    return leaving;
}

BodyLink* ColliderGroupLink::body_link() const {
    return as_body_link(const_cast<ColliderGroupLink*>(this)->group_node()->get_parent());
}

const ShapeGroup* ColliderGroupLink::bound() const {
    BodyLink* body = body_link();
    return body ? body->bound_group(const_cast<ColliderGroupLink*>(this)->group_node()) : nullptr;
}

void ColliderGroupLink::apply_filter() {
    if (BodyLink* body = body_link()) {
        body->apply_group_filter(group_node());
    }
}

void ColliderGroupLink::group_changed() {
    if (BodyLink* body = body_link()) {
        body->reshape_group(group_node());
    }
}

void ColliderGroupLink::group_parented() {
    Node* parent = group_node()->get_parent();
    owner = parent ? parent->get_instance_id() : ObjectID();
    if (BodyLink* body = as_body_link(parent)) {
        body->reshape_all();
    }
}

void ColliderGroupLink::group_unparented() {
    Node* parent = Object::cast_to<Node>(ObjectDB::get_instance(owner));
    owner = ObjectID();
    if (BodyLink* body = as_body_link(parent)) {
        leaving = true;
        body->reshape_all();
        leaving = false;
    }
}

uint32_t ColliderGroupLink::get_group_layer() const {
    const ShapeGroup* group = bound();
    return group ? group->layer : layer;
}

void ColliderGroupLink::set_group_layer(uint32_t value) {
    layer = value;
    apply_filter();
}

uint32_t ColliderGroupLink::get_group_mask() const {
    const ShapeGroup* group = bound();
    return group ? group->mask : mask;
}

void ColliderGroupLink::set_group_mask(uint32_t value) {
    mask = value;
    apply_filter();
}

bool ColliderGroupLink::get_group_trigger() const {
    return trigger;
}

void ColliderGroupLink::set_group_trigger(bool value) {
    trigger = value;
    apply_filter();
}

bool ColliderGroupLink::get_group_disabled() const {
    const ShapeGroup* group = bound();
    return group ? !group->enabled : disabled;
}

void ColliderGroupLink::set_group_disabled(bool value) {
    disabled = value;
    apply_filter();
    Node* node = group_node();
    for (int i = 0; i < node->get_child_count(); i++) {
        if (ColliderLink* collider = as_collider_link(node->get_child(i))) {
            collider->redraw();
        }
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
    Node* node = link_node();
    if (describe_colliders(node, own.shapes)) {
        groups.push_back(own);
    }

    int index = 1;
    for (int i = 0; i < node->get_child_count() && index < MAX_GROUPS; i++) {
        ColliderGroupLink* group = as_group_link(node->get_child(i));
        if (!group || group->is_leaving()) {
            continue;
        }

        ColliderGroup described{.index = uint8_t(index++),
                                .def = group->describe_group(is_trigger())};
        describe_colliders(group->group_node(), described.shapes);
        for (ColliderShape& shape : described.shapes) {
            group->place(shape.def);
        }
        groups.push_back(described);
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

Node* BodyLink::group_node(int group) {
    Node* node = link_node();
    int index = 1;
    for (int i = 0; i < node->get_child_count() && index <= group; i++) {
        Node* child = node->get_child(i);
        ColliderGroupLink* link = as_group_link(child);
        if (link && !link->is_leaving() && index++ == group) {
            return child;
        }
    }
    return nullptr;
}

void BodyLink::group_touched(int group, PhysicsLink* other, bool began) {
    if (ColliderGroupLink* link = as_group_link(group_node(group))) {
        link->touched(other->link_node(), began);
    }
}

std::optional<int> BodyLink::group_index(Node* container) {
    Node* node = link_node();
    if (container == node) {
        return 0;
    }

    int index = 1;
    for (int i = 0; i < node->get_child_count() && index < MAX_GROUPS; i++) {
        Node* child = node->get_child(i);
        if (child == container) {
            return index;
        }
        ColliderGroupLink* sibling = as_group_link(child);
        index += sibling && !sibling->is_leaving();
    }
    return std::nullopt;
}

void BodyLink::reshape(Node* collider) {
    Node* container = collider->get_parent();
    std::optional<int> group = group_index(container);
    int index = collider_index(container, collider);
    if (space && group && index != ALL_COLLIDERS) {
        space->reshape(this, *group, index);
    }
}

void BodyLink::reshape_group(Node* container) {
    std::optional<int> group = group_index(container);
    if (space && group) {
        space->reshape(this, *group, ALL_COLLIDERS);
    }
}

void BodyLink::reshape_all() {
    if (space) {
        space->reshape(this, ALL_GROUPS, ALL_COLLIDERS);
    }
}

const ShapeGroup* BodyLink::bound_group(Node* container) {
    std::optional<int> group = group_index(container);
    return group ? bound_group(*group) : nullptr;
}

void BodyLink::apply_group_filter(Node* group) {
    ColliderGroupLink* link = as_group_link(group);
    std::optional<int> index = group_index(group);
    if (!is_bound() || space->is_loading() || !link || !index) {
        return;
    }

    ShapeGroupId id = space->group_of(this, *index);
    if (id != INVALID_ID) {
        ShapeGroupDef def = link->describe_group(is_trigger());
        space->world().SetGroupFilter(id, def.layer, def.mask, def.is_trigger);
        space->world().SetGroupEnabled(id, def.enabled);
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
    if (!is_bound() || space->is_loading()) {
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
        entry["group"] = space->group_node_of(hit.group);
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
