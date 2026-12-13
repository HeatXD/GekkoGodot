#include "performance_meter.h"

#include <algorithm>
#include <cmath>
#include <godot_cpp/variant/variant.hpp>

using namespace godot;

static const double SMOOTHING = 0.05;
static const int MAX_BUDGET = 999;

static double smooth(double average, double sample) {
    return average == 0.0 ? sample : average + (sample - average) * SMOOTHING;
}

double Stopwatch::elapsed_usec() const {
    auto elapsed = std::chrono::steady_clock::now() - start;
    return std::chrono::duration<double, std::micro>(elapsed).count();
}

void PerformanceMeter::reset() {
    *this = PerformanceMeter();
}

void PerformanceMeter::record_tick(double usec) {
    tick_usec = smooth(tick_usec, usec);
}

void PerformanceMeter::record_save(double usec) {
    save_usec = smooth(save_usec, usec);
}

void PerformanceMeter::record_load(double usec) {
    load_usec = smooth(load_usec, usec);
}

void PerformanceMeter::record_update(double usec) {
    update_usec = smooth(update_usec, usec);
    recent_updates[next_update] = usec;
    next_update = (next_update + 1) % RECENT_UPDATES;
}

int PerformanceMeter::rollback_budget(double frame_usec) const {
    double per_tick = tick_usec + save_usec;
    if (per_tick <= 0.0) {
        return MAX_BUDGET;
    }

    double ticks = std::floor((frame_usec - load_usec) / per_tick);
    return int(std::clamp(ticks, 0.0, double(MAX_BUDGET)));
}

Dictionary PerformanceMeter::describe(double frame_usec) const {
    Dictionary performance;
    performance["tick_usec"] = tick_usec;
    performance["save_usec"] = save_usec;
    performance["load_usec"] = load_usec;
    performance["update_usec"] = update_usec;
    performance["update_peak_usec"] =
        *std::max_element(recent_updates.begin(), recent_updates.end());
    performance["frame_usec"] = frame_usec;
    performance["rollback_budget"] = rollback_budget(frame_usec);
    return performance;
}
