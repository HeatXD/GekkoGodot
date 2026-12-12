extends SceneTree

const Match := preload("res://match.gd")
const PORT := 47111
const TIMEOUT_MSEC := 30000

var game: Node
var host := false
var report := {}


func _initialize() -> void:
	host = "--host" in OS.get_cmdline_user_args()
	game = Match.new(0 if host else 1)
	if not host:
		game.movers[1].drift = Vector2i(1, 0)
	game.session.desync_detected.connect(func(desync: Dictionary) -> void: report = desync)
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

	if report.is_empty():
		return false

	var paths: Array = report.nodes.map(func(node: Dictionary) -> String: return node.path)
	print("%s desync tick=%d nodes=%s exchanged=%s file=%s" % ["host" if host else "client", report.tick, paths, report.remote_hashes_received, report.file])
	quit(0 if paths == ["Mover1"] and report.remote_hashes_received else 1)
	return true
