extends SceneTree

const Match := preload("res://match.gd")
const PORT := 47110
const TICKS := 600
const TIMEOUT_MSEC := 30000

var game: Node
var host := false


func _initialize() -> void:
	host = "--host" in OS.get_cmdline_user_args()
	game = Match.new(0 if host else 1)
	if "--lag" in OS.get_cmdline_user_args():
		ProjectSettings.set_setting("gekko/debug/simulated_latency_ms", 100)
		ProjectSettings.set_setting("gekko/debug/simulated_jitter_ms", 20)
		ProjectSettings.set_setting("gekko/debug/simulated_packet_loss", 5)
		game.session.input_schema.neutral_after = TICKS - 60
	root.add_child(game)

	var peer := ENetMultiplayerPeer.new()
	if host:
		peer.create_server(PORT, 1)
		get_multiplayer().peer_connected.connect(func(_id: int) -> void: game.session.start_online())
	else:
		peer.create_client("127.0.0.1", PORT)
	get_multiplayer().multiplayer_peer = peer


func _physics_process(_delta: float) -> bool:
	if Time.get_ticks_msec() > TIMEOUT_MSEC:
		print("%s timed out at tick %d" % ["host" if host else "client", Gekko.tick])
		quit(2)
		return true

	if Gekko.tick < TICKS:
		return false

	var stats: Dictionary = game.session.get_stats()
	print("%s tick=%d desyncs=%d rollbacks=%s cells=%s" % ["host" if host else "client", Gekko.tick, game.desyncs, stats.rollback, game.fingerprint()])
	print("fingerprint=%s" % game.fingerprint())
	quit(1 if game.desyncs > 0 else 0)
	return true
