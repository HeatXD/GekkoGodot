#include "gekko_peer_transport.h"

#include <godot_cpp/classes/multiplayer_peer.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void GekkoPeerTransport::open(Node* session) {
    close();

    multiplayer =
        Ref<SceneMultiplayer>(Object::cast_to<SceneMultiplayer>(session->get_multiplayer().ptr()));
    if (multiplayer.is_null()) {
        UtilityFunctions::push_error(
            "GekkoPeerTransport needs the scene tree to use SceneMultiplayer.");
        return;
    }

    multiplayer->set_server_relay_enabled(false);
    multiplayer->connect("peer_packet", callable_mp(this, &GekkoPeerTransport::on_peer_packet));
}

void GekkoPeerTransport::close() {
    if (multiplayer.is_null()) {
        return;
    }

    Callable on_packet = callable_mp(this, &GekkoPeerTransport::on_peer_packet);
    if (multiplayer->is_connected("peer_packet", on_packet)) {
        multiplayer->disconnect("peer_packet", on_packet);
    }

    multiplayer.unref();
}

int32_t GekkoPeerTransport::get_local_peer() {
    if (multiplayer.is_null() || !multiplayer->has_multiplayer_peer()) {
        return 0;
    }

    return multiplayer->get_unique_id();
}

void GekkoPeerTransport::send(int32_t peer, const PackedByteArray& packet) {
    if (multiplayer.is_null() || !multiplayer->has_multiplayer_peer()) {
        return;
    }

    multiplayer->send_bytes(packet, peer, MultiplayerPeer::TRANSFER_MODE_UNRELIABLE, 0);
}

void GekkoPeerTransport::poll() {}

void GekkoPeerTransport::on_peer_packet(int32_t peer, const PackedByteArray& packet) {
    receive(peer, packet);
}

void GekkoPeerTransport::_bind_methods() {}
