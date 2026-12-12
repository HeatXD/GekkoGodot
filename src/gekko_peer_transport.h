#pragma once

#include "gekko_transport.h"

#include <godot_cpp/classes/scene_multiplayer.hpp>

namespace godot {

class GekkoPeerTransport : public GekkoTransport {
    GDCLASS(GekkoPeerTransport, GekkoTransport)

  public:
    void open(Node* session) override;
    void close() override;

    int32_t get_local_peer() override;
    void send(int32_t peer, const PackedByteArray& packet) override;
    void poll() override;

  protected:
    static void _bind_methods();

  private:
    void on_peer_packet(int32_t peer, const PackedByteArray& packet);

    Ref<SceneMultiplayer> multiplayer;
};

} // namespace godot
