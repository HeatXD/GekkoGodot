#pragma once

#include <godot_cpp/classes/node.hpp>

namespace godot {

class GekkoStateNode : public Node {
    GDCLASS(GekkoStateNode, Node)

  public:
    virtual void advance();
    virtual void post_advance();
    virtual void pre_load();
    virtual void post_load();
    virtual Array save_state() const;
    virtual void load_state(const Array& state);

  protected:
    static void _bind_methods();
    void _notification(int what);
};

} // namespace godot
