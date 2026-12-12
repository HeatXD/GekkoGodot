extends SceneTree

const Match := preload("res://match.gd")
const Animated := preload("res://animated.gd")
const TICKS := 300

var game: Node
var animated: Node2D


func _initialize() -> void:
	game = Match.new()
	animated = Animated.new(&"pulse", false)
	animated.name = "Animated"
	game.add_child(animated)
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	if Gekko.tick < TICKS:
		return false

	var unique := {}
	for tick in animated.hits:
		unique[tick] = true

	var once_per_tick: bool = animated.hits.size() == animated.real_ticks and unique.size() == animated.hits.size()
	print("method track real_ticks=%d hits=%d resimulated=%d hits_while_resimulating=%d" % [animated.real_ticks, animated.hits.size(), animated.resimulated_ticks, animated.hits_while_resimulating])
	quit(0 if once_per_tick and animated.hits_while_resimulating == 0 and animated.resimulated_ticks > 0 else 1)
	return true
