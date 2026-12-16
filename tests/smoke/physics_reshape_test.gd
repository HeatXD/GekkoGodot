extends SceneTree

const PhysicsMatch := preload("res://physics_match.gd")
const TICKS := 480
const STRESS := "gekko/debug/stress_local_play"


class Reshaper extends Node:
	var world: GekkoPhysicsWorld2D
	var grown: GekkoCollider2D
	var dropped: GekkoCollider2D
	var shifted: GekkoCollider2D
	var zone: GekkoCollider2D

	func _gekko_tick(_input: GekkoInput) -> void:
		match Gekko.tick:
			120:
				grown.shape.size = Vector2(48, 48)
			150:
				zone.shape.size = Vector2(400, 120)
			200:
				dropped.disabled = true
			260:
				dropped.disabled = false
			320:
				shifted.position = Vector2(0, -12)
			400:
				zone.shape.size = Vector2(40, 40)


class Builder extends Node:
	var world: GekkoPhysicsWorld2D
	var body: GekkoBody2D
	var extra: GekkoCollider2D
	var found_added := false
	var found_removed := true

	func _gekko_tick(_input: GekkoInput) -> void:
		var probe := GekkoCircleShape2D.new()
		probe.radius = 2
		var spot := body.fixed_position + Vector2i(0, -200 * GekkoFx.ONE)
		match Gekko.tick:
			10:
				extra = GekkoCollider2D.new()
				extra.shape = probe
				extra.position = Vector2(0, -200)
				body.add_child(extra)
			11:
				found_added = world.overlap_shape(probe, spot).has(body)
			20:
				body.remove_child(extra)
				extra.free()
			21:
				found_removed = world.overlap_shape(probe, spot).has(body)


var game: Node
var runs: Array[Dictionary] = []
var failures := 0
var builder: Builder


func _initialize() -> void:
	start()


func start() -> void:
	game = PhysicsMatch.new()
	var crates: Node = game.world
	var reshaper := Reshaper.new()
	reshaper.name = "Reshaper"
	reshaper.world = game.world
	reshaper.grown = crates.get_node("Crate0").get_child(0)
	reshaper.dropped = crates.get_node("Crate1").get_child(0)
	reshaper.shifted = crates.get_node("Crate2").get_child(0)
	reshaper.zone = game.counter.get_child(0)
	game.add_sync(reshaper, -1, [])
	game.add_child(reshaper)
	root.add_child(game)
	game.session.start()


func build() -> void:
	ProjectSettings.set_setting(STRESS, false)
	game = PhysicsMatch.new()
	builder = Builder.new()
	builder.name = "Builder"
	builder.world = game.world
	builder.body = game.world.get_node("Floor")
	game.add_sync(builder, -1, [])
	game.add_child(builder)
	root.add_child(game)
	game.session.start()


func finish_run() -> void:
	game.session.stop()
	root.remove_child(game)
	game.free()


func _physics_process(_delta: float) -> bool:
	if builder:
		if Gekko.tick < 30:
			return false
		print("physics reshape added=%s removed=%s" % [builder.found_added, not builder.found_removed])
		if not builder.found_added or builder.found_removed:
			failures += 1
		finish_run()
		quit(0 if failures == 0 else 1)
		return true

	if Gekko.tick < TICKS:
		return false

	var crates: Node = game.world
	var grown: GekkoBody2D = crates.get_node("Crate0")
	var dropped: GekkoBody2D = crates.get_node("Crate1")
	print("physics reshape tick=%d desyncs=%d resimulated=%d entered=%d exited=%d grown=%s dropped=%s checksum=%d" % [
		Gekko.tick, game.desyncs, game.director.resimulated, game.counter.entered,
		game.counter.exited, grown.fixed_position, dropped.fixed_position, game.world.get_checksum()])
	if game.desyncs > 0 or game.director.resimulated == 0:
		failures += 1
	if grown.fixed_position.y > 60 * GekkoFx.ONE or dropped.fixed_position.y < 200 * GekkoFx.ONE:
		failures += 1
	runs.append(game.director.checksums.duplicate())
	finish_run()

	if runs.size() < 2:
		start()
		return false

	var mismatches := 0
	for tick in TICKS:
		if runs[0].get(tick) != runs[1].get(tick):
			mismatches += 1
	print("physics reshape repeat mismatches=%d" % mismatches)
	if mismatches > 0:
		failures += 1
	build()
	return false
