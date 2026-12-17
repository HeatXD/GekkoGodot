extends SceneTree

const Match := preload("res://match.gd")
const PORT := 47114
const WATCHED_TICKS := 150
const HELD_TICKS := 60
const CAUGHT_UP_TICKS := 600
const PAUSE_MSEC := 1000
const TIMEOUT_MSEC := 60000
const SPECTATOR_FINGERPRINT := "user://spectator_rewind_fingerprint.txt"

var game: Node
var role := "client"
var host_fingerprints := {}
var first_pass := {}
var phase := "watch"
var oldest_tick := 0
var rewound_from := 0
var held := 0
var paused_at := 0
var paused_msec := 0
var jumped_to := 0
var checked := 0
var mismatches := 0
var disconnects := 0


func _initialize() -> void:
	var args := OS.get_cmdline_user_args()
	role = "host" if "--host" in args else "spectator" if "--spectator" in args else "client"
	game = Match.new(1 if role == "client" else 0)
	game.session.max_state_bytes = 4096
	game.session.ticked.connect(on_tick)
	game.session.player_disconnected.connect(on_disconnected)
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
			game.session.rewind_limit = 3600
			get_multiplayer().connected_to_server.connect(func() -> void: game.session.spectate())
	get_multiplayer().multiplayer_peer = peer


func start_when_first_player_connects(_id: int) -> void:
	if not game.session.is_running():
		game.session.start_online()


func on_disconnected(_handle: int) -> void:
	disconnects += 1
	if role == "client":
		quit(0)


func _physics_process(_delta: float) -> bool:
	if Time.get_ticks_msec() > TIMEOUT_MSEC:
		print("%s timed out at tick %d in %s" % [role, Gekko.tick, phase])
		quit(2)
		return true

	if phase == "pause" and Time.get_ticks_msec() - paused_msec > PAUSE_MSEC:
		phase = "jump"
		game.session.playback_speed = 1.0
		game.session.seek(-100000)

	if role != "host" or not FileAccess.file_exists(SPECTATOR_FINGERPRINT):
		return false

	var reported := FileAccess.get_file_as_string(SPECTATOR_FINGERPRINT).split(" ", false, 1)
	var tick := int(reported[0])
	var expected: String = host_fingerprints.get(tick, "")
	print("host tick=%d cells=%s spectator=%s disconnects=%d" % [tick, expected, reported[1], disconnects])
	quit(0 if expected == reported[1] and disconnects == 0 else 1)
	return true


func on_tick(tick: int) -> void:
	if role != "spectator":
		host_fingerprints[tick] = game.fingerprint()
		return

	match phase:
		"watch":
			first_pass[tick] = game.fingerprint()
			var playback_range: Vector2i = game.session.get_playback_range()
			if tick - playback_range.x >= WATCHED_TICKS:
				rewound_from = tick
				oldest_tick = playback_range.x
				phase = "hold"
				game.session.playback_speed = -1.0
		"hold":
			compare(tick)
			if tick != rewound_from - held - 1:
				mismatches += 1
			held += 1
			if held == HELD_TICKS:
				phase = "pause"
				paused_at = tick
				paused_msec = Time.get_ticks_msec()
				game.session.playback_speed = 0.0
		"pause":
			mismatches += 1
		"jump":
			compare(tick)
			jumped_to = tick
			phase = "forward"
		"forward":
			compare(tick)
			if tick >= rewound_from + CAUGHT_UP_TICKS:
				report(tick)


func compare(tick: int) -> void:
	if not first_pass.has(tick):
		return
	checked += 1
	if first_pass[tick] != game.fingerprint():
		mismatches += 1


func report(tick: int) -> void:
	phase = "done"
	var file := FileAccess.open(SPECTATOR_FINGERPRINT, FileAccess.WRITE)
	file.store_string("%d %s" % [tick, game.fingerprint()])
	file.close()

	var buffered: int = game.session.get_stats().get("buffered_ticks", -1)
	print("spectator oldest=%d rewound_from=%d paused_at=%d jumped_to=%d checked=%d mismatches=%d disconnects=%d buffered=%d" % [oldest_tick, rewound_from, paused_at, jumped_to, checked, mismatches, disconnects, buffered])
	var passed: bool = mismatches == 0 and disconnects == 0 and jumped_to == oldest_tick and paused_at == rewound_from - HELD_TICKS
	quit(0 if passed and checked >= HELD_TICKS + WATCHED_TICKS / 2 and buffered < 60 else 1)
