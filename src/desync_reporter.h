#pragma once

#include <cstdint>
#include <deque>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <unordered_map>
#include <vector>

namespace godot {

class DesyncReporter {
  public:
    void reset(bool keep_tick_log, const HashMap<uint64_t, String>* node_paths);
    void record_save(int tick, uint32_t checksum, const PackedByteArray& state);

    bool has_reported() const;

    Dictionary compare_resimulation(Dictionary report, Node* root);

    Dictionary describe_hashes(int tick, uint32_t checksum) const;
    void await_remote(const Dictionary& report);
    void receive_remote(const Dictionary& message);
    std::vector<Dictionary> take_finished(Node* root);

  private:
    struct Snapshot {
        int tick;
        uint32_t checksum;
        PackedByteArray state;
    };

    struct LoggedTick {
        int tick = -1;
        Array inputs;
        Dictionary hashes;
    };

    struct PendingReport {
        Dictionary report;
        uint64_t deadline;
    };

    struct Side {
        String label;
        Dictionary states;
        Dictionary hashes;
    };

    const Snapshot* find(int tick, uint32_t checksum) const;
    Dictionary node_states(const PackedByteArray& state) const;
    Side side_of(const String& label, int tick, uint32_t checksum) const;
    Dictionary finish(Dictionary report, const Side& here, const Side& there, Node* root);
    String describe_tick_log(int up_to_tick) const;

    std::deque<Snapshot> snapshots;
    std::vector<LoggedTick> tick_log;
    std::vector<PendingReport> pending;
    std::unordered_map<int, Dictionary> remote_hashes;
    bool reported = false;
    const HashMap<uint64_t, String>* paths = nullptr;
};

} // namespace godot
