extends SceneTree

const Match := preload("res://match.gd")
const TICKS := 240

var game: Node


func _initialize() -> void:
	ProjectSettings.set_setting("gekko/debug/stress_local_play", true)
	game = Match.new()
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	if Gekko.tick < TICKS:
		return false

	var performance: Dictionary = game.session.get_stats().performance
	print("performance %s" % performance)
	var timed: bool = performance.tick_usec > 0.0 and performance.save_usec > 0.0 and performance.load_usec > 0.0
	var budgeted: bool = performance.rollback_budget > 0 and performance.frame_usec > 16000.0
	var peaked: bool = performance.update_peak_usec >= performance.update_usec * 0.5
	quit(0 if timed and budgeted and peaked else 1)
	return true
