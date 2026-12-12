#pragma once

struct SimulatedNetwork {
    int latency_ms = 0;
    int jitter_ms = 0;
    int packet_loss_percent = 0;

    bool is_active() const {
        return latency_ms > 0 || jitter_ms > 0 || packet_loss_percent > 0;
    }
};

class GekkoSettings {
  public:
    static void register_defaults();

    static bool stress_local_play();
    static int stress_check_distance();
    static bool tick_log();
    static bool record_matches();
    static bool overlay();
    static bool match_log();
    static bool unsynced_detector();
    static SimulatedNetwork simulated_network();
};
