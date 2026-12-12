extends SceneTree

const Match := preload("res://match.gd")
const HiddenCounter := preload("res://hidden_counter.gd")
const TICKS := 120

var game: Node


func _initialize() -> void:
	game = Match.new()
	game.movers[0].set_script(HiddenCounter)
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	if Gekko.tick < TICKS:
		return false

	quit(0)
	return true
