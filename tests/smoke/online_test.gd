extends SceneTree

const Match := preload("res://match.gd")
const PORT := 47110
const TICKS := 600
const KICK_TICK := 300
const TIMEOUT_MSEC := 30000

var game: Node
var host := false
var kick := false
var kicked := false
var couch := false


func _initialize() -> void:
	host = "--host" in OS.get_cmdline_user_args()
	couch = "--couch" in OS.get_cmdline_user_args()
	game = Match.new(0 if host else 1, PackedStringArray(["velocity", "cell"]), 3 if couch else 2)
	if "--lag" in OS.get_cmdline_user_args():
		ProjectSettings.set_setting("gekko/debug/simulated_latency_ms", 100)
		ProjectSettings.set_setting("gekko/debug/simulated_jitter_ms", 20)
		ProjectSettings.set_setting("gekko/debug/simulated_packet_loss", 5)
		game.session.input_schema.neutral_after = TICKS - 60
	if "--runahead" in OS.get_cmdline_user_args():
		game.session.runahead = 2
	kick = "--kick" in OS.get_cmdline_user_args()
	if kick:
		game.session.player_disconnected.connect(finish_kick)
	root.add_child(game)

	var peer := ENetMultiplayerPeer.new()
	if host:
		peer.create_server(PORT, 1)
		get_multiplayer().peer_connected.connect(start)
	else:
		peer.create_client("127.0.0.1", PORT)
	get_multiplayer().multiplayer_peer = peer


func _physics_process(_delta: float) -> bool:
	if Time.get_ticks_msec() > TIMEOUT_MSEC:
		print("%s timed out at tick %d" % ["host" if host else "client", Gekko.tick])
		quit(2)
		return true

	if kick:
		if host and not kicked and Gekko.tick >= KICK_TICK:
			kicked = true
			print("host kicked player 1: %s" % game.session.disconnect_player(1))
		return false

	if Gekko.tick < TICKS:
		return false

	if couch and host and game.session.input_schema.prefixes != {0: "p1_", 1: "p2_"}:
		print("host local prefixes %s" % game.session.input_schema.prefixes)
		quit(1)
		return true

	var stats: Dictionary = game.session.get_stats()
	print("%s tick=%d desyncs=%d rollbacks=%s cells=%s" % ["host" if host else "client", Gekko.tick, game.desyncs, stats.rollback, game.fingerprint()])
	print("fingerprint=%s" % game.fingerprint())
	quit(1 if game.desyncs > 0 else 0)
	return true


func finish_kick(handle: int) -> void:
	print("%s saw player %d leave at tick %d" % ["host" if host else "client", handle, Gekko.tick])
	quit(0 if Gekko.tick >= KICK_TICK else 1)


func start(peer: int) -> void:
	if couch:
		game.session.start_online(PackedInt32Array([1, 1, peer]))
	else:
		game.session.start_online()
