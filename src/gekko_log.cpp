#include "gekko_log.h"

#include <gekkonet.h>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static void forward_to_godot(GekkoLogLevel level, const char* message) {
    String text = String("GekkoNet: ") + String::utf8(message);

    switch (level) {
    case GekkoLogError:
        UtilityFunctions::push_error(text);
        break;
    case GekkoLogWarning:
        UtilityFunctions::push_warning(text);
        break;
    case GekkoLogInfo:
        UtilityFunctions::print_verbose(text);
        break;
    }
}

void GekkoLog::install() {
    gekko_set_log_callback(forward_to_godot);
}

void GekkoLog::uninstall() {
    gekko_set_log_callback(nullptr);
}
