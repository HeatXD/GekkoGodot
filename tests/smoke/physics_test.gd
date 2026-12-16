extends SceneTree

const PhysicsMatch := preload("res://physics_match.gd")
const TICKS := 600

var game: Node
var first_run := {}
var failures := 0


func _initialize() -> void:
	start()


func start() -> void:
	game = PhysicsMatch.new()
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	if Gekko.tick < TICKS:
		return false

	var director: Node = game.director
	var summary := "tick=%d desyncs=%d resimulated=%d bodies=%d entered=%d exited=%d player=%s on_floor=%s checksum=%d" % [
		Gekko.tick, game.desyncs, director.resimulated, game.world.get_body_count(),
		game.counter.entered, game.counter.exited, game.player.fixed_position,
		game.player.is_on_floor(), game.world.get_checksum()]
	print("physics " + summary)

	if game.desyncs > 0 or director.resimulated == 0:
		failures += 1

	if first_run.is_empty():
		first_run = director.checksums.duplicate()
		game.session.stop()
		root.remove_child(game)
		game.free()
		start()
		return false

	var mismatches := 0
	for tick in TICKS:
		if first_run.get(tick) != director.checksums.get(tick):
			mismatches += 1
	print("physics repeat mismatches=%d" % mismatches)
	if mismatches > 0 or game.counter.entered == 0 or game.counter.exited == 0:
		failures += 1
	quit(0 if failures == 0 else 1)
	return true
