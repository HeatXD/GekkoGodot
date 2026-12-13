extends SceneTree

const Match := preload("res://match.gd")
const TICKS := 300
const TIMEOUT_MSEC := 30000

var game: Node
const REPLAY_DATA := {"stage": 3}

var replay_path := ""
var peeked_path := ""
var recorded_tick := 0
var recorded := ""
var replayed := ""
var finished := false


func _initialize() -> void:
	ProjectSettings.set_setting("gekko/debug/record_matches", true)
	game = Match.new()
	game.session.replay_saved.connect(func(path: String) -> void: replay_path = path)
	game.session.replay_data = REPLAY_DATA
	game.session.ticked.connect(record_at)
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	if Time.get_ticks_msec() > TIMEOUT_MSEC:
		print("replay timed out at tick %d" % Gekko.tick)
		quit(2)
		return true

	if not finished:
		return false

	var replay_data: Variant = game.session.replay_data
	print("tick %d recorded %s replayed %s from %s, data %s, saved mid-match to %s" % [recorded_tick, recorded, replayed, replay_path, replay_data, peeked_path])
	var passed: bool = recorded == replayed and game.desyncs == 0 and replay_data == REPLAY_DATA
	quit(0 if passed and FileAccess.file_exists(peeked_path) else 1)
	return true


func record_at(tick: int) -> void:
	if tick == TICKS / 2:
		peeked_path = game.session.save_replay()

	if tick != TICKS:
		return

	recorded_tick = tick
	recorded = game.fingerprint()
	game.session.stop()
	game.queue_free()
	ProjectSettings.set_setting("gekko/debug/record_matches", false)
	start_replay.call_deferred()


func replay_at(tick: int) -> void:
	if tick == recorded_tick:
		replayed = game.fingerprint()


func start_replay() -> void:
	game = Match.new()
	game.session.session_stopped.connect(func(_reason: String) -> void: finished = true)
	game.session.ticked.connect(replay_at)
	root.add_child(game)
	game.session.start_replay(replay_path)
