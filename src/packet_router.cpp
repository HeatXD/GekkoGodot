#include "packet_router.h"

#include "gekko_settings.h"

#include <cstring>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static const uint64_t MESSAGE_RESEND_MSEC = 100;
static const int MESSAGE_HEADER_SIZE = 5;

PacketRouter* PacketRouter::active = nullptr;

static void write_u32(PackedByteArray& bytes, int offset, uint32_t value) {
    std::memcpy(bytes.ptrw() + offset, &value, sizeof(value));
}

static uint64_t now_msec() {
    return Time::get_singleton()->get_ticks_msec();
}

static uint32_t read_u32(const PackedByteArray& bytes, int offset) {
    uint32_t value = 0;
    std::memcpy(&value, bytes.ptr() + offset, sizeof(value));
    return value;
}

void PacketRouter::attach(const Ref<GekkoTransport>& new_transport, Node* session) {
    detach();
    transport = new_transport;
    transport->open(session);
}

void PacketRouter::detach() {
    if (transport.is_valid()) {
        transport->close();
    }

    transport.unref();
    game_packets.clear();
    messages.clear();
    delayed.clear();
    pending.clear();
    seen_messages.clear();
}

bool PacketRouter::is_attached() const {
    return transport.is_valid();
}

int32_t PacketRouter::local_peer() const {
    if (transport.is_null()) {
        return 0;
    }

    return transport->get_local_peer();
}

void PacketRouter::poll() {
    if (transport.is_null()) {
        return;
    }

    transport->poll();

    receive_through_simulated_network(transport->take_received());
    resend_unacknowledged();
}

void PacketRouter::receive_through_simulated_network(std::vector<GekkoPacket> packets) {
    SimulatedNetwork network = GekkoSettings::simulated_network();
    if (!network.is_active() && delayed.empty()) {
        for (const GekkoPacket& packet : packets) {
            route(packet);
        }
        return;
    }

    std::uniform_int_distribution<int> percent(0, 99);
    std::uniform_int_distribution<int> jitter(0, network.jitter_ms);
    uint64_t now = now_msec();

    for (GekkoPacket& packet : packets) {
        if (percent(network_random) < network.packet_loss_percent) {
            continue;
        }

        uint64_t delay = network.latency_ms + jitter(network_random);
        delayed.push_back({now + delay, std::move(packet)});
    }

    std::vector<DelayedPacket> waiting;
    for (DelayedPacket& entry : delayed) {
        if (entry.release_msec <= now) {
            route(entry.packet);
        } else {
            waiting.push_back(std::move(entry));
        }
    }
    delayed.swap(waiting);
}

std::vector<GekkoMessage> PacketRouter::take_messages() {
    std::vector<GekkoMessage> taken;
    taken.swap(messages);
    return taken;
}

void PacketRouter::send_message(int32_t peer, const Dictionary& body) {
    if (transport.is_null()) {
        return;
    }

    PackedByteArray encoded = UtilityFunctions::var_to_bytes(body);
    PackedByteArray packet;
    packet.resize(MESSAGE_HEADER_SIZE + encoded.size());
    packet[0] = uint8_t(Kind::Message);
    write_u32(packet, 1, next_message_id);
    std::memcpy(packet.ptrw() + MESSAGE_HEADER_SIZE, encoded.ptr(), encoded.size());

    transport->send(peer, packet);
    pending.push_back({peer, next_message_id, packet, now_msec()});
    next_message_id++;
}

void PacketRouter::send_game_packet(int32_t peer, const char* data, int length) {
    if (transport.is_null()) {
        return;
    }

    PackedByteArray packet;
    packet.resize(length + 1);
    packet[0] = uint8_t(Kind::Game);
    std::memcpy(packet.ptrw() + 1, data, length);

    transport->send(peer, packet);
}

GekkoNetAdapter* PacketRouter::adapter() {
    return &net_adapter;
}

void PacketRouter::route(const GekkoPacket& packet) {
    if (packet.bytes.is_empty()) {
        return;
    }

    Kind kind = Kind(packet.bytes[0]);

    if (kind == Kind::Game) {
        game_packets.push_back({packet.peer, packet.bytes.slice(1)});
        return;
    }

    if (packet.bytes.size() < MESSAGE_HEADER_SIZE) {
        return;
    }

    uint32_t id = read_u32(packet.bytes, 1);

    if (kind == Kind::Ack) {
        std::erase_if(pending, [&](const PendingMessage& message) {
            return message.peer == packet.peer && message.id == id;
        });
        return;
    }

    if (kind != Kind::Message) {
        return;
    }

    acknowledge(packet.peer, id);

    if (!seen_messages[packet.peer].insert(id).second) {
        return;
    }

    Variant body = UtilityFunctions::bytes_to_var(packet.bytes.slice(MESSAGE_HEADER_SIZE));
    if (body.get_type() == Variant::DICTIONARY) {
        messages.push_back({packet.peer, body});
    }
}

void PacketRouter::acknowledge(int32_t peer, uint32_t id) {
    PackedByteArray ack;
    ack.resize(MESSAGE_HEADER_SIZE);
    ack[0] = uint8_t(Kind::Ack);
    write_u32(ack, 1, id);
    transport->send(peer, ack);
}

void PacketRouter::resend_unacknowledged() {
    uint64_t now = now_msec();

    for (PendingMessage& message : pending) {
        if (now - message.last_sent < MESSAGE_RESEND_MSEC) {
            continue;
        }

        transport->send(message.peer, message.packet);
        message.last_sent = now;
    }
}

GekkoNetResult** PacketRouter::hand_game_packets_to_gekko(int* length) {
    handed_to_gekko.clear();
    results.clear();

    handed_to_gekko.reserve(game_packets.size());
    results.reserve(game_packets.size());

    for (GekkoPacket& packet : game_packets) {
        handed_to_gekko.push_back({packet.peer, packet.bytes, {}});
    }
    game_packets.clear();

    for (ReceivedGamePacket& packet : handed_to_gekko) {
        packet.result.addr.data = &packet.peer;
        packet.result.addr.size = sizeof(packet.peer);
        packet.result.data = packet.bytes.ptrw();
        packet.result.data_len = packet.bytes.size();
        results.push_back(&packet.result);
    }

    *length = int(results.size());
    return results.data();
}

void PacketRouter::send_data(GekkoNetAddress* addr, const char* data, int length) {
    if (!active || !addr || addr->size != sizeof(int32_t)) {
        return;
    }

    int32_t peer = 0;
    std::memcpy(&peer, addr->data, sizeof(peer));
    active->send_game_packet(peer, data, length);
}

GekkoNetResult** PacketRouter::receive_data(int* length) {
    if (!active) {
        *length = 0;
        return nullptr;
    }

    return active->hand_game_packets_to_gekko(length);
}

void PacketRouter::free_data(void* data) {}

PacketRouter::ActiveScope::ActiveScope(PacketRouter& router) : previous(active) {
    active = &router;
}

PacketRouter::ActiveScope::~ActiveScope() {
    active = previous;
}
