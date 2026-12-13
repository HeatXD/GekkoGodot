#include "gekko_overlay.h"

#include "gekko_session.h"
#include "gekko_settings.h"

#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/viewport.hpp>

using namespace godot;

static const int OVERLAY_LAYER = 128;
static const Vector2 OVERLAY_MARGIN = Vector2(8, 8);
static const int PANEL_PADDING = 8;
static const int FONT_SIZE = 13;
static const Color PANEL_COLOR = Color(0.05, 0.05, 0.08, 0.8);
static const char* DESYNC_COLOR = "#ff7366";
static const char* WARNING_COLOR = "#ffcc4d";
static const char* MODE_NAMES[] = {"idle", "local", "online", "replay", "spectating"};

void GekkoOverlay::_ready() {
    set_layer(OVERLAY_LAYER);
    set_visible(GekkoSettings::overlay());

    Ref<StyleBoxFlat> background;
    background.instantiate();
    background->set_bg_color(PANEL_COLOR);
    background->set_corner_radius_all(4);
    background->set_content_margin_all(PANEL_PADDING);

    panel = memnew(PanelContainer);
    panel->set_position(OVERLAY_MARGIN);
    panel->add_theme_stylebox_override("panel", background);
    add_child(panel);

    label = memnew(RichTextLabel);
    label->set_use_bbcode(true);
    label->set_fit_content(true);
    label->set_autowrap_mode(TextServer::AUTOWRAP_OFF);
    label->set_scroll_active(false);
    label->add_theme_font_size_override("normal_font_size", FONT_SIZE);
    panel->add_child(label);
}

void GekkoOverlay::_process(double delta) {
    if (is_visible()) {
        label->set_text(describe_stats());
        panel->reset_size();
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
    int mode = stats["mode"];
    bool stress = stats["stress"];

    String text = vformat("GekkoNet %s%s, tick %d\n",
                          MODE_NAMES[mode],
                          stress ? " (stress test)" : "",
                          stats["tick"]);

    if (stress) {
        text += vformat("%d ticks resimulated and checked\n", stats["resimulated_ticks"]);
    } else {
        text += vformat("rollbacks %d, last %d, max %d ticks\n",
                        rollback.get("count", 0),
                        rollback.get("last", 0),
                        rollback.get("max", 0));
        text += vformat("frames ahead %.1f at %.1f Hz, stalls %d\n",
                        stats.get("frames_ahead", 0.0),
                        stats.get("tick_rate", 0.0),
                        rollback.get("stalls", 0));
        text += vformat("input delay %d, runahead %d\n", stats["input_delay"], stats["runahead"]);
    }

    text += vformat("state %d B, peak %d B\n", stats["state_bytes"], stats["state_bytes_peak"]);
    text += describe_performance(stats);

    SimulatedNetwork network = GekkoSettings::simulated_network();
    if (mode == GekkoSession::MODE_ONLINE && network.is_active()) {
        text += vformat("simulating %d ms +%d ms jitter, %d%% loss\n",
                        network.latency_ms,
                        network.jitter_ms,
                        network.packet_loss_percent);
    }

    Dictionary peers = stats.get("peers", Dictionary());
    Array handles = peers.keys();
    for (int i = 0; i < handles.size(); i++) {
        Dictionary peer = peers[handles[i]];
        text += vformat(
            "P%d ping %d ms, jitter %.1f ms\n", int(handles[i]) + 1, peer["ping"], peer["jitter"]);
    }

    String desync = stats["last_desync"];
    if (!desync.is_empty()) {
        text += vformat("[color=%s]%s[/color]", DESYNC_COLOR, desync.replace("[", "[lb]"));
    }

    return text.strip_edges();
}

String GekkoOverlay::describe_performance(const Dictionary& stats) const {
    Dictionary performance = stats.get("performance", Dictionary());
    double frame_ms = double(performance.get("frame_usec", 0.0)) / 1000.0;
    double peak_ms = double(performance.get("update_peak_usec", 0.0)) / 1000.0;
    int budget = performance.get("rollback_budget", 0);
    int window = stats.get("max_prediction_window", 0);

    String text = vformat("tick %.2f ms, save %.2f ms, load %.2f ms\n",
                          double(performance.get("tick_usec", 0.0)) / 1000.0,
                          double(performance.get("save_usec", 0.0)) / 1000.0,
                          double(performance.get("load_usec", 0.0)) / 1000.0);

    String budget_line =
        vformat("rollback budget %d ticks, update peak %.2f of %.2f ms", budget, peak_ms, frame_ms);
    if (budget < window || peak_ms > frame_ms) {
        budget_line = vformat("[color=%s]%s[/color]", WARNING_COLOR, budget_line);
    }

    return text + budget_line + "\n";
}

void GekkoOverlay::_bind_methods() {}
