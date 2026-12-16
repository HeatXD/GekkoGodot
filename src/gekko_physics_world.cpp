#include "gekko_physics_world.h"

#include "gekko.h"
#include "gekko_session.h"
#include "physics_link.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;
using namespace GekkoPhysics;

PhysicsSpace* GekkoPhysicsWorld::get_space() const {
    return space.get();
}

bool GekkoPhysicsWorld::is_2d() const {
    return false;
}

void GekkoPhysicsWorld::set_solver_iterations(int value) {
    solver_iterations = CLAMP(value, 1, 255);
}

int GekkoPhysicsWorld::get_solver_iterations() const {
    return solver_iterations;
}

Vec3 GekkoPhysicsWorld::initial_gravity() const {
    return Vec3();
}

Vec3 GekkoPhysicsWorld::to_vec3(const Variant& value) const {
    if (value.get_type() == Variant::VECTOR3I) {
        return fx_vec3(Vector3i(value));
    }
    if (value.get_type() == Variant::VECTOR2I) {
        return fx_vec3(Vector2i(value));
    }
    UtilityFunctions::push_error("GekkoPhysicsWorld expects fixed vectors: Vector2i or Vector3i.");
    return Vec3();
}

Variant GekkoPhysicsWorld::to_variant(const Vec3& value) const {
    if (is_2d()) {
        return fx_vector2i(value);
    }
    return fx_vector3i(value);
}

void GekkoPhysicsWorld::set_gravity_fixed(const Vec3& value) {
    if (space) {
        space->world().SetGravity(value);
    }
}

Vec3 GekkoPhysicsWorld::get_gravity_fixed() const {
    return space ? space->world().GetDef().gravity : initial_gravity();
}

QueryFilter GekkoPhysicsWorld::filter_for(int64_t mask, Node* exclude) const {
    QueryFilter filter;
    filter.mask = uint32_t(mask);
    PhysicsLink* link = as_physics_link(exclude);
    filter.exclude_body = link ? link->body : INVALID_ID;
    return filter;
}

Dictionary GekkoPhysicsWorld::describe_hit(bool found, const RayHit& hit) const {
    Dictionary result;
    if (!found) {
        return result;
    }

    result["body"] = space->node_of(hit.body);
    result["group"] = space->group_node_of(hit.group);
    result["point"] = to_variant(hit.point);
    result["normal"] = to_variant(hit.normal);
    result["fraction"] = fx_value(hit.fraction);
    return result;
}

Dictionary GekkoPhysicsWorld::raycast(const Variant& from,
                                      const Variant& to,
                                      int64_t mask,
                                      Node* exclude) const {
    if (!space) {
        return Dictionary();
    }

    RayHit hit;
    bool found = space->world().RayCast(to_vec3(from), to_vec3(to), hit, filter_for(mask, exclude));
    return describe_hit(found, hit);
}

Dictionary GekkoPhysicsWorld::cast_shape(const Ref<GekkoShape>& shape,
                                         const Variant& from,
                                         const Variant& to,
                                         int64_t mask,
                                         Node* exclude) const {
    if (!space || shape.is_null()) {
        return Dictionary();
    }

    RayHit hit;
    bool found = space->world().ShapeCast(
        shape->shape_def(), Mat3(), to_vec3(from), to_vec3(to), hit, filter_for(mask, exclude));
    return describe_hit(found, hit);
}

TypedArray<Node> GekkoPhysicsWorld::overlap_shape(const Ref<GekkoShape>& shape,
                                                  const Variant& position,
                                                  int64_t mask,
                                                  Node* exclude) const {
    TypedArray<Node> nodes;
    if (!space || shape.is_null()) {
        return nodes;
    }

    World& world = space->world();
    BodyId previous = INVALID_ID;
    for (ShapeId found : world.OverlapShape(
             shape->shape_def(), to_vec3(position), Mat3(), filter_for(mask, exclude))) {
        BodyId body = world.GetShape(found).body;
        Node* node = space->node_of(body);
        if (node && body != previous && !nodes.has(node)) {
            nodes.push_back(node);
        }
        previous = body;
    }
    return nodes;
}

int64_t GekkoPhysicsWorld::get_checksum() const {
    return space ? int64_t(space->world().Checksum()) : 0;
}

int GekkoPhysicsWorld::get_body_count() const {
    return space ? int(space->world().BodyCount()) : 0;
}

int GekkoPhysicsWorld::get_state_bytes() const {
    return space ? int(space->save().size()) : 0;
}

void GekkoPhysicsWorld::check_state_bytes(int bytes) const {
    GekkoSession* session = Gekko::get_singleton()->get_session();
    if (!session) {
        return;
    }

    int limit = session->get_max_state_bytes();
    int bodies = get_body_count();
    if (bytes > limit && !warned_over_limit) {
        warned_over_limit = true;
        UtilityFunctions::push_error(
            vformat("%s saves %d bytes for %d bodies, more than max_state_bytes (%d) on its own. "
                    "Raise GekkoSession.max_state_bytes to at least %d plus the rest of the state.",
                    get_name(),
                    bytes,
                    bodies,
                    limit,
                    bytes));
    } else if (bytes > limit / 4 * 3 && !warned_near_limit) {
        warned_near_limit = true;
        UtilityFunctions::push_warning(
            vformat("%s saves %d bytes for %d bodies, over 75%% of max_state_bytes (%d). Raise "
                    "GekkoSession.max_state_bytes before more bodies stop the session.",
                    get_name(),
                    bytes,
                    bodies,
                    limit));
    }
}

void GekkoPhysicsWorld::advance() {
    if (space) {
        space->begin_tick();
    }
}

void GekkoPhysicsWorld::post_advance() {
    if (space) {
        space->step();
    }
}

Array GekkoPhysicsWorld::save_state() const {
    Array state;
    if (space) {
        PackedByteArray bytes = space->save();
        check_state_bytes(int(bytes.size()));
        state.push_back(bytes);
    }
    return state;
}

void GekkoPhysicsWorld::load_state(const Array& state) {
    if (space && state.size() > 0) {
        space->load(state[0]);
    }
}

void GekkoPhysicsWorld::pre_load() {
    if (space) {
        space->begin_load();
    }
}

void GekkoPhysicsWorld::post_load() {
    if (space) {
        space->end_load();
    }
}

int GekkoPhysicsWorld::session_ticks_per_second() const {
    for (Node* node = get_parent(); node; node = node->get_parent()) {
        for (int i = 0; i < node->get_child_count(); i++) {
            if (GekkoSession* session = Object::cast_to<GekkoSession>(node->get_child(i))) {
                return session->get_ticks_per_second();
            }
        }
    }
    return 60;
}

void GekkoPhysicsWorld::_notification(int what) {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    if (what == NOTIFICATION_ENTER_TREE) {
        space = std::make_unique<PhysicsSpace>(WorldDef{
            .type = is_2d() ? WorldType::World2D : WorldType::World3D,
            .gravity = initial_gravity(),
            .ticks_per_second = Unit{session_ticks_per_second()},
            .solver_iterations = uint8_t(solver_iterations),
        });
    } else if (what == NOTIFICATION_EXIT_TREE) {
        space.reset();
    }
}

void GekkoPhysicsWorld::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_solver_iterations", "iterations"),
                         &GekkoPhysicsWorld::set_solver_iterations);
    ClassDB::bind_method(D_METHOD("get_solver_iterations"),
                         &GekkoPhysicsWorld::get_solver_iterations);
    ClassDB::bind_method(D_METHOD("raycast", "from", "to", "mask", "exclude"),
                         &GekkoPhysicsWorld::raycast,
                         DEFVAL(int64_t(ALL_LAYERS)),
                         DEFVAL(Variant()));
    ClassDB::bind_method(D_METHOD("cast_shape", "shape", "from", "to", "mask", "exclude"),
                         &GekkoPhysicsWorld::cast_shape,
                         DEFVAL(int64_t(ALL_LAYERS)),
                         DEFVAL(Variant()));
    ClassDB::bind_method(D_METHOD("overlap_shape", "shape", "position", "mask", "exclude"),
                         &GekkoPhysicsWorld::overlap_shape,
                         DEFVAL(int64_t(ALL_LAYERS)),
                         DEFVAL(Variant()));
    ClassDB::bind_method(D_METHOD("get_checksum"), &GekkoPhysicsWorld::get_checksum);
    ClassDB::bind_method(D_METHOD("get_body_count"), &GekkoPhysicsWorld::get_body_count);
    ClassDB::bind_method(D_METHOD("get_state_bytes"), &GekkoPhysicsWorld::get_state_bytes);

    ADD_PROPERTY(PropertyInfo(Variant::INT, "solver_iterations", PROPERTY_HINT_RANGE, "1,32,1"),
                 "set_solver_iterations",
                 "get_solver_iterations");
}

bool GekkoPhysicsWorld2D::is_2d() const {
    return true;
}

void GekkoPhysicsWorld2D::set_gravity(const Vector2& value) {
    gravity = value;
}

Vector2 GekkoPhysicsWorld2D::get_gravity() const {
    return gravity;
}

void GekkoPhysicsWorld2D::set_fixed_gravity(const Vector2i& value) {
    set_gravity_fixed(fx_vec3(value));
}

Vector2i GekkoPhysicsWorld2D::get_fixed_gravity() const {
    return fx_vector2i(get_gravity_fixed());
}

Vec3 GekkoPhysicsWorld2D::initial_gravity() const {
    return authored_vec3(gravity);
}

void GekkoPhysicsWorld2D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_gravity", "gravity"), &GekkoPhysicsWorld2D::set_gravity);
    ClassDB::bind_method(D_METHOD("get_gravity"), &GekkoPhysicsWorld2D::get_gravity);
    ClassDB::bind_method(D_METHOD("set_fixed_gravity", "gravity"),
                         &GekkoPhysicsWorld2D::set_fixed_gravity);
    ClassDB::bind_method(D_METHOD("get_fixed_gravity"), &GekkoPhysicsWorld2D::get_fixed_gravity);

    ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "gravity", PROPERTY_HINT_NONE, "suffix:px/s²"),
                 "set_gravity",
                 "get_gravity");
    ADD_PROPERTY(
        PropertyInfo(
            Variant::VECTOR2I, "fixed_gravity", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NONE),
        "set_fixed_gravity",
        "get_fixed_gravity");
}

void GekkoPhysicsWorld3D::set_gravity(const Vector3& value) {
    gravity = value;
}

Vector3 GekkoPhysicsWorld3D::get_gravity() const {
    return gravity;
}

void GekkoPhysicsWorld3D::set_fixed_gravity(const Vector3i& value) {
    set_gravity_fixed(fx_vec3(value));
}

Vector3i GekkoPhysicsWorld3D::get_fixed_gravity() const {
    return fx_vector3i(get_gravity_fixed());
}

Vec3 GekkoPhysicsWorld3D::initial_gravity() const {
    return authored_vec3(gravity);
}

void GekkoPhysicsWorld3D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_gravity", "gravity"), &GekkoPhysicsWorld3D::set_gravity);
    ClassDB::bind_method(D_METHOD("get_gravity"), &GekkoPhysicsWorld3D::get_gravity);
    ClassDB::bind_method(D_METHOD("set_fixed_gravity", "gravity"),
                         &GekkoPhysicsWorld3D::set_fixed_gravity);
    ClassDB::bind_method(D_METHOD("get_fixed_gravity"), &GekkoPhysicsWorld3D::get_fixed_gravity);

    ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "gravity", PROPERTY_HINT_NONE, "suffix:m/s²"),
                 "set_gravity",
                 "get_gravity");
    ADD_PROPERTY(
        PropertyInfo(
            Variant::VECTOR3I, "fixed_gravity", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NONE),
        "set_fixed_gravity",
        "get_fixed_gravity");
}
