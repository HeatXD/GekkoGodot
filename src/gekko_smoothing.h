#pragma once

#include <godot_cpp/classes/node.hpp>

namespace godot {

class GekkoSmoothing : public Node {
    GDCLASS(GekkoSmoothing, Node)

  public:
    void set_visual(const NodePath& value);
    NodePath get_visual() const;

    void set_blend_ticks(int value);
    int get_blend_ticks() const;

    void set_snap_distance(double value);
    double get_snap_distance() const;

    void set_interpolate(bool value);
    bool is_interpolating() const;

    Vector3 get_offset() const;
    bool is_blending() const;

    void record(int tick);
    void present(int tick);
    void draw(double fraction);
    void reset();

    PackedStringArray _get_configuration_warnings() const override;

  protected:
    static void _bind_methods();
    void _notification(int what);

  private:
    Vector3 entity_position() const;
    Node* visual_node() const;
    void capture_rest_position();
    void apply_offset(const Vector3& total);

    NodePath visual;
    int blend_ticks = 6;
    double snap_distance = 64.0;
    bool interpolate = true;

    Vector3 offset;
    int remaining_ticks = 0;
    Vector3 rest_position;
    Vector3 previous_position;
    Vector3 presented_position;
    Vector3 corrected_position;
    int presented_tick = -1;
    bool corrected = false;
};

} // namespace godot
