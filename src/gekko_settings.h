#pragma once

class GekkoSettings {
  public:
    static void register_defaults();

    static bool stress_local_play();
    static int stress_check_distance();
};
