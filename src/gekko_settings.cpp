#include "gekko_settings.h"

#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>

using namespace godot;

static const char* STRESS_LOCAL_PLAY = "gekko/debug/stress_local_play";
static const char* STRESS_CHECK_DISTANCE = "gekko/debug/stress_check_distance";
static const char* TICK_LOG = "gekko/debug/tick_log";
static const char* RECORD_MATCHES = "gekko/debug/record_matches";
static const char* OVERLAY = "gekko/debug/overlay";
static const char* MATCH_LOG = "gekko/debug/match_log";
static const char* UNSYNCED_DETECTOR = "gekko/debug/unsynced_detector";
static const char* SIMULATED_LATENCY = "gekko/debug/simulated_latency_ms";
static const char* SIMULATED_JITTER = "gekko/debug/simulated_jitter_ms";
static const char* SIMULATED_PACKET_LOSS = "gekko/debug/simulated_packet_loss";

static void
define_setting(const String& name, const Variant& default_value, const PropertyInfo& info) {
    ProjectSettings* settings = ProjectSettings::get_singleton();

    if (!settings->has_setting(name)) {
        settings->set_setting(name, default_value);
    }

    Dictionary property;
    property["name"] = name;
    property["type"] = info.type;
    property["hint"] = info.hint;
    property["hint_string"] = info.hint_string;

    settings->add_property_info(property);
    settings->set_initial_value(name, default_value);
}

void GekkoSettings::register_defaults() {
    define_setting(STRESS_LOCAL_PLAY, true, PropertyInfo(Variant::BOOL, STRESS_LOCAL_PLAY));
    define_setting(STRESS_CHECK_DISTANCE,
                   7,
                   PropertyInfo(Variant::INT, STRESS_CHECK_DISTANCE, PROPERTY_HINT_RANGE, "1,30"));
    define_setting(TICK_LOG, false, PropertyInfo(Variant::BOOL, TICK_LOG));
    define_setting(RECORD_MATCHES, false, PropertyInfo(Variant::BOOL, RECORD_MATCHES));
    define_setting(OVERLAY, false, PropertyInfo(Variant::BOOL, OVERLAY));
    define_setting(MATCH_LOG, true, PropertyInfo(Variant::BOOL, MATCH_LOG));
    define_setting(UNSYNCED_DETECTOR, true, PropertyInfo(Variant::BOOL, UNSYNCED_DETECTOR));
    define_setting(
        SIMULATED_LATENCY,
        0,
        PropertyInfo(Variant::INT, SIMULATED_LATENCY, PROPERTY_HINT_RANGE, "0,1000,1,suffix:ms"));
    define_setting(
        SIMULATED_JITTER,
        0,
        PropertyInfo(Variant::INT, SIMULATED_JITTER, PROPERTY_HINT_RANGE, "0,500,1,suffix:ms"));
    define_setting(
        SIMULATED_PACKET_LOSS,
        0,
        PropertyInfo(Variant::INT, SIMULATED_PACKET_LOSS, PROPERTY_HINT_RANGE, "0,90,1,suffix:%"));
}

bool GekkoSettings::stress_local_play() {
    if (!OS::get_singleton()->is_debug_build()) {
        return false;
    }

    return ProjectSettings::get_singleton()->get_setting(STRESS_LOCAL_PLAY, true);
}

int GekkoSettings::stress_check_distance() {
    return ProjectSettings::get_singleton()->get_setting(STRESS_CHECK_DISTANCE, 7);
}

bool GekkoSettings::tick_log() {
    return ProjectSettings::get_singleton()->get_setting(TICK_LOG, false);
}

bool GekkoSettings::record_matches() {
    return ProjectSettings::get_singleton()->get_setting(RECORD_MATCHES, false);
}

bool GekkoSettings::overlay() {
    return ProjectSettings::get_singleton()->get_setting(OVERLAY, false);
}

bool GekkoSettings::unsynced_detector() {
    if (!OS::get_singleton()->is_debug_build()) {
        return false;
    }

    return ProjectSettings::get_singleton()->get_setting(UNSYNCED_DETECTOR, true);
}

SimulatedNetwork GekkoSettings::simulated_network() {
    SimulatedNetwork network;
    if (!OS::get_singleton()->is_debug_build()) {
        return network;
    }

    ProjectSettings* settings = ProjectSettings::get_singleton();
    network.latency_ms = settings->get_setting(SIMULATED_LATENCY, 0);
    network.jitter_ms = settings->get_setting(SIMULATED_JITTER, 0);
    network.packet_loss_percent = settings->get_setting(SIMULATED_PACKET_LOSS, 0);
    return network;
}

bool GekkoSettings::match_log() {
    if (!OS::get_singleton()->is_debug_build()) {
        return false;
    }

    return ProjectSettings::get_singleton()->get_setting(MATCH_LOG, true);
}
