#pragma once

#include "desync_reporter.h"
#include "deterministic_random.h"
#include "gekko_input.h"
#include "gekko_input_schema.h"
#include "gekko_transport.h"
#include "match_log.h"
#include "performance_meter.h"
#include "state_codec.h"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <memory>
#include <unordered_map>
#include <vector>

namespace godot {

class GekkoAnimationPlayer;
class GekkoStateNode;
class GekkoSmoothing;
class GekkoSync;
class NetSession;
class PacketRouter;

class GekkoSession : public Node {
    GDCLASS(GekkoSession, Node)

  public:
    enum Mode {
        MODE_NONE,
        MODE_LOCAL,
        MODE_ONLINE,
        MODE_REPLAY,
        MODE_SPECTATE,
    };

    GekkoSession();
    ~GekkoSession() override;

    void set_input_schema(const Ref<GekkoInputSchema>& value);
    Ref<GekkoInputSchema> get_input_schema() const;
    void set_num_players(int value);
    int get_num_players() const;
    void set_max_spectators(int value);
    int get_max_spectators() const;
    void set_input_delay(int value);
    int get_input_delay() const;
    void set_runahead(int value);
    int get_runahead() const;
    void set_ticks_per_second(int value);
    int get_ticks_per_second() const;
    double get_tick_fraction() const;
    void set_polls_per_tick(int value);
    int get_polls_per_tick() const;
    void set_prediction_window(int value);
    int get_prediction_window() const;
    void set_max_prediction_window(int value);
    int get_max_prediction_window() const;
    void set_spectator_delay(int value);
    int get_spectator_delay() const;
    void set_limited_saving(bool value);
    bool is_limited_saving() const;
    void set_desync_detection(bool value);
    bool is_desync_detection() const;
    void set_max_state_bytes(int value);
    int get_max_state_bytes() const;
    void set_disconnect_timeout_ms(int value);
    int get_disconnect_timeout_ms() const;
    void set_local_action_prefixes(const PackedStringArray& value);
    PackedStringArray get_local_action_prefixes() const;
    void set_autostart(bool value);
    bool is_autostart() const;
    void set_transport(const Ref<GekkoTransport>& value);
    Ref<GekkoTransport> get_transport() const;
    void set_replay_data(const Variant& value);
    Variant get_replay_data() const;
    void set_rewind_limit(int value);
    int get_rewind_limit() const;
    void set_rewind_interval(int value);
    int get_rewind_interval() const;
    void set_playback_speed(double value);
    double get_playback_speed() const;

    void start();
    void start_online(const PackedInt32Array& player_peer_ids = PackedInt32Array());
    void start_replay(const String& path);
    void spectate(int host_peer = 1);
    void stop();
    bool disconnect_player(int handle);
    String save_replay();
    bool seek(int to_tick);
    Vector2i get_playback_range() const;

    bool is_running() const;
    Mode get_mode() const;
    PackedInt32Array get_local_handles() const;
    Dictionary get_stats() const;

    int get_tick() const;
    bool is_resimulating() const;
    Ref<GekkoInput> get_input(int handle) const;
    DeterministicRandom& get_random();
    void mark_sync_nodes_changed();
    void teleport(Node* node);

    void _ready() override;
    void _process(double delta) override;
    void _exit_tree() override;
    PackedStringArray _get_configuration_warnings() const override;

  protected:
    static void _bind_methods();

  private:
    struct LocalPlayer {
        int handle;
        String prefix;
    };

    bool can_start() const;
    void attach_transport();
    void begin(Mode new_mode, const PackedInt32Array& players, int32_t local_peer, uint64_t seed);
    void prepare_simulation(Mode new_mode, uint64_t seed);
    void open_match_log(uint64_t seed, int32_t local_peer);
    Dictionary describe_tick_for_log(uint32_t checksum, const Array& body) const;
    Dictionary describe_input_for_log(const PackedByteArray& input) const;
    void start_recording();
    void save_recording();
    String write_replay(const unsigned char* replay, unsigned int length);
    void stop_with_reason(const String& reason);

    Dictionary describe_config() const;
    String find_config_mismatch(const Dictionary& host_config) const;

    void handle_messages();
    void poll_network();
    void handle_start_message(const Dictionary& message);
    void handle_spectate_request(int32_t peer);

    void poll_if_due();
    double tick_length() const;
    void run_clock(double elapsed);
    void run_tick();
    bool is_catching_up() const;
    bool is_playback() const;
    void enable_rewind();
    void apply_playback_speed();
    void dilate_time();
    void add_local_inputs();
    void handle_game_events();
    void handle_session_events();
    void report_desync(const Dictionary& report);
    void emit_desync_report(const Dictionary& report);

    void present();
    void advance(int frame, const uint8_t* inputs, bool rolling_back, bool running_ahead);
    bool save(int frame, uint8_t* state, uint32_t* state_length, uint32_t* checksum);
    void load(const uint8_t* state, uint32_t state_length);

    void refresh_sync_nodes();
    Node* sync_root() const;
    void write_state(int frame);
    void read_state(const uint8_t* body, uint32_t length);
    PackedByteArray input_of(int handle) const;

    Ref<GekkoInputSchema> input_schema;
    int num_players = 2;
    int max_spectators = 0;
    int input_delay = 2;
    int runahead = 0;
    int ticks_per_second = 60;
    int polls_per_tick = 3;
    int prediction_window = 8;
    int max_prediction_window = 8;
    int spectator_delay = 30;
    int rewind_limit = 0;
    int rewind_interval = 30;
    double playback_speed = 1.0;
    double applied_playback_speed = 1.0;
    bool limited_saving = false;
    bool desync_detection = true;
    int max_state_bytes = 65536;
    int disconnect_timeout_ms = 5000;
    PackedStringArray local_action_prefixes;
    bool autostart = false;
    Ref<GekkoTransport> transport;

    std::unique_ptr<NetSession> network;
    std::unique_ptr<PacketRouter> router;
    Mode mode = MODE_NONE;
    bool stress = false;
    std::vector<LocalPlayer> local_players;
    std::vector<int> remote_handles;
    std::unordered_map<int, int32_t> remote_peers;
    std::vector<GekkoSync*> sync_nodes;
    std::vector<uint64_t> sync_ids;
    HashMap<uint64_t, GekkoSync*> syncs_by_id;
    HashMap<uint64_t, String> sync_paths;
    StateWriter state_writer;
    std::vector<GekkoStateNode*> state_nodes;
    std::vector<GekkoSmoothing*> smoothing_nodes;
    std::vector<GekkoAnimationPlayer*> animation_players;
    std::vector<ObjectID> teleported;
    bool sync_nodes_changed = true;

    DeterministicRandom random;
    std::vector<PackedByteArray> current_inputs;
    std::vector<PackedByteArray> previous_inputs;
    int tick = 0;
    int presented_tick = -1;
    bool resimulating = false;
    bool started = false;
    bool stalled = false;
    bool jumped = false;
    int handled_session_events = 0;
    uint64_t last_poll_usec = 0;
    double clock = 0.0;
    double dilation = 0.0;
    PerformanceMeter performance;
    double tick_fraction = 0.0;
    int state_bytes = 0;
    int state_bytes_peak = 0;
    int resimulated_ticks = 0;
    String last_desync;
    bool recording = false;
    Variant replay_data;
    Dictionary start_message;
    DesyncReporter desync_reporter;
    MatchLog match_log;
};

} // namespace godot

VARIANT_ENUM_CAST(GekkoSession::Mode);
