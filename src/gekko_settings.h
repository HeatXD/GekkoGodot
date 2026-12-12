#pragma once

class GekkoSettings {
  public:
    static void register_defaults();

    static bool stress_local_play();
    static int stress_check_distance();
    static bool tick_log();
    static bool record_matches();
    static bool overlay();
    static bool unsynced_detector();
};
