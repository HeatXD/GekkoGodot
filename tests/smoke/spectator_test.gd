extends SceneTree

const Match := preload("res://match.gd")
const PORT := 47112
const CHECK_TICK := 400
const TICKS := 600
const TIMEOUT_MSEC := 30000
const SPECTATOR_FINGERPRINT := "user://spectator_fingerprint.txt"

var game: Node
var role := "client"
var host_fingerprint := ""
var pauses := 0
var resumes := 0


func _initialize() -> void:
	var args := OS.get_cmdline_user_args()
	role = "host" if "--host" in args else "spectator" if "--spectator" in args else "client"
	game = Match.new(1 if role == "client" else 0)
	game.session.ticked.connect(on_tick)
	root.add_child(game)

	var peer := ENetMultiplayerPeer.new()
	if role == "host":
		DirAccess.remove_absolute(SPECTATOR_FINGERPRINT)
		game.session.max_spectators = 1
		peer.create_server(PORT, 2)
		get_multiplayer().peer_connected.connect(start_when_first_player_connects)
	else:
		peer.create_client("127.0.0.1", PORT)
		if role == "spectator":
			game.session.spectator_delay = 30
			game.session.spectator_paused.connect(func() -> void: pauses += 1)
			game.session.spectator_resumed.connect(func() -> void: resumes += 1)
			get_multiplayer().connected_to_server.connect(func() -> void: game.session.spectate())
	get_multiplayer().multiplayer_peer = peer


func start_when_first_player_connects(_id: int) -> void:
	if not game.session.is_running():
		game.session.start_online()


func _physics_process(_delta: float) -> bool:
	if Time.get_ticks_msec() > TIMEOUT_MSEC:
		print("%s timed out at tick %d" % [role, Gekko.tick])
		quit(2)
		return true

	if Gekko.tick < TICKS or role != "host" or not FileAccess.file_exists(SPECTATOR_FINGERPRINT):
		return false

	var spectator_fingerprint := FileAccess.get_file_as_string(SPECTATOR_FINGERPRINT)
	print("host tick=%d cells=%s spectator=%s" % [CHECK_TICK, host_fingerprint, spectator_fingerprint])
	quit(0 if spectator_fingerprint == host_fingerprint else 1)
	return true


func on_tick(tick: int) -> void:
	if tick == TICKS and role == "client":
		quit(0)
		return

	if tick != CHECK_TICK:
		return

	host_fingerprint = game.fingerprint()
	if role != "spectator":
		return

	var file := FileAccess.open(SPECTATOR_FINGERPRINT, FileAccess.WRITE)
	file.store_string(host_fingerprint)
	file.close()
	var buffered: int = game.session.get_stats().get("buffered_ticks", -1)
	print("spectator tick=%d cells=%s pauses=%d resumes=%d buffered=%d" % [tick, host_fingerprint, pauses, resumes, buffered])
	quit(0 if pauses > 0 and resumes > 0 and buffered >= 0 else 1)
