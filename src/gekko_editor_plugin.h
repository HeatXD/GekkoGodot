#pragma once

#include <godot_cpp/classes/editor_node3d_gizmo.hpp>
#include <godot_cpp/classes/editor_node3d_gizmo_plugin.hpp>
#include <godot_cpp/classes/editor_plugin.hpp>

namespace godot {

class GekkoColliderGizmo3D : public EditorNode3DGizmoPlugin {
    GDCLASS(GekkoColliderGizmo3D, EditorNode3DGizmoPlugin)

  public:
    GekkoColliderGizmo3D();

    bool _has_gizmo(Node3D* node) const override;
    String _get_gizmo_name() const override;
    void _redraw(const Ref<EditorNode3DGizmo>& gizmo) override;

  protected:
    static void _bind_methods();
};

class GekkoEditorPlugin : public EditorPlugin {
    GDCLASS(GekkoEditorPlugin, EditorPlugin)

  public:
    void _enter_tree() override;
    void _exit_tree() override;

  protected:
    static void _bind_methods();

  private:
    Ref<GekkoColliderGizmo3D> collider_gizmo;
};

} // namespace godot
