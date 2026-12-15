#include "gekko_editor_plugin.h"

#include "gekko_body_3d.h"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>

using namespace godot;

static PackedVector3Array line_segments(const Ref<ArrayMesh>& mesh) {
    PackedVector3Array lines;
    for (int i = 0; mesh.is_valid() && i < mesh->get_surface_count(); i++) {
        if (mesh->surface_get_primitive_type(i) == Mesh::PRIMITIVE_LINES) {
            lines.append_array(mesh->surface_get_arrays(i)[Mesh::ARRAY_VERTEX]);
        }
    }
    return lines;
}

GekkoColliderGizmo3D::GekkoColliderGizmo3D() {
    Color color = collision_color(false);
    float value = color.get_v();
    create_material("shape", color);
    create_material("disabled", Color(value, value, value, 0.65f));
}

bool GekkoColliderGizmo3D::_has_gizmo(Node3D* node) const {
    return Object::cast_to<GekkoCollider3D>(node) != nullptr;
}

String GekkoColliderGizmo3D::_get_gizmo_name() const {
    return "GekkoCollider3D";
}

void GekkoColliderGizmo3D::_redraw(const Ref<EditorNode3DGizmo>& gizmo) {
    gizmo->clear();
    GekkoCollider3D* collider = Object::cast_to<GekkoCollider3D>(gizmo->get_node_3d());
    if (!collider || collider->get_shape().is_null()) {
        return;
    }

    PackedVector3Array lines =
        line_segments(collider->get_shape()->debug_shape()->get_debug_mesh());
    gizmo->add_lines(lines,
                     get_material(collider->is_drawn_disabled() ? "disabled" : "shape", gizmo));
    gizmo->add_collision_segments(lines);
}

void GekkoColliderGizmo3D::_bind_methods() {}

void GekkoEditorPlugin::_enter_tree() {
    collider_gizmo.instantiate();
    add_node_3d_gizmo_plugin(collider_gizmo);
}

void GekkoEditorPlugin::_exit_tree() {
    remove_node_3d_gizmo_plugin(collider_gizmo);
    collider_gizmo.unref();
}

void GekkoEditorPlugin::_bind_methods() {}
