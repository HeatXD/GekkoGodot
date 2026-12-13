#pragma once

#include <array>
#include <chrono>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

class Stopwatch {
  public:
    double elapsed_usec() const;

  private:
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
};

class PerformanceMeter {
  public:
    void reset();

    void record_tick(double usec);
    void record_save(double usec);
    void record_load(double usec);
    void record_update(double usec);

    int rollback_budget(double frame_usec) const;
    Dictionary describe(double frame_usec) const;

  private:
    static constexpr int RECENT_UPDATES = 60;

    double tick_usec = 0.0;
    double save_usec = 0.0;
    double load_usec = 0.0;
    double update_usec = 0.0;
    std::array<double, RECENT_UPDATES> recent_updates{};
    int next_update = 0;
};

} // namespace godot
