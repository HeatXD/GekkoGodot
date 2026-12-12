extends SceneTree

const Match := preload("res://match.gd")
const TICKS := 600

var game: Node


func _initialize() -> void:
	game = Match.new()
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	if Gekko.tick < TICKS:
		return false

	var stats: Dictionary = game.session.get_stats()
	print("local tick=%d desyncs=%d state_bytes=%d cells=%s" % [Gekko.tick, game.desyncs, stats.state_bytes, game.fingerprint()])
	quit(1 if game.desyncs > 0 else 0)
	return true
