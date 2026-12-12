extends SceneTree

const Match := preload("res://match.gd")
const TICKS := 120

var game: Node


func _initialize() -> void:
	game = Match.new(0, PackedStringArray(["velocity"]))
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	if Gekko.tick < TICKS:
		return false

	print("unsynced cell: desyncs=%d" % game.desyncs)
	quit(0 if game.desyncs > 0 else 1)
	return true
