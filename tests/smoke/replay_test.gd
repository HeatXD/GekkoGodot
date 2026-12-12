extends SceneTree

const Match := preload("res://match.gd")
const TICKS := 300
const TIMEOUT_MSEC := 30000

var game: Node
var replay_path := ""
var recorded_tick := 0
var recorded := ""
var replayed := ""
var finished := false


func _initialize() -> void:
	ProjectSettings.set_setting("gekko/debug/record_matches", true)
	game = Match.new()
	game.session.replay_saved.connect(func(path: String) -> void: replay_path = path)
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	if Time.get_ticks_msec() > TIMEOUT_MSEC:
		print("replay timed out at tick %d" % Gekko.tick)
		quit(2)
		return true

	if recorded.is_empty() and Gekko.tick >= TICKS:
		recorded_tick = Gekko.tick
		recorded = game.fingerprint()
		game.session.stop()
		game.queue_free()
		ProjectSettings.set_setting("gekko/debug/record_matches", false)
		start_replay.call_deferred()
		return false

	if not recorded.is_empty() and replayed.is_empty() and Gekko.tick == recorded_tick:
		replayed = game.fingerprint()

	if not finished:
		return false

	print("tick %d recorded %s replayed %s from %s" % [recorded_tick, recorded, replayed, replay_path])
	quit(0 if recorded == replayed and game.desyncs == 0 else 1)
	return true


func start_replay() -> void:
	game = Match.new()
	game.session.session_stopped.connect(func(_reason: String) -> void: finished = true)
	root.add_child(game)
	game.session.start_replay(replay_path)
