#include "gekko_settings.h"

#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>

using namespace godot;

static const char* STRESS_LOCAL_PLAY = "gekko/debug/stress_local_play";
static const char* STRESS_CHECK_DISTANCE = "gekko/debug/stress_check_distance";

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
