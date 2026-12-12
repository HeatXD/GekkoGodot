#pragma once

#include "gekko_transport.h"

#include <cstdint>
#include <gekkonet.h>
#include <random>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace godot {

struct GekkoMessage {
    int32_t peer;
    Dictionary body;
};

class PacketRouter {
  public:
    void attach(const Ref<GekkoTransport>& transport, Node* session);
    void detach();
    bool is_attached() const;

    int32_t local_peer() const;

    void poll();
    std::vector<GekkoMessage> take_messages();

    void send_message(int32_t peer, const Dictionary& body);
    void send_game_packet(int32_t peer, const char* data, int length);

    GekkoNetAdapter* adapter();

    class ActiveScope {
      public:
        explicit ActiveScope(PacketRouter& router);
        ~ActiveScope();

      private:
        PacketRouter* previous;
    };

  private:
    enum class Kind : uint8_t {
        Game,
        Message,
        Ack,
    };

    struct PendingMessage {
        int32_t peer;
        uint32_t id;
        PackedByteArray packet;
        uint64_t last_sent;
    };

    struct DelayedPacket {
        uint64_t release_msec;
        GekkoPacket packet;
    };

    struct ReceivedGamePacket {
        int32_t peer;
        PackedByteArray bytes;
        GekkoNetResult result;
    };

    void route(const GekkoPacket& packet);
    void receive_through_simulated_network(std::vector<GekkoPacket> packets);
    void acknowledge(int32_t peer, uint32_t id);
    void resend_unacknowledged();

    GekkoNetResult** hand_game_packets_to_gekko(int* length);

    static void send_data(GekkoNetAddress* addr, const char* data, int length);
    static GekkoNetResult** receive_data(int* length);
    static void free_data(void* data);

    static PacketRouter* active;

    Ref<GekkoTransport> transport;
    std::vector<GekkoPacket> game_packets;
    std::vector<ReceivedGamePacket> handed_to_gekko;
    std::vector<GekkoNetResult*> results;
    std::vector<GekkoMessage> messages;
    std::vector<DelayedPacket> delayed;
    std::minstd_rand network_random{std::random_device{}()};
    std::vector<PendingMessage> pending;
    std::unordered_map<int32_t, std::unordered_set<uint32_t>> seen_messages;
    uint32_t next_message_id = 1;
    GekkoNetAdapter net_adapter{send_data, receive_data, free_data};
};

} // namespace godot
