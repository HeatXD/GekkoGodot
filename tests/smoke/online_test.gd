extends SceneTree

const Match := preload("res://match.gd")
const PORT := 47110
const TICKS := 600
const KICK_TICK := 300
const SETTLE_TICK := 120
const RETUNE_TICKS := {
	150: {"prediction_window": 16, "input_delay": 3, "runahead": 1},
	350: {"prediction_window": 4, "input_delay": 0, "runahead": 0},
}
const TIMEOUT_MSEC := 30000

var game: Node
var host := false
var kick := false
var couch := false
var retune := false
var slowest_rate := 1000.0
var fastest_rate := 0.0
var rate_total := 0.0
var rate_samples := 0
var first_tick_msec := 0


func _initialize() -> void:
	host = "--host" in OS.get_cmdline_user_args()
	couch = "--couch" in OS.get_cmdline_user_args()
	game = Match.new(0 if host else 1, PackedStringArray(["velocity", "cell"]), 3 if couch else 2)
	if "--lag" in OS.get_cmdline_user_args():
		ProjectSettings.set_setting("gekko/debug/simulated_latency_ms", arg_value("--latency=", 100))
		ProjectSettings.set_setting("gekko/debug/simulated_jitter_ms", 20)
		ProjectSettings.set_setting("gekko/debug/simulated_packet_loss", 5)
		game.session.input_schema.neutral_after = TICKS - 60
	var window := arg_value("--window=", 0)
	if window > 0:
		game.session.max_prediction_window = window
		game.session.prediction_window = window
	game.session.input_delay = arg_value("--delay=", game.session.input_delay)
	game.session.limited_saving = "--limited" in OS.get_cmdline_user_args()
	if "--mixed" in OS.get_cmdline_user_args():
		game.session.limited_saving = host
		game.session.desync_detection = host
		game.session.max_prediction_window = 8 if host else 12
		game.session.prediction_window = 6 if host else 12
		game.session.max_state_bytes = 4096 if host else 2048
	if "--runahead" in OS.get_cmdline_user_args():
		game.session.runahead = 2
	retune = "--retune" in OS.get_cmdline_user_args()
	if retune:
		game.session.max_prediction_window = 16
	kick = "--kick" in OS.get_cmdline_user_args()
	if kick:
		game.session.player_disconnected.connect(finish_kick)
	game.session.ticked.connect(on_tick)
	root.add_child(game)

	var peer := ENetMultiplayerPeer.new()
	if host:
		peer.create_server(arg_value("--port=", PORT), 1)
		get_multiplayer().peer_connected.connect(start)
	else:
		peer.create_client("127.0.0.1", arg_value("--port=", PORT))
	get_multiplayer().multiplayer_peer = peer


func _physics_process(_delta: float) -> bool:
	if Time.get_ticks_msec() > TIMEOUT_MSEC:
		print("%s timed out at tick %d" % ["host" if host else "client", Gekko.tick])
		quit(2)
		return true
	return false


func on_tick(tick: int) -> void:
	if tick == SETTLE_TICK:
		first_tick_msec = Time.get_ticks_msec()
	var rate: float = game.session.get_stats().get("tick_rate", 0.0)
	slowest_rate = minf(slowest_rate, rate)
	fastest_rate = maxf(fastest_rate, rate)
	rate_total += rate
	rate_samples += 1

	if retune and RETUNE_TICKS.has(tick):
		for setting in RETUNE_TICKS[tick]:
			game.session.set(setting, RETUNE_TICKS[tick][setting])
			if game.session.get(setting) != RETUNE_TICKS[tick][setting]:
				print("%s stayed at %d" % [setting, game.session.get(setting)])
				quit(1)
				return

	if kick:
		if host and tick == KICK_TICK:
			print("host kicked player 1: %s" % game.session.disconnect_player(1))
		return

	if tick != TICKS:
		return

	if couch and host and game.session.input_schema.prefixes != {0: "p1_", 1: "p2_"}:
		print("host local prefixes %s" % game.session.input_schema.prefixes)
		quit(1)
		return

	var stats: Dictionary = game.session.get_stats()
	print("%s tick=%d desyncs=%d rollbacks=%s rate avg=%.2f min=%.2f max=%.2f tps=%.2f cells=%s" % ["host" if host else "client", tick, game.desyncs, stats.rollback, rate_total / maxi(rate_samples, 1), slowest_rate, fastest_rate, (tick - SETTLE_TICK) * 1000.0 / (Time.get_ticks_msec() - first_tick_msec), game.fingerprint()])
	if slowest_rate < game.session.ticks_per_second * 0.97 - 0.001 or fastest_rate > game.session.ticks_per_second * 1.03 + 0.001:
		print("rate left 97%%..103%%: %.2f..%.2f" % [slowest_rate, fastest_rate])
		quit(1)
		return
	var average_rate := rate_total / maxi(rate_samples, 1)
	if absf(average_rate - game.session.ticks_per_second) > game.session.ticks_per_second * 0.01:
		print("time dilation averaged %.2f Hz" % average_rate)
		quit(1)
		return
	print("fingerprint=%s" % game.fingerprint())
	quit(1 if game.desyncs > 0 else 0)


func finish_kick(handle: int) -> void:
	print("%s saw player %d leave at tick %d" % ["host" if host else "client", handle, Gekko.tick])
	quit(0 if not host or Gekko.tick >= KICK_TICK else 1)


func start(peer: int) -> void:
	if couch:
		game.session.start_online(PackedInt32Array([1, 1, peer]))
	else:
		game.session.start_online()


func arg_value(prefix: String, fallback: int) -> int:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with(prefix):
			return int(arg.trim_prefix(prefix))
	return fallback
