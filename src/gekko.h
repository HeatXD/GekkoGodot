#pragma once

#include "gekko_input.h"

#include <godot_cpp/classes/object.hpp>

namespace godot {

class GekkoSession;

class Gekko : public Object {
    GDCLASS(Gekko, Object)

  public:
    Gekko();
    ~Gekko() override;

    static Gekko* get_singleton();

    void set_running_session(GekkoSession* session);
    void clear_running_session(GekkoSession* session);
    GekkoSession* get_session() const;

    int get_tick() const;
    bool is_resimulating() const;
    Ref<GekkoInput> get_input(int handle) const;

    int64_t randi();
    int64_t randi_range(int64_t from, int64_t to);
    double randf();

    void notify_sync_nodes_changed();

  protected:
    static void _bind_methods();

  private:
    bool require_session(const char* method) const;

    static Gekko* singleton;
    GekkoSession* session = nullptr;
};

} // namespace godot
