#include "gekko_transport.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void GekkoTransport::open(Node* session) {}

void GekkoTransport::close() {}

int32_t GekkoTransport::get_local_peer() {
    int32_t peer = 0;
    GDVIRTUAL_CALL(_get_local_peer, peer);
    return peer;
}

void GekkoTransport::send(int32_t peer, const PackedByteArray& packet) {
    GDVIRTUAL_CALL(_send, peer, packet);
}

void GekkoTransport::poll() {
    GDVIRTUAL_CALL(_poll);
}

void GekkoTransport::receive(int32_t peer, const PackedByteArray& packet) {
    received.push_back({peer, packet});
}

std::vector<GekkoPacket> GekkoTransport::take_received() {
    std::vector<GekkoPacket> packets;
    packets.swap(received);
    return packets;
}

void GekkoTransport::_bind_methods() {
    ClassDB::bind_method(D_METHOD("receive", "peer", "packet"), &GekkoTransport::receive);

    GDVIRTUAL_BIND(_get_local_peer);
    GDVIRTUAL_BIND(_send, "peer", "packet");
    GDVIRTUAL_BIND(_poll);
}
