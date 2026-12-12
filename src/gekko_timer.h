#pragma once

#include "gekko_state_node.h"

namespace godot {

class GekkoTimer : public GekkoStateNode {
    GDCLASS(GekkoTimer, GekkoStateNode)

  public:
    void set_wait_ticks(int value);
    int get_wait_ticks() const;
    void set_one_shot(bool value);
    bool is_one_shot() const;
    void set_autostart(bool value);
    bool is_autostart() const;

    void start(int ticks = -1);
    void stop();
    bool is_stopped() const;
    int get_time_left() const;

    void advance() override;
    Array save_state() const override;
    void load_state(const Array& state) override;

  protected:
    static void _bind_methods();
    void _notification(int what);

  private:
    int wait_ticks = 60;
    bool one_shot = false;
    bool autostart = false;
    int time_left = 0;
    bool running = false;
};

} // namespace godot
