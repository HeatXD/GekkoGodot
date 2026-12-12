#pragma once

#include "gekko_input.h"

#include <godot_cpp/classes/audio_stream.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/packed_scene.hpp>
#include <set>
#include <tuple>
#include <unordered_map>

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

    Node* play_sound(const Ref<AudioStream>& stream,
                     const Variant& position = Variant(),
                     double volume_db = 0.0,
                     const StringName& bus = "Master");
    Node* spawn_effect(const Ref<PackedScene>& scene,
                       Node* parent = nullptr,
                       const Variant& position = Variant());
    void reset_physics_interpolation(Node* node);

    void notify_sync_nodes_changed();
    void begin_tick(int tick);

  protected:
    static void _bind_methods();

  private:
    bool require_session(const char* method) const;
    bool claim_cosmetic(uint64_t key);
    Node* default_parent() const;

    static Gekko* singleton;
    GekkoSession* session = nullptr;
    std::set<std::tuple<int, uint64_t, int>> played_cosmetics;
    std::unordered_map<uint64_t, int> cosmetic_calls;
};

} // namespace godot
