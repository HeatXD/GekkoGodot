#pragma once

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/gdvirtual.gen.inc>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <vector>

namespace godot {

struct GekkoPacket {
    int32_t peer;
    PackedByteArray bytes;
};

class GekkoTransport : public RefCounted {
    GDCLASS(GekkoTransport, RefCounted)

  public:
    virtual void open(Node* session);
    virtual void close();

    virtual int32_t get_local_peer();
    virtual void send(int32_t peer, const PackedByteArray& packet);
    virtual void poll();

    void receive(int32_t peer, const PackedByteArray& packet);
    std::vector<GekkoPacket> take_received();

  protected:
    static void _bind_methods();

    GDVIRTUAL0R(int32_t, _get_local_peer)
    GDVIRTUAL2(_send, int32_t, PackedByteArray)
    GDVIRTUAL0(_poll)

  private:
    std::vector<GekkoPacket> received;
};

} // namespace godot
