#pragma once

#include "gekko_state_node.h"

#include <godot_cpp/classes/packed_scene.hpp>
#include <vector>

namespace godot {

class GekkoSpawner : public GekkoStateNode {
    GDCLASS(GekkoSpawner, GekkoStateNode)

  public:
    Node* spawn(const Ref<PackedScene>& scene, const Variant& data = Variant());
    void despawn(Node* node);
    int get_spawn_count() const;

    Array save_state() const override;
    void load_state(const Array& state) override;

  protected:
    static void _bind_methods();

  private:
    struct Spawn {
        String name;
        String scene_path;
        Variant data;
    };

    Node* instantiate(const Spawn& spawn);
    void remove(Node* node);
    bool is_spawned(const String& name) const;

    std::vector<Spawn> spawns;
    int64_t next_id = 0;
};

} // namespace godot
