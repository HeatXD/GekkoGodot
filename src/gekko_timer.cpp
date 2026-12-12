#include "gekko_timer.h"

#include <algorithm>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void GekkoTimer::set_wait_ticks(int value) {
    wait_ticks = std::max(value, 1);
}

int GekkoTimer::get_wait_ticks() const {
    return wait_ticks;
}

void GekkoTimer::set_one_shot(bool value) {
    one_shot = value;
}

bool GekkoTimer::is_one_shot() const {
    return one_shot;
}

void GekkoTimer::set_autostart(bool value) {
    autostart = value;
}

bool GekkoTimer::is_autostart() const {
    return autostart;
}

void GekkoTimer::start(int ticks) {
    if (ticks > 0) {
        wait_ticks = ticks;
    }

    time_left = wait_ticks;
    running = true;
}

void GekkoTimer::stop() {
    time_left = 0;
    running = false;
}

bool GekkoTimer::is_stopped() const {
    return !running;
}

int GekkoTimer::get_time_left() const {
    return time_left;
}

void GekkoTimer::advance() {
    if (!running) {
        return;
    }

    time_left--;
    if (time_left > 0) {
        return;
    }

    if (one_shot) {
        running = false;
    } else {
        time_left = wait_ticks;
    }

    emit_signal("timeout");
}

Array GekkoTimer::save_state() const {
    Array state;
    state.push_back(wait_ticks);
    state.push_back(time_left);
    state.push_back(running);
    return state;
}

void GekkoTimer::load_state(const Array& state) {
    wait_ticks = state[0];
    time_left = state[1];
    running = state[2];
}

void GekkoTimer::_notification(int what) {
    if (what == NOTIFICATION_READY && autostart) {
        start();
    }
}

void GekkoTimer::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_wait_ticks", "ticks"), &GekkoTimer::set_wait_ticks);
    ClassDB::bind_method(D_METHOD("get_wait_ticks"), &GekkoTimer::get_wait_ticks);
    ClassDB::bind_method(D_METHOD("set_one_shot", "enabled"), &GekkoTimer::set_one_shot);
    ClassDB::bind_method(D_METHOD("is_one_shot"), &GekkoTimer::is_one_shot);
    ClassDB::bind_method(D_METHOD("set_autostart", "enabled"), &GekkoTimer::set_autostart);
    ClassDB::bind_method(D_METHOD("is_autostart"), &GekkoTimer::is_autostart);
    ClassDB::bind_method(D_METHOD("start", "ticks"), &GekkoTimer::start, DEFVAL(-1));
    ClassDB::bind_method(D_METHOD("stop"), &GekkoTimer::stop);
    ClassDB::bind_method(D_METHOD("is_stopped"), &GekkoTimer::is_stopped);
    ClassDB::bind_method(D_METHOD("get_time_left"), &GekkoTimer::get_time_left);

    ADD_PROPERTY(
        PropertyInfo(Variant::INT, "wait_ticks", PROPERTY_HINT_RANGE, "1,3600,1,or_greater"),
        "set_wait_ticks",
        "get_wait_ticks");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "one_shot"), "set_one_shot", "is_one_shot");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "autostart"), "set_autostart", "is_autostart");
    ADD_PROPERTY(
        PropertyInfo(Variant::INT, "time_left", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NONE),
        "",
        "get_time_left");

    ADD_SIGNAL(MethodInfo("timeout"));
}
