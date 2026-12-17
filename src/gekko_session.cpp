#include "gekko_session.h"

#include "gekko.h"
#include "gekko_animation_player.h"
#include "gekko_overlay.h"
#include "gekko_peer_transport.h"
#include "gekko_settings.h"
#include "gekko_smoothing.h"
#include "gekko_state_node.h"
#include "gekko_sync.h"
#include "net_session.h"
#include "packet_router.h"
#include "state_codec.h"

#include <algorithm>
#include <cstring>
#include <functional>
#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/multiplayer_api.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {

static const int MAX_PREDICTION_WINDOW = 64;
static const int MAX_INPUT_BYTES_PER_PACKET = 1024;
static const int TESTED_PLAYERS = 8;
static const int MAX_PLAYERS = 255;
static const double DILATION_PER_FRAME_AHEAD = 0.01;
static const double MAX_DILATION = 0.03;
static const double FRAMES_AHEAD_DEAD_ZONE = 0.5;
static const int MAX_TICKS_PER_FRAME = 8;
static const int SPECTATOR_CATCH_UP_TICKS = 8;
static const double SPECTATOR_CATCH_UP_SPEED = 2.0;
static const int IDLE_CHECK_SPREAD = 16;
static const uint64_t MIN_USEC_BETWEEN_POLLS = 2000;
static const char* REPLAY_DIRECTORY = "user://gekko/replays";

static uint64_t make_seed() {
    return Time::get_singleton()->get_ticks_usec() ^
           (uint64_t(Time::get_singleton()->get_unix_time_from_system()) << 20);
}

GekkoSession::GekkoSession() : router(std::make_unique<PacketRouter>()) {
    local_action_prefixes.push_back("p1_");
    local_action_prefixes.push_back("p2_");
}

GekkoSession::~GekkoSession() = default;

void GekkoSession::set_input_schema(const Ref<GekkoInputSchema>& value) {
    input_schema = value;
    update_configuration_warnings();
}

Ref<GekkoInputSchema> GekkoSession::get_input_schema() const {
    return input_schema;
}

void GekkoSession::set_num_players(int value) {
    num_players = value;
    update_configuration_warnings();
}

int GekkoSession::get_num_players() const {
    return num_players;
}

void GekkoSession::set_max_spectators(int value) {
    max_spectators = value;
}

int GekkoSession::get_max_spectators() const {
    return max_spectators;
}

void GekkoSession::set_input_delay(int value) {
    input_delay = value;

    if (!network) {
        return;
    }

    for (const LocalPlayer& player : local_players) {
        gekko_set_local_delay(network->get(), player.handle, uint8_t(input_delay));
    }
}

int GekkoSession::get_input_delay() const {
    return input_delay;
}

void GekkoSession::set_runahead(int value) {
    runahead = value;

    if (network) {
        gekko_set_runahead(network->get(), uint8_t(runahead));
    }
}

int GekkoSession::get_runahead() const {
    return runahead;
}

void GekkoSession::set_polls_per_tick(int value) {
    polls_per_tick = std::max(value, 1);
}

int GekkoSession::get_polls_per_tick() const {
    return polls_per_tick;
}

void GekkoSession::set_prediction_window(int value) {
    prediction_window = std::clamp(value, 0, MAX_PREDICTION_WINDOW);

    if (network) {
        prediction_window = std::min(prediction_window, max_prediction_window);
        gekko_set_input_prediction_window(network->get(), uint8_t(prediction_window));
    }
    update_configuration_warnings();
}

int GekkoSession::get_prediction_window() const {
    return prediction_window;
}

void GekkoSession::set_max_prediction_window(int value) {
    if (network) {
        UtilityFunctions::push_error(
            "max_prediction_window can't change during a match. Set it before starting.");
        return;
    }

    max_prediction_window = std::clamp(value, 0, MAX_PREDICTION_WINDOW);
    update_configuration_warnings();
}

int GekkoSession::get_max_prediction_window() const {
    return max_prediction_window;
}

void GekkoSession::set_spectator_delay(int value) {
    spectator_delay = value;
}

int GekkoSession::get_spectator_delay() const {
    return spectator_delay;
}

void GekkoSession::set_rewind_limit(int value) {
    rewind_limit = std::max(value, 0);
}

int GekkoSession::get_rewind_limit() const {
    return rewind_limit;
}

void GekkoSession::set_rewind_interval(int value) {
    rewind_interval = std::max(value, 1);
}

int GekkoSession::get_rewind_interval() const {
    return rewind_interval;
}

void GekkoSession::set_playback_speed(double value) {
    playback_speed = value;
}

double GekkoSession::get_playback_speed() const {
    return playback_speed;
}

void GekkoSession::set_limited_saving(bool value) {
    limited_saving = value;
}

bool GekkoSession::is_limited_saving() const {
    return limited_saving;
}

void GekkoSession::set_desync_detection(bool value) {
    desync_detection = value;
}

bool GekkoSession::is_desync_detection() const {
    return desync_detection;
}

void GekkoSession::set_max_state_bytes(int value) {
    max_state_bytes = value;
}

int GekkoSession::get_max_state_bytes() const {
    return max_state_bytes;
}

void GekkoSession::set_disconnect_timeout_ms(int value) {
    disconnect_timeout_ms = value;

    if (network) {
        gekko_set_disconnect_timeout(network->get(), uint32_t(disconnect_timeout_ms));
    }
}

int GekkoSession::get_disconnect_timeout_ms() const {
    return disconnect_timeout_ms;
}

void GekkoSession::set_local_action_prefixes(const PackedStringArray& value) {
    local_action_prefixes = value;
}

PackedStringArray GekkoSession::get_local_action_prefixes() const {
    return local_action_prefixes;
}

void GekkoSession::set_autostart(bool value) {
    autostart = value;
}

bool GekkoSession::is_autostart() const {
    return autostart;
}

void GekkoSession::set_transport(const Ref<GekkoTransport>& value) {
    transport = value;

    if (is_inside_tree() && !Engine::get_singleton()->is_editor_hint()) {
        attach_transport();
    }
}

Ref<GekkoTransport> GekkoSession::get_transport() const {
    return transport;
}

void GekkoSession::start() {
    if (!can_start()) {
        return;
    }

    begin(MODE_LOCAL, PackedInt32Array(), 0, make_seed());
}

void GekkoSession::start_online(const PackedInt32Array& player_peer_ids) {
    if (!can_start()) {
        return;
    }

    int32_t local_peer = router->local_peer();
    if (local_peer == 0) {
        UtilityFunctions::push_error("GekkoSession.start_online() needs a connected transport. Set "
                                     "multiplayer.multiplayer_peer first.");
        return;
    }

    PackedInt32Array players = player_peer_ids;

    if (players.is_empty()) {
        if (!get_multiplayer()->is_server()) {
            UtilityFunctions::push_error("Only the host calls GekkoSession.start_online().");
            return;
        }

        players.push_back(local_peer);
        for (int32_t peer : get_multiplayer()->get_peers()) {
            if (players.size() < num_players) {
                players.push_back(peer);
            }
        }
    }

    if (players.size() != num_players) {
        UtilityFunctions::push_error(vformat(
            "GekkoSession needs %d players but %d are connected.", num_players, players.size()));
        return;
    }

    uint64_t seed = make_seed();

    Dictionary message;
    message["type"] = "start";
    message["players"] = players;
    message["seed"] = int64_t(seed);
    message["config"] = describe_config();
    message["host"] = local_peer;

    PackedInt32Array informed;
    for (int32_t peer : players) {
        if (peer != local_peer && !informed.has(peer)) {
            router->send_message(peer, message);
            informed.push_back(peer);
        }
    }

    begin(MODE_ONLINE, players, local_peer, seed);
    start_message = message;
}

void GekkoSession::spectate(int host_peer) {
    if (!can_start()) {
        return;
    }

    if (router->local_peer() == 0) {
        UtilityFunctions::push_error("GekkoSession.spectate() needs a connected transport. Set "
                                     "multiplayer.multiplayer_peer first.");
        return;
    }

    Dictionary message;
    message["type"] = "spectate";
    router->send_message(host_peer, message);
}

void GekkoSession::start_replay(const String& path) {
    if (!can_start()) {
        return;
    }

    PackedByteArray replay = FileAccess::get_file_as_bytes(path);
    network = std::make_unique<NetSession>(GekkoReplaySession);

    if (replay.is_empty() || !gekko_load_replay(network->get(), replay.ptr(), replay.size())) {
        network.reset();
        UtilityFunctions::push_error("GekkoSession could not load the replay " + path + ".");
        return;
    }

    unsigned int length = 0;
    const unsigned char* user_data = gekko_replay_user_data(network->get(), &length);
    PackedByteArray encoded_config;
    encoded_config.resize(length);
    if (length > 0) {
        std::memcpy(encoded_config.ptrw(), user_data, length);
    }

    Dictionary config = UtilityFunctions::bytes_to_var(encoded_config);
    set_num_players(config.get("num_players", num_players));
    replay_data = config.get("replay_data", Variant());
    config.erase("replay_data");

    String mismatch = find_config_mismatch(config);
    if (!mismatch.is_empty()) {
        network.reset();
        UtilityFunctions::push_error("GekkoSession cannot play the replay: " + mismatch + ".");
        return;
    }

    prepare_simulation(MODE_REPLAY, 0);
    enable_rewind();
}

void GekkoSession::stop() {
    stop_with_reason("stopped");
}

bool GekkoSession::disconnect_player(int handle) {
    if (mode != MODE_ONLINE ||
        std::find(remote_handles.begin(), remote_handles.end(), handle) == remote_handles.end()) {
        return false;
    }

    {
        PacketRouter::ActiveScope scope(*router);
        if (!gekko_disconnect_actor(network->get(), handle)) {
            return false;
        }
    }

    handle_session_events();
    return true;
}

bool GekkoSession::seek(int to_tick) {
    return network && is_playback() && gekko_seek(network->get(), to_tick);
}

Vector2i GekkoSession::get_playback_range() const {
    int frame = 0;
    int first = 0;
    int last = 0;
    if (!network || !gekko_playback_position(network->get(), &frame, &first, &last)) {
        return Vector2i(tick, tick);
    }

    return Vector2i(first, last);
}

bool GekkoSession::is_playback() const {
    return mode == MODE_REPLAY || mode == MODE_SPECTATE;
}

void GekkoSession::enable_rewind() {
    if (rewind_limit > 0) {
        gekko_enable_rewind(network->get(), uint32_t(rewind_limit), uint32_t(rewind_interval));
    }
}

void GekkoSession::apply_playback_speed() {
    if (!is_playback()) {
        return;
    }

    double speed = playback_speed;
    if (speed == 1.0 && is_catching_up()) {
        speed = SPECTATOR_CATCH_UP_SPEED;
    }

    if (speed != applied_playback_speed) {
        gekko_set_playback_speed(network->get(), float(speed));
        applied_playback_speed = speed;
    }
}

String GekkoSession::save_replay() {
    if (!recording) {
        UtilityFunctions::push_error(
            "GekkoSession.save_replay() needs gekko/debug/record_matches and a running match.");
        return String();
    }

    unsigned int length = 0;
    const unsigned char* replay = gekko_peek_recording(network->get(), &length);
    return write_replay(replay, length);
}

bool GekkoSession::is_running() const {
    return network != nullptr;
}

GekkoSession::Mode GekkoSession::get_mode() const {
    return mode;
}

PackedInt32Array GekkoSession::get_local_handles() const {
    PackedInt32Array handles;
    for (const LocalPlayer& player : local_players) {
        handles.push_back(player.handle);
    }
    return handles;
}

void GekkoSession::set_replay_data(const Variant& value) {
    replay_data = value;
}

Variant GekkoSession::get_replay_data() const {
    return replay_data;
}

Dictionary GekkoSession::get_stats() const {
    Dictionary stats;
    stats["tick"] = tick;
    stats["mode"] = mode;
    stats["state_bytes"] = state_bytes;
    stats["state_bytes_peak"] = state_bytes_peak;
    stats["stress"] = stress;
    stats["resimulated_ticks"] = resimulated_ticks;
    stats["input_delay"] = input_delay;
    stats["runahead"] = runahead;
    stats["max_prediction_window"] = max_prediction_window;
    stats["last_desync"] = last_desync;
    stats["performance"] = performance.describe(1000000.0 / ticks_per_second);

    if (!network) {
        return stats;
    }

    stats["frames_ahead"] = gekko_frames_ahead(network->get());
    stats["tick_rate"] = ticks_per_second * (1.0 - dilation);
    if (mode == MODE_SPECTATE) {
        stats["buffered_ticks"] = gekko_spectator_buffered_frames(network->get());
    }

    GekkoRollbackStats rollbacks{};
    gekko_rollback_stats(network->get(), &rollbacks);

    Dictionary rollback;
    rollback["count"] = rollbacks.total_count;
    rollback["last"] = rollbacks.last_frames;
    rollback["avg"] = rollbacks.avg_frames;
    rollback["max"] = rollbacks.max_frames;
    rollback["stalls"] = rollbacks.total_stalls;
    stats["rollback"] = rollback;

    Dictionary peers;
    for (int handle : remote_handles) {
        GekkoNetworkStats network_stats{};
        gekko_network_stats(network->get(), handle, &network_stats);

        Dictionary peer;
        peer["ping"] = network_stats.last_ping;
        peer["avg_ping"] = network_stats.avg_ping;
        peer["jitter"] = network_stats.jitter;
        peer["kb_sent"] = network_stats.kb_sent;
        peer["kb_received"] = network_stats.kb_received;
        peers[handle] = peer;
    }
    stats["peers"] = peers;

    return stats;
}

int GekkoSession::get_tick() const {
    return tick;
}

bool GekkoSession::is_resimulating() const {
    return resimulating;
}

Ref<GekkoInput> GekkoSession::get_input(int handle) const {
    PackedByteArray previous;
    if (handle >= 0 && handle < int(previous_inputs.size())) {
        previous = previous_inputs[handle];
    }

    return GekkoInput::create(input_schema, handle, input_of(handle), previous);
}

DeterministicRandom& GekkoSession::get_random() {
    return random;
}

void GekkoSession::mark_sync_nodes_changed() {
    sync_nodes_changed = true;
}

void GekkoSession::teleport(Node* node) {
    if (tick > presented_tick) {
        teleported.push_back(ObjectID(node->get_instance_id()));
    }
}

void GekkoSession::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        set_process(false);
        return;
    }

    attach_transport();

    if (OS::get_singleton()->is_debug_build() || GekkoSettings::overlay()) {
        add_child(memnew(GekkoOverlay), false, INTERNAL_MODE_FRONT);
    }

    if (autostart) {
        callable_mp(this, &GekkoSession::start).call_deferred();
    }
}

void GekkoSession::_process(double delta) {
    double time_scale = Engine::get_singleton()->get_time_scale();
    poll_if_due();

    if (network) {
        run_clock(time_scale > 0.0 ? delta / time_scale : delta);
    }
}

void GekkoSession::poll_if_due() {
    uint64_t tick_usec = 1000000 / ticks_per_second;
    uint64_t interval = std::max(tick_usec / polls_per_tick, MIN_USEC_BETWEEN_POLLS);
    uint64_t now = Time::get_singleton()->get_ticks_usec();
    if (now - last_poll_usec < interval) {
        return;
    }
    last_poll_usec = now;

    router->poll();
    handle_messages();

    if (network && (mode == MODE_ONLINE || mode == MODE_SPECTATE)) {
        poll_network();
    }
}

void GekkoSession::poll_network() {
    {
        PacketRouter::ActiveScope scope(*router);
        gekko_network_poll(network->get());
    }

    handle_session_events();
}

double GekkoSession::tick_length() const {
    return 1.0 / (ticks_per_second * (1.0 - dilation));
}

void GekkoSession::run_clock(double elapsed) {
    clock += elapsed;

    for (int ticks = 0; network && clock >= tick_length(); ticks++) {
        if (ticks == MAX_TICKS_PER_FRAME) {
            clock = std::fmod(clock, tick_length());
            break;
        }

        clock -= tick_length();
        run_tick();
    }

    if (network) {
        tick_fraction = std::clamp(clock / tick_length(), 0.0, 1.0);
        for (GekkoSmoothing* smoothing : smoothing_nodes) {
            smoothing->draw(tick_fraction);
        }
    }
}

void GekkoSession::run_tick() {
    router->poll();
    dilate_time();
    add_local_inputs();
    apply_playback_speed();
    Stopwatch update;
    handle_game_events();
    performance.record_update(update.elapsed_usec());

    if (!network) {
        return;
    }

    int shown_tick = presented_tick;
    present();
    handle_session_events();
    if (network && tick != shown_tick) {
        emit_signal("ticked", tick);
    }
}

bool GekkoSession::is_catching_up() const {
    return mode == MODE_SPECTATE && gekko_spectator_buffered_frames(network->get()) >
                                        spectator_delay + SPECTATOR_CATCH_UP_TICKS;
}

void GekkoSession::dilate_time() {
    if (mode != MODE_ONLINE) {
        dilation = 0.0;
        return;
    }

    double ahead = gekko_frames_ahead(network->get());
    if (std::abs(ahead) < FRAMES_AHEAD_DEAD_ZONE) {
        dilation = 0.0;
        return;
    }

    dilation = std::clamp(ahead * DILATION_PER_FRAME_AHEAD, -MAX_DILATION, MAX_DILATION);
}

double GekkoSession::get_tick_fraction() const {
    return tick_fraction;
}

void GekkoSession::set_ticks_per_second(int value) {
    ticks_per_second = std::max(value, 1);
}

int GekkoSession::get_ticks_per_second() const {
    return ticks_per_second;
}

void GekkoSession::_exit_tree() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    stop();
    router->detach();
}

PackedStringArray GekkoSession::_get_configuration_warnings() const {
    PackedStringArray warnings;

    if (input_schema.is_null()) {
        warnings.push_back("Assign a GekkoInputSchema so the session knows which inputs to send.");
        return warnings;
    }

    if (num_players > TESTED_PLAYERS) {
        warnings.push_back(vformat(
            "%d players is more than the %d that are tested.", num_players, TESTED_PLAYERS));
    }

    if (prediction_window > max_prediction_window) {
        warnings.push_back(vformat("prediction_window is %d but max_prediction_window is %d, so it "
                                   "starts at %d.",
                                   prediction_window,
                                   max_prediction_window,
                                   max_prediction_window));
    }

    int bytes = input_schema->get_input_size() * num_players;
    if (bytes > MAX_INPUT_BYTES_PER_PACKET) {
        warnings.push_back(vformat("Input for all players is %d bytes; GekkoNet allows at most %d.",
                                   bytes,
                                   MAX_INPUT_BYTES_PER_PACKET));
    }

    return warnings;
}

bool GekkoSession::can_start() const {
    if (Engine::get_singleton()->is_editor_hint()) {
        return false;
    }

    if (network) {
        UtilityFunctions::push_error("GekkoSession is already running. Call stop() first.");
        return false;
    }

    if (input_schema.is_null()) {
        UtilityFunctions::push_error("GekkoSession needs an input_schema before it can start.");
        return false;
    }

    if (num_players > MAX_PLAYERS || max_spectators > MAX_PLAYERS) {
        UtilityFunctions::push_error(vformat(
            "GekkoSession cannot start: GekkoNet allows at most %d players and %d spectators.",
            MAX_PLAYERS,
            MAX_PLAYERS));
        return false;
    }

    int bytes = input_schema->get_input_size() * num_players;
    if (bytes > MAX_INPUT_BYTES_PER_PACKET) {
        UtilityFunctions::push_error(vformat("GekkoSession cannot start: input for all players is "
                                             "%d bytes, at most %d fit a packet.",
                                             bytes,
                                             MAX_INPUT_BYTES_PER_PACKET));
        return false;
    }

    return true;
}

void GekkoSession::attach_transport() {
    if (transport.is_null()) {
        transport = Ref<GekkoTransport>(memnew(GekkoPeerTransport));
    }

    router->attach(transport, this);
}

void GekkoSession::begin(Mode new_mode,
                         const PackedInt32Array& players,
                         int32_t local_peer,
                         uint64_t seed) {
    stress = new_mode == MODE_LOCAL && runahead == 0 && GekkoSettings::stress_local_play();
    resimulated_ticks = 0;
    last_desync = String();
    GekkoSessionType type = stress ? GekkoStressSession : GekkoGameSession;
    network = std::make_unique<NetSession>(new_mode == MODE_SPECTATE ? GekkoSpectateSession : type);

    if (num_players > TESTED_PLAYERS) {
        UtilityFunctions::push_warning(
            vformat("GekkoSession is starting with %d players, more than the %d that are tested.",
                    num_players,
                    TESTED_PLAYERS));
    }

    GekkoConfig config{};
    config.num_players = uint8_t(num_players);
    config.max_spectators = uint8_t(max_spectators);
    config.max_input_prediction_window = uint8_t(max_prediction_window);
    config.spectator_delay = uint32_t(spectator_delay);
    config.input_size = uint32_t(input_schema->get_input_size());
    config.state_size = uint32_t(max_state_bytes);
    config.limited_saving = limited_saving;
    config.desync_detection = desync_detection;
    config.check_distance = uint32_t(GekkoSettings::stress_check_distance());

    gekko_start(network->get(), &config);

    local_players.clear();
    remote_handles.clear();
    remote_peers.clear();

    if (new_mode == MODE_LOCAL) {
        for (int i = 0; i < num_players; i++) {
            int handle = gekko_add_actor(network->get(), GekkoLocalPlayer, nullptr);
            String prefix = i < local_action_prefixes.size() ? local_action_prefixes[i] : String();
            local_players.push_back({handle, prefix});
        }
    } else {
        gekko_net_adapter_set(network->get(), router->adapter());

        for (int32_t peer : players) {
            if (peer == local_peer) {
                int handle = gekko_add_actor(network->get(), GekkoLocalPlayer, nullptr);
                int index = int(local_players.size());
                String prefix =
                    index < local_action_prefixes.size() ? local_action_prefixes[index] : String();
                local_players.push_back({handle, prefix});
                continue;
            }

            int32_t remote_peer = peer;
            GekkoNetAddress address{&remote_peer, sizeof(remote_peer)};
            int handle = gekko_add_actor(network->get(), GekkoRemotePlayer, &address);
            remote_handles.push_back(handle);
            remote_peers[handle] = remote_peer;
        }
    }

    for (const LocalPlayer& player : local_players) {
        gekko_set_local_delay(network->get(), player.handle, uint8_t(input_delay));
    }

    prediction_window = std::min(prediction_window, max_prediction_window);
    gekko_set_input_prediction_window(network->get(), uint8_t(prediction_window));
    gekko_set_runahead(network->get(), uint8_t(runahead));
    gekko_set_disconnect_timeout(network->get(), uint32_t(disconnect_timeout_ms));

    if (GekkoSettings::record_matches()) {
        start_recording();
    }

    prepare_simulation(new_mode, seed);
    open_match_log(seed, local_peer);

    if (mode == MODE_SPECTATE) {
        enable_rewind();
    }
}

void GekkoSession::prepare_simulation(Mode new_mode, uint64_t seed) {
    PackedByteArray neutral;
    neutral.resize(input_schema->get_input_size());
    neutral.fill(0);

    current_inputs.assign(num_players, neutral);
    previous_inputs.assign(num_players, neutral);
    random.seed(seed);

    mode = new_mode;
    tick = 0;
    presented_tick = -1;
    teleported.clear();
    resimulating = false;
    stalled = false;
    jumped = false;
    applied_playback_speed = 1.0;
    started = false;
    clock = 0.0;
    dilation = 0.0;
    performance.reset();
    tick_fraction = 0.0;
    sync_nodes_changed = true;
    sync_paths.clear();
    desync_reporter.reset(GekkoSettings::tick_log(), &sync_paths);

    Gekko::get_singleton()->set_running_session(this);
    emit_signal("session_starting");

    if (mode == MODE_LOCAL) {
        started = true;
        emit_signal("session_started");
    }
}

void GekkoSession::stop_with_reason(const String& reason) {
    if (!network) {
        return;
    }

    save_recording();
    match_log.record_event(tick, "stopped", reason);
    match_log.close();

    if (mode == MODE_ONLINE && !local_players.empty()) {
        PacketRouter::ActiveScope scope(*router);
        gekko_disconnect_actor(network->get(), local_players.front().handle);
    }

    network.reset();
    mode = MODE_NONE;
    local_players.clear();
    remote_handles.clear();
    remote_peers.clear();
    start_message.clear();
    sync_nodes.clear();
    sync_ids.clear();
    syncs_by_id.clear();
    state_nodes.clear();
    smoothing_nodes.clear();
    animation_players.clear();
    teleported.clear();
    started = false;
    resimulating = false;
    handled_session_events = 0;

    Gekko::get_singleton()->clear_running_session(this);
    emit_signal("session_stopped", reason);
}

void GekkoSession::start_recording() {
    recording = gekko_start_recording(network->get(), true, false);
    if (!recording) {
        return;
    }

    gekko_record_checksums(network->get(), 1);

    Dictionary header = describe_config();
    header["replay_data"] = replay_data;
    PackedByteArray config = UtilityFunctions::var_to_bytes(header);
    gekko_set_replay_user_data(network->get(), config.ptr(), uint32_t(config.size()));
}

void GekkoSession::save_recording() {
    if (!recording) {
        return;
    }

    recording = false;

    unsigned int length = 0;
    const unsigned char* replay = gekko_stop_recording(network->get(), &length);
    write_replay(replay, length);
}

String GekkoSession::write_replay(const unsigned char* replay, unsigned int length) {
    if (!replay || length == 0) {
        return String();
    }

    DirAccess::make_dir_recursive_absolute(REPLAY_DIRECTORY);

    String name = Time::get_singleton()->get_datetime_string_from_system().replace(":", "-");
    String path = vformat(
        "%s/%s_%d.gekkoreplay", REPLAY_DIRECTORY, name, OS::get_singleton()->get_process_id());

    Ref<FileAccess> file = FileAccess::open(path, FileAccess::WRITE);
    if (file.is_null()) {
        UtilityFunctions::push_error("GekkoSession could not write the replay " + path + ".");
        return String();
    }

    PackedByteArray bytes;
    bytes.resize(length);
    std::memcpy(bytes.ptrw(), replay, length);
    file->store_buffer(bytes);
    file->close();

    emit_signal("replay_saved", path);
    return path;
}

Dictionary GekkoSession::describe_config() const {
    Dictionary config;
    config["num_players"] = num_players;
    config["input_size"] = input_schema->get_input_size();
    config["prediction_window"] = prediction_window;
    config["max_prediction_window"] = max_prediction_window;
    config["max_state_bytes"] = max_state_bytes;
    config["limited_saving"] = limited_saving;
    config["desync_detection"] = desync_detection;
    config["ticks_per_second"] = ticks_per_second;
    config["state_format"] = StateCodec::VERSION;
    return config;
}

String GekkoSession::find_config_mismatch(const Dictionary& host_config) const {
    static const char* SHARED_SETTINGS[] = {
        "num_players", "input_size", "ticks_per_second", "state_format"};

    Dictionary local_config = describe_config();
    for (const char* key : SHARED_SETTINGS) {
        if (local_config.get(key, Variant()) != host_config.get(key, Variant())) {
            return vformat("%s is %s here but %s on the host",
                           key,
                           local_config.get(key, Variant()),
                           host_config.get(key, Variant()));
        }
    }

    return String();
}

void GekkoSession::handle_messages() {
    for (const GekkoMessage& message : router->take_messages()) {
        String type = message.body.get("type", "");
        if (type == "start") {
            handle_start_message(message.body);
        } else if (type == "spectate") {
            handle_spectate_request(message.peer);
        } else if (type == "desync_hashes") {
            desync_reporter.receive_remote(message.body);
        }
    }

    for (const Dictionary& report : desync_reporter.take_finished(sync_root())) {
        emit_desync_report(report);
    }
}

void GekkoSession::handle_start_message(const Dictionary& message) {
    if (network) {
        return;
    }

    if (input_schema.is_null()) {
        UtilityFunctions::push_error(
            "GekkoSession received a start message but has no input_schema.");
        return;
    }

    PackedInt32Array players = message.get("players", PackedInt32Array());
    int32_t local_peer = router->local_peer();
    bool spectating = message.get("spectator", false);

    if (!spectating && !players.has(local_peer)) {
        return;
    }

    set_num_players(players.size());

    Dictionary host_config = message.get("config", Dictionary());
    String mismatch = find_config_mismatch(host_config);
    if (!mismatch.is_empty()) {
        UtilityFunctions::push_error("GekkoSession cannot join: " + mismatch + ".");
        emit_signal("session_stopped", mismatch);
        return;
    }

    max_state_bytes = std::max(max_state_bytes, int(host_config.get("max_state_bytes", 0)));
    uint64_t seed = uint64_t(int64_t(message.get("seed", 0)));

    if (spectating) {
        PackedInt32Array host;
        host.push_back(message.get("host", 0));
        begin(MODE_SPECTATE, host, local_peer, seed);
        return;
    }

    begin(MODE_ONLINE, players, local_peer, seed);
}

void GekkoSession::handle_spectate_request(int32_t peer) {
    if (!network || start_message.is_empty()) {
        return;
    }

    int32_t spectator_peer = peer;
    GekkoNetAddress address{&spectator_peer, sizeof(spectator_peer)};
    if (gekko_add_actor(network->get(), GekkoSpectator, &address) < 0) {
        UtilityFunctions::push_warning(
            vformat("GekkoSession has no free spectator slot for peer %d.", peer));
        return;
    }

    Dictionary message = start_message.duplicate();
    message["spectator"] = true;
    router->send_message(peer, message);
}

void GekkoSession::add_local_inputs() {
    for (int i = 0; i < int(local_players.size()); i++) {
        PackedByteArray input = input_schema->sample(i, local_players[i].prefix);
        gekko_add_local_input(network->get(), local_players[i].handle, input.ptrw());
    }
}

void GekkoSession::handle_game_events() {
    PacketRouter::ActiveScope scope(*router);

    int count = 0;
    GekkoGameEvent** events = gekko_update_session(network->get(), &count);
    handled_session_events = 0;
    bool advanced = false;
    bool loaded_last = false;
    int loaded_frame = tick;

    for (int i = 0; i < count; i++) {
        GekkoGameEvent* event = events[i];

        switch (event->type) {
        case GekkoAdvanceEvent: {
            Stopwatch stopwatch;
            advance(event->data.adv.frame,
                    event->data.adv.inputs,
                    event->data.adv.rolling_back,
                    event->data.adv.running_ahead);
            performance.record_tick(stopwatch.elapsed_usec());
            advanced = true;
            loaded_last = false;
            jumped = jumped || (is_playback() && event->data.adv.rolling_back);
            break;
        }
        case GekkoSaveEvent: {
            Stopwatch stopwatch;
            if (!save(event->data.save.frame,
                      event->data.save.state,
                      event->data.save.state_len,
                      event->data.save.checksum)) {
                return;
            }
            performance.record_save(stopwatch.elapsed_usec());
            break;
        }
        case GekkoLoadEvent: {
            Stopwatch stopwatch;
            load(event->data.load.state, event->data.load.state_len);
            performance.record_load(stopwatch.elapsed_usec());
            loaded_frame = event->data.load.frame;
            loaded_last = true;
            jumped = jumped || is_playback();
            break;
        }
        default:
            break;
        }
    }

    resimulating = false;

    if (loaded_last) {
        tick = loaded_frame;
    }

    if (!started) {
        return;
    }

    bool moved = advanced || jumped;
    bool expects_progress = !is_playback() || applied_playback_speed >= 1.0;
    if (!moved && expects_progress && !stalled) {
        stalled = true;
        emit_signal("stalled");
    } else if (moved && stalled) {
        stalled = false;
        emit_signal("resumed");
    }
}

void GekkoSession::handle_session_events() {
    int count = 0;
    GekkoSessionEvent** events = gekko_session_events(network->get(), &count);
    int first = handled_session_events;
    handled_session_events = count;

    for (int i = first; i < count; i++) {
        GekkoSessionEvent* event = events[i];

        switch (event->type) {
        case GekkoPlayerSyncing:
            emit_signal("player_syncing",
                        event->data.syncing.handle,
                        event->data.syncing.current,
                        event->data.syncing.max);
            break;
        case GekkoPlayerConnected:
            emit_signal("player_connected", event->data.connected.handle);
            break;
        case GekkoPlayerDisconnected:
            emit_signal("player_disconnected", event->data.disconnected.handle);
            break;
        case GekkoSessionStarted:
            started = true;
            emit_signal("session_started");
            break;
        case GekkoSpectatorPaused:
            emit_signal("spectator_paused");
            break;
        case GekkoSpectatorUnpaused:
            emit_signal("spectator_resumed");
            break;
        case GekkoDesyncDetected: {
            Dictionary report;
            report["tick"] = event->data.desynced.frame;
            report["handle"] = event->data.desynced.remote_handle;
            report["local_checksum"] = event->data.desynced.local_checksum;
            report["remote_checksum"] = event->data.desynced.remote_checksum;
            report_desync(report);
            break;
        }
        case GekkoReplayDesync: {
            Dictionary report;
            report["tick"] = event->data.replay_desynced.frame;
            report["local_checksum"] = event->data.replay_desynced.checksum;
            report["recorded_checksum"] = event->data.replay_desynced.recorded_checksum;

            UtilityFunctions::push_error(vformat("Replay desync at tick %d.", report["tick"]));
            match_log.record_event(report["tick"], "desync", "Replay desync");
            emit_signal("desync_detected", report);
            break;
        }
        case GekkoReplayFinished:
            if (rewind_limit > 0) {
                emit_signal("replay_finished");
                break;
            }
            stop_with_reason("replay finished");
            return;
        default:
            break;
        }
    }
}

void GekkoSession::report_desync(const Dictionary& report) {
    if (desync_reporter.has_reported()) {
        return;
    }

    UtilityFunctions::push_error(
        vformat("Desync at tick %d with player %d: checksum %x here, %x there.",
                report["tick"],
                report["handle"],
                report["local_checksum"],
                report["remote_checksum"]));

    if (mode == MODE_LOCAL) {
        emit_desync_report(desync_reporter.compare_resimulation(report, sync_root()));
        return;
    }

    auto peer = remote_peers.find(int(report["handle"]));
    if (peer != remote_peers.end()) {
        router->send_message(peer->second,
                             desync_reporter.describe_hashes(
                                 report["tick"], uint32_t(int64_t(report["local_checksum"]))));
    }

    desync_reporter.await_remote(report);
}

void GekkoSession::emit_desync_report(const Dictionary& report) {
    PackedStringArray paths;
    Array nodes = report["nodes"];
    for (int i = 0; i < nodes.size(); i++) {
        paths.push_back(Dictionary(nodes[i])["path"]);
    }

    last_desync = vformat("Desync at tick %d differs in %s. Report: %s",
                          report["tick"],
                          paths.is_empty() ? String("no synced node") : String(", ").join(paths),
                          report["file"]);
    UtilityFunctions::push_error(last_desync);
    match_log.record_event(report["tick"], "desync", last_desync);
    emit_signal("desync_detected", report);
}

void GekkoSession::advance(int frame,
                           const uint8_t* inputs,
                           bool rolling_back,
                           bool running_ahead) {
    tick = frame;
    resimulating = rolling_back || running_ahead;
    if (rolling_back) {
        resimulated_ticks++;
    }

    int input_size = input_schema->get_input_size();
    for (int handle = 0; handle < num_players; handle++) {
        previous_inputs[handle] = current_inputs[handle];
        std::memcpy(current_inputs[handle].ptrw(), inputs + handle * input_size, input_size);
    }

    refresh_sync_nodes();
    Gekko::get_singleton()->begin_tick(tick);

    for (GekkoStateNode* node : state_nodes) {
        if (node->is_inside_tree()) {
            node->advance();
        }
    }

    for (GekkoSync* sync : sync_nodes) {
        if (sync->is_inside_tree() && sync->is_active()) {
            sync->tick(get_input(sync->get_player()));
        }
    }

    for (GekkoAnimationPlayer* player : animation_players) {
        if (player->is_inside_tree()) {
            player->tick(resimulating, 1.0 / ticks_per_second);
        }
    }

    for (GekkoSmoothing* smoothing : smoothing_nodes) {
        smoothing->record(frame);
    }
}

void GekkoSession::present() {
    refresh_sync_nodes();

    for (GekkoSmoothing* smoothing : smoothing_nodes) {
        smoothing->present(tick);
    }

    for (ObjectID id : teleported) {
        Node* node = Object::cast_to<Node>(ObjectDB::get_instance(id));
        if (!node) {
            continue;
        }

        for (int i = 0; i < node->get_child_count(); i++) {
            if (GekkoSmoothing* smoothing = Object::cast_to<GekkoSmoothing>(node->get_child(i))) {
                smoothing->reset();
            }
        }
    }

    teleported.clear();
    presented_tick = tick;

    if (jumped) {
        for (GekkoSmoothing* smoothing : smoothing_nodes) {
            smoothing->reset();
        }
        jumped = false;
    }
}

bool GekkoSession::save(int frame, uint8_t* state, uint32_t* state_length, uint32_t* checksum) {
    write_state(frame);

    state_bytes = int(state_writer.size());
    state_bytes_peak = std::max(state_bytes_peak, state_bytes);

    if (state_bytes > max_state_bytes) {
        String reason = vformat("State is %d bytes but max_state_bytes is %d. Raise "
                                "GekkoSession.max_state_bytes to at least %d.",
                                state_bytes,
                                max_state_bytes,
                                state_bytes);
        UtilityFunctions::push_error(reason);
        stop_with_reason(reason);
        return false;
    }

    std::memcpy(state, state_writer.data(), state_writer.size());
    *state_length = uint32_t(state_writer.size());
    *checksum = StateCodec::checksum(state_writer.data() + StateCodec::HEADER_SIZE,
                                     state_writer.size() - StateCodec::HEADER_SIZE);

    PackedByteArray saved;
    saved.resize(int64_t(state_writer.size()));
    std::memcpy(saved.ptrw(), state_writer.data(), state_writer.size());
    desync_reporter.record_save(frame, *checksum, saved);

    if (match_log.is_open()) {
        Array body;
        StateCodec::decode(saved.ptr(), uint32_t(saved.size()), sync_paths, body);
        int confirm_distance =
            std::max(max_prediction_window, GekkoSettings::stress_check_distance()) + 1;
        match_log.record_tick(frame, describe_tick_for_log(*checksum, body));
        match_log.confirm_through(frame - confirm_distance);
    }

    return true;
}

void GekkoSession::open_match_log(uint64_t seed, int32_t local_peer) {
    if (!GekkoSettings::match_log()) {
        return;
    }

    String peer_label;
    switch (mode) {
    case MODE_ONLINE: {
        PackedStringArray players;
        for (const LocalPlayer& player : local_players) {
            players.push_back(vformat("P%d", player.handle + 1));
        }
        peer_label = String("_").join(players);
        break;
    }
    case MODE_SPECTATE:
        peer_label = vformat("spectator_%d", local_peer);
        break;
    case MODE_REPLAY:
        peer_label = "replay";
        break;
    default:
        peer_label = "local";
        break;
    }

    Dictionary header;
    header["mode"] = int(mode);
    header["num_players"] = num_players;
    header["seed"] = int64_t(seed);
    header["prediction_window"] = max_prediction_window;
    header["started"] = Time::get_singleton()->get_datetime_string_from_system();
    if (is_inside_tree() && get_tree()->get_current_scene()) {
        header["scene"] = get_tree()->get_current_scene()->get_scene_file_path();
    }

    match_log.open(String::num_uint64(seed, 16), peer_label, header);
}

static Dictionary by_path(const Array& entries) {
    Dictionary named;
    for (int i = 0; i < entries.size(); i++) {
        Array entry = entries[i];
        named[entry[0]] = entry[1];
    }
    return named;
}

Dictionary GekkoSession::describe_tick_for_log(uint32_t checksum, const Array& body) const {
    Dictionary entry;
    entry["checksum"] = int64_t(checksum);
    entry["random"] = body[0];

    Array inputs = body[1];
    Array players;
    for (int handle = 0; handle < inputs.size(); handle++) {
        players.push_back(describe_input_for_log(inputs[handle]));
    }
    entry["inputs"] = players;

    Dictionary nodes;
    Array node_states = body[2];
    for (int i = 0; i < node_states.size() && i < int(sync_nodes.size()); i++) {
        Array node = node_states[i];
        Array state = node[1];
        Array values = state[1];
        PackedStringArray names = sync_nodes[i]->get_properties();

        Dictionary properties;
        properties["active"] = state[0];
        for (int property = 0; property < values.size() && property < names.size(); property++) {
            properties[names[property]] = values[property];
        }
        properties.merge(Dictionary(state[2]));
        nodes[String(sync_root()->get_path_to(sync_nodes[i]->get_parent()))] = properties;
    }
    entry["nodes"] = nodes;

    entry["states"] = by_path(body[3]);
    entry["animations"] = by_path(body[4]);
    return entry;
}

Dictionary GekkoSession::describe_input_for_log(const PackedByteArray& input) const {
    Dictionary values;
    TypedArray<StringName> buttons = input_schema->get_buttons();
    for (int i = 0; i < buttons.size(); i++) {
        values[buttons[i]] = input_schema->read_button(input, buttons[i]);
    }

    TypedArray<Dictionary> axes = input_schema->get_axes();
    for (int i = 0; i < axes.size(); i++) {
        StringName name = Dictionary(axes[i])["name"];
        values[name] = input_schema->read_axis(input, name);
    }
    return values;
}

void GekkoSession::load(const uint8_t* state, uint32_t state_length) {
    const uint8_t* body = nullptr;
    uint32_t body_length = 0;
    if (!StateCodec::body_of(state, state_length, body, body_length)) {
        UtilityFunctions::push_error("GekkoSession could not read a saved state.");
        return;
    }

    read_state(body, body_length);
}

void GekkoSession::refresh_sync_nodes() {
    if (!sync_nodes_changed) {
        return;
    }

    sync_nodes.clear();
    sync_ids.clear();
    syncs_by_id.clear();
    state_nodes.clear();
    smoothing_nodes.clear();
    animation_players.clear();

    std::function<void(Node*)> collect = [&](Node* node) {
        if (GekkoSync* sync = Object::cast_to<GekkoSync>(node)) {
            sync_nodes.push_back(sync);
        } else if (GekkoStateNode* state_node = Object::cast_to<GekkoStateNode>(node)) {
            state_nodes.push_back(state_node);
        } else if (GekkoSmoothing* smoothing = Object::cast_to<GekkoSmoothing>(node)) {
            smoothing_nodes.push_back(smoothing);
        } else if (GekkoAnimationPlayer* player = Object::cast_to<GekkoAnimationPlayer>(node)) {
            animation_players.push_back(player);
        }

        for (int i = 0; i < node->get_child_count(); i++) {
            collect(node->get_child(i));
        }
    };

    Node* root = sync_root();
    collect(root);

    for (GekkoSync* sync : sync_nodes) {
        String path = root->get_path_to(sync);
        uint64_t id = StateCodec::node_id(path);
        if (syncs_by_id.has(id)) {
            UtilityFunctions::push_error(vformat(
                "GekkoSync %s has the same id as another synced node. Rename one of them.", path));
        }
        sync_ids.push_back(id);
        syncs_by_id[id] = sync;
        sync_paths[id] = path;
    }

    sync_nodes_changed = false;
}

Node* GekkoSession::sync_root() const {
    Node* parent = get_parent();
    return parent ? parent : const_cast<GekkoSession*>(this);
}

static Array
paired_states(Node* root, const std::vector<Node*>& nodes, const std::vector<Array>& states) {
    Array entries;
    for (size_t i = 0; i < nodes.size(); i++) {
        Array entry;
        entry.push_back(String(root->get_path_to(nodes[i])));
        entry.push_back(states[i]);
        entries.push_back(entry);
    }
    return entries;
}

void GekkoSession::write_state(int frame) {
    refresh_sync_nodes();
    Node* root = sync_root();

    StateCodec::begin(state_writer, frame);
    state_writer.write_u64(random.get_state());

    state_writer.write_u8(uint8_t(current_inputs.size()));
    for (const PackedByteArray& input : current_inputs) {
        state_writer.write_blob(input);
    }

    std::vector<Node*> nodes;
    std::vector<Array> states;
    for (GekkoStateNode* node : state_nodes) {
        nodes.push_back(node);
        states.push_back(node->save_state());
    }
    state_writer.write_blob(UtilityFunctions::var_to_bytes(paired_states(root, nodes, states)));

    nodes.clear();
    states.clear();
    for (GekkoAnimationPlayer* player : animation_players) {
        nodes.push_back(player);
        states.push_back(player->save_state());
    }
    state_writer.write_blob(UtilityFunctions::var_to_bytes(paired_states(root, nodes, states)));

    bool check_idle = GekkoSettings::unsynced_detector();
    state_writer.write_u32(uint32_t(sync_nodes.size()));
    for (size_t i = 0; i < sync_nodes.size(); i++) {
        state_writer.write_u64(sync_ids[i]);
        size_t length_offset = state_writer.reserve_u32();
        size_t start = state_writer.size();
        sync_nodes[i]->write_state(state_writer,
                                   check_idle && (frame + int(i)) % IDLE_CHECK_SPREAD == 0);
        state_writer.patch_u32(length_offset, uint32_t(state_writer.size() - start));
    }

    StateCodec::finish(state_writer);
}

void GekkoSession::read_state(const uint8_t* body, uint32_t length) {
    StateReader reader(body, length);
    random.set_state(reader.read_u64());

    uint8_t input_count = reader.read_u8();
    for (int handle = 0; handle < input_count; handle++) {
        PackedByteArray input = reader.read_blob();
        if (handle < num_players && handle < int(current_inputs.size())) {
            current_inputs[handle] = input;
        }
    }

    Node* root = sync_root();
    Array states = UtilityFunctions::bytes_to_var(reader.read_blob());
    for (int i = 0; i < states.size(); i++) {
        Array entry = states[i];
        GekkoStateNode* node =
            Object::cast_to<GekkoStateNode>(root->get_node_or_null(NodePath(String(entry[0]))));
        if (node) {
            node->load_state(entry[1]);
        }
    }

    Array animations = UtilityFunctions::bytes_to_var(reader.read_blob());
    for (int i = 0; i < animations.size(); i++) {
        Array entry = animations[i];
        GekkoAnimationPlayer* player = Object::cast_to<GekkoAnimationPlayer>(
            root->get_node_or_null(NodePath(String(entry[0]))));
        if (player) {
            player->load_state(entry[1]);
        }
    }

    refresh_sync_nodes();
    uint32_t node_count = reader.read_u32();
    for (uint32_t i = 0; i < node_count && reader.ok(); i++) {
        uint64_t id = reader.read_u64();
        uint32_t node_length = reader.read_u32();
        const uint8_t* node_bytes = reader.read_bytes(node_length);
        GekkoSync** sync = syncs_by_id.getptr(id);
        if (node_bytes && sync) {
            (*sync)->read_state(node_bytes, node_length);
        }
    }

    if (!reader.ok()) {
        UtilityFunctions::push_error("GekkoSession could not read a saved state.");
    }
}

PackedByteArray GekkoSession::input_of(int handle) const {
    if (handle < 0 || handle >= int(current_inputs.size())) {
        return PackedByteArray();
    }

    return current_inputs[handle];
}

void GekkoSession::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_input_schema", "schema"), &GekkoSession::set_input_schema);
    ClassDB::bind_method(D_METHOD("get_input_schema"), &GekkoSession::get_input_schema);
    ClassDB::bind_method(D_METHOD("set_num_players", "count"), &GekkoSession::set_num_players);
    ClassDB::bind_method(D_METHOD("get_num_players"), &GekkoSession::get_num_players);
    ClassDB::bind_method(D_METHOD("set_max_spectators", "count"),
                         &GekkoSession::set_max_spectators);
    ClassDB::bind_method(D_METHOD("get_max_spectators"), &GekkoSession::get_max_spectators);
    ClassDB::bind_method(D_METHOD("set_input_delay", "ticks"), &GekkoSession::set_input_delay);
    ClassDB::bind_method(D_METHOD("get_input_delay"), &GekkoSession::get_input_delay);
    ClassDB::bind_method(D_METHOD("set_runahead", "ticks"), &GekkoSession::set_runahead);
    ClassDB::bind_method(D_METHOD("get_runahead"), &GekkoSession::get_runahead);
    ClassDB::bind_method(D_METHOD("set_ticks_per_second", "ticks"),
                         &GekkoSession::set_ticks_per_second);
    ClassDB::bind_method(D_METHOD("get_ticks_per_second"), &GekkoSession::get_ticks_per_second);
    ClassDB::bind_method(D_METHOD("get_tick_fraction"), &GekkoSession::get_tick_fraction);
    ClassDB::bind_method(D_METHOD("set_polls_per_tick", "polls"),
                         &GekkoSession::set_polls_per_tick);
    ClassDB::bind_method(D_METHOD("get_polls_per_tick"), &GekkoSession::get_polls_per_tick);
    ClassDB::bind_method(D_METHOD("set_prediction_window", "ticks"),
                         &GekkoSession::set_prediction_window);
    ClassDB::bind_method(D_METHOD("get_prediction_window"), &GekkoSession::get_prediction_window);
    ClassDB::bind_method(D_METHOD("set_max_prediction_window", "ticks"),
                         &GekkoSession::set_max_prediction_window);
    ClassDB::bind_method(D_METHOD("get_max_prediction_window"),
                         &GekkoSession::get_max_prediction_window);
    ClassDB::bind_method(D_METHOD("set_spectator_delay", "ticks"),
                         &GekkoSession::set_spectator_delay);
    ClassDB::bind_method(D_METHOD("get_spectator_delay"), &GekkoSession::get_spectator_delay);
    ClassDB::bind_method(D_METHOD("set_rewind_limit", "ticks"), &GekkoSession::set_rewind_limit);
    ClassDB::bind_method(D_METHOD("get_rewind_limit"), &GekkoSession::get_rewind_limit);
    ClassDB::bind_method(D_METHOD("set_rewind_interval", "ticks"),
                         &GekkoSession::set_rewind_interval);
    ClassDB::bind_method(D_METHOD("get_rewind_interval"), &GekkoSession::get_rewind_interval);
    ClassDB::bind_method(D_METHOD("set_playback_speed", "speed"),
                         &GekkoSession::set_playback_speed);
    ClassDB::bind_method(D_METHOD("get_playback_speed"), &GekkoSession::get_playback_speed);
    ClassDB::bind_method(D_METHOD("set_limited_saving", "enabled"),
                         &GekkoSession::set_limited_saving);
    ClassDB::bind_method(D_METHOD("is_limited_saving"), &GekkoSession::is_limited_saving);
    ClassDB::bind_method(D_METHOD("set_desync_detection", "enabled"),
                         &GekkoSession::set_desync_detection);
    ClassDB::bind_method(D_METHOD("is_desync_detection"), &GekkoSession::is_desync_detection);
    ClassDB::bind_method(D_METHOD("set_max_state_bytes", "bytes"),
                         &GekkoSession::set_max_state_bytes);
    ClassDB::bind_method(D_METHOD("get_max_state_bytes"), &GekkoSession::get_max_state_bytes);
    ClassDB::bind_method(D_METHOD("set_disconnect_timeout_ms", "milliseconds"),
                         &GekkoSession::set_disconnect_timeout_ms);
    ClassDB::bind_method(D_METHOD("get_disconnect_timeout_ms"),
                         &GekkoSession::get_disconnect_timeout_ms);
    ClassDB::bind_method(D_METHOD("set_local_action_prefixes", "prefixes"),
                         &GekkoSession::set_local_action_prefixes);
    ClassDB::bind_method(D_METHOD("get_local_action_prefixes"),
                         &GekkoSession::get_local_action_prefixes);
    ClassDB::bind_method(D_METHOD("set_autostart", "enabled"), &GekkoSession::set_autostart);
    ClassDB::bind_method(D_METHOD("is_autostart"), &GekkoSession::is_autostart);
    ClassDB::bind_method(D_METHOD("set_transport", "transport"), &GekkoSession::set_transport);
    ClassDB::bind_method(D_METHOD("get_transport"), &GekkoSession::get_transport);

    ClassDB::bind_method(D_METHOD("start"), &GekkoSession::start);
    ClassDB::bind_method(D_METHOD("start_online", "player_peer_ids"),
                         &GekkoSession::start_online,
                         DEFVAL(PackedInt32Array()));
    ClassDB::bind_method(D_METHOD("start_replay", "path"), &GekkoSession::start_replay);
    ClassDB::bind_method(D_METHOD("spectate", "host_peer"), &GekkoSession::spectate, DEFVAL(1));
    ClassDB::bind_method(D_METHOD("stop"), &GekkoSession::stop);
    ClassDB::bind_method(D_METHOD("disconnect_player", "handle"), &GekkoSession::disconnect_player);
    ClassDB::bind_method(D_METHOD("save_replay"), &GekkoSession::save_replay);
    ClassDB::bind_method(D_METHOD("seek", "tick"), &GekkoSession::seek);
    ClassDB::bind_method(D_METHOD("get_playback_range"), &GekkoSession::get_playback_range);
    ClassDB::bind_method(D_METHOD("set_replay_data", "data"), &GekkoSession::set_replay_data);
    ClassDB::bind_method(D_METHOD("get_replay_data"), &GekkoSession::get_replay_data);
    ClassDB::bind_method(D_METHOD("is_running"), &GekkoSession::is_running);
    ClassDB::bind_method(D_METHOD("get_mode"), &GekkoSession::get_mode);
    ClassDB::bind_method(D_METHOD("get_local_handles"), &GekkoSession::get_local_handles);
    ClassDB::bind_method(D_METHOD("get_stats"), &GekkoSession::get_stats);
    ClassDB::bind_method(D_METHOD("get_tick"), &GekkoSession::get_tick);
    ClassDB::bind_method(D_METHOD("is_resimulating"), &GekkoSession::is_resimulating);
    ClassDB::bind_method(D_METHOD("get_input", "handle"), &GekkoSession::get_input);

    ADD_PROPERTY(
        PropertyInfo(
            Variant::OBJECT, "input_schema", PROPERTY_HINT_RESOURCE_TYPE, "GekkoInputSchema"),
        "set_input_schema",
        "get_input_schema");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "num_players", PROPERTY_HINT_RANGE, "1,8,1,or_greater"),
                 "set_num_players",
                 "get_num_players");
    ADD_PROPERTY(
        PropertyInfo(Variant::INT, "max_spectators", PROPERTY_HINT_RANGE, "0,8,1,or_greater"),
        "set_max_spectators",
        "get_max_spectators");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "input_delay", PROPERTY_HINT_RANGE, "0,15"),
                 "set_input_delay",
                 "get_input_delay");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "runahead", PROPERTY_HINT_RANGE, "0,15"),
                 "set_runahead",
                 "get_runahead");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "ticks_per_second", PROPERTY_HINT_RANGE, "1,240"),
                 "set_ticks_per_second",
                 "get_ticks_per_second");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "polls_per_tick", PROPERTY_HINT_RANGE, "1,8"),
                 "set_polls_per_tick",
                 "get_polls_per_tick");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "prediction_window", PROPERTY_HINT_RANGE, "0,64"),
                 "set_prediction_window",
                 "get_prediction_window");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "max_prediction_window", PROPERTY_HINT_RANGE, "0,64"),
                 "set_max_prediction_window",
                 "get_max_prediction_window");
    ADD_PROPERTY(
        PropertyInfo(Variant::INT, "spectator_delay", PROPERTY_HINT_RANGE, "0,600,1,suffix:ticks"),
        "set_spectator_delay",
        "get_spectator_delay");
    ADD_PROPERTY(
        PropertyInfo(
            Variant::INT, "rewind_limit", PROPERTY_HINT_RANGE, "0,36000,1,or_greater,suffix:ticks"),
        "set_rewind_limit",
        "get_rewind_limit");
    ADD_PROPERTY(PropertyInfo(Variant::INT,
                              "rewind_interval",
                              PROPERTY_HINT_RANGE,
                              "1,600,1,or_greater,suffix:ticks"),
                 "set_rewind_interval",
                 "get_rewind_interval");
    ADD_PROPERTY(
        PropertyInfo(
            Variant::FLOAT, "playback_speed", PROPERTY_HINT_RANGE, "-4,4,0.05,or_greater,or_less"),
        "set_playback_speed",
        "get_playback_speed");
    ADD_PROPERTY(
        PropertyInfo(Variant::BOOL, "limited_saving"), "set_limited_saving", "is_limited_saving");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "desync_detection"),
                 "set_desync_detection",
                 "is_desync_detection");
    ADD_PROPERTY(
        PropertyInfo(
            Variant::INT, "max_state_bytes", PROPERTY_HINT_RANGE, "1024,16777216,1,suffix:B"),
        "set_max_state_bytes",
        "get_max_state_bytes");
    ADD_PROPERTY(
        PropertyInfo(
            Variant::INT, "disconnect_timeout_ms", PROPERTY_HINT_RANGE, "0,60000,1,suffix:ms"),
        "set_disconnect_timeout_ms",
        "get_disconnect_timeout_ms");
    ADD_PROPERTY(PropertyInfo(Variant::PACKED_STRING_ARRAY, "local_action_prefixes"),
                 "set_local_action_prefixes",
                 "get_local_action_prefixes");
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "autostart"), "set_autostart", "is_autostart");
    ADD_PROPERTY(
        PropertyInfo(Variant::OBJECT, "transport", PROPERTY_HINT_RESOURCE_TYPE, "GekkoTransport"),
        "set_transport",
        "get_transport");
    ADD_PROPERTY(PropertyInfo(Variant::NIL,
                              "replay_data",
                              PROPERTY_HINT_NONE,
                              "",
                              PROPERTY_USAGE_NONE | PROPERTY_USAGE_NIL_IS_VARIANT),
                 "set_replay_data",
                 "get_replay_data");

    BIND_ENUM_CONSTANT(MODE_NONE);
    BIND_ENUM_CONSTANT(MODE_LOCAL);
    BIND_ENUM_CONSTANT(MODE_ONLINE);
    BIND_ENUM_CONSTANT(MODE_REPLAY);
    BIND_ENUM_CONSTANT(MODE_SPECTATE);

    ADD_SIGNAL(MethodInfo("session_starting"));
    ADD_SIGNAL(MethodInfo("session_started"));
    ADD_SIGNAL(MethodInfo("session_stopped", PropertyInfo(Variant::STRING, "reason")));
    ADD_SIGNAL(MethodInfo("player_syncing",
                          PropertyInfo(Variant::INT, "handle"),
                          PropertyInfo(Variant::INT, "current"),
                          PropertyInfo(Variant::INT, "total")));
    ADD_SIGNAL(MethodInfo("player_connected", PropertyInfo(Variant::INT, "handle")));
    ADD_SIGNAL(MethodInfo("player_disconnected", PropertyInfo(Variant::INT, "handle")));
    ADD_SIGNAL(MethodInfo("ticked", PropertyInfo(Variant::INT, "tick")));
    ADD_SIGNAL(MethodInfo("stalled"));
    ADD_SIGNAL(MethodInfo("resumed"));
    ADD_SIGNAL(MethodInfo("spectator_paused"));
    ADD_SIGNAL(MethodInfo("spectator_resumed"));
    ADD_SIGNAL(MethodInfo("desync_detected", PropertyInfo(Variant::DICTIONARY, "report")));
    ADD_SIGNAL(MethodInfo("replay_saved", PropertyInfo(Variant::STRING, "path")));
    ADD_SIGNAL(MethodInfo("replay_finished"));
}

} // namespace godot
