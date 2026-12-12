#include "gekko_overlay.h"

#include "gekko_session.h"
#include "gekko_settings.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/viewport.hpp>

using namespace godot;

static const int OVERLAY_LAYER = 128;
static const Vector2 OVERLAY_MARGIN = Vector2(8, 8);

void GekkoOverlay::_ready() {
    set_layer(OVERLAY_LAYER);
    set_visible(GekkoSettings::overlay());

    label = memnew(Label);
    label->set_position(OVERLAY_MARGIN);
    label->add_theme_color_override("font_outline_color", Color(0, 0, 0));
    label->add_theme_constant_override("outline_size", 4);
    add_child(label);
}

void GekkoOverlay::_process(double delta) {
    if (is_visible()) {
        label->set_text(describe_stats());
    }
}

void GekkoOverlay::_unhandled_key_input(const Ref<InputEvent>& event) {
    Ref<InputEventKey> key = event;
    if (!OS::get_singleton()->is_debug_build() || key.is_null() || !key->is_pressed() ||
        key->is_echo() || key->get_keycode() != KEY_F3) {
        return;
    }

    set_visible(!is_visible());
    get_viewport()->set_input_as_handled();
}

String GekkoOverlay::describe_stats() const {
    GekkoSession* session = Object::cast_to<GekkoSession>(get_parent());
    if (!session || !session->is_running()) {
        return "GekkoNet idle";
    }

    Dictionary stats = session->get_stats();
    Dictionary rollback = stats.get("rollback", Dictionary());

    String text = vformat("tick %d\n", stats["tick"]);
    text += vformat("frames ahead %.1f\n", stats.get("frames_ahead", 0.0));
    text += vformat("rollbacks %d, last %d, max %d\n",
                    rollback.get("count", 0),
                    rollback.get("last", 0),
                    rollback.get("max", 0));
    text += vformat("state %d B, peak %d B\n", stats["state_bytes"], stats["state_bytes_peak"]);

    Dictionary peers = stats.get("peers", Dictionary());
    Array handles = peers.keys();
    for (int i = 0; i < handles.size(); i++) {
        Dictionary peer = peers[handles[i]];
        text += vformat(
            "player %d ping %d ms, jitter %.1f ms\n", handles[i], peer["ping"], peer["jitter"]);
    }

    return text;
}

void GekkoOverlay::_bind_methods() {}
