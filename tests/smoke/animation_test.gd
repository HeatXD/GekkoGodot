extends SceneTree

const Match := preload("res://match.gd")
const Animated := preload("res://animated.gd")
const TICKS := 600

var game: Node
var animated: Node2D


func _initialize() -> void:
	game = Match.new()
	animated = Animated.new()
	animated.name = "Animated"
	game.add_child(animated)
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	if Gekko.tick < TICKS:
		return false

	print("animation tick=%d desyncs=%d resimulated=%d total=%d" % [Gekko.tick, game.desyncs, animated.resimulated_ticks, animated.total])
	quit(1 if game.desyncs > 0 or animated.resimulated_ticks == 0 else 0)
	return true
