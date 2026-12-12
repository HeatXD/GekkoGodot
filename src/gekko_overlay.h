#pragma once

#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/label.hpp>

namespace godot {

class GekkoOverlay : public CanvasLayer {
    GDCLASS(GekkoOverlay, CanvasLayer)

  public:
    void _ready() override;
    void _process(double delta) override;
    void _unhandled_key_input(const Ref<InputEvent>& event) override;

  protected:
    static void _bind_methods();

  private:
    String describe_stats() const;

    Label* label = nullptr;
};

} // namespace godot
