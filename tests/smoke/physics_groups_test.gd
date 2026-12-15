extends SceneTree

const PhysicsMatch := preload("res://physics_match.gd")
const TICKS := 480


class Sensor extends GekkoColliderGroup2D:
	var entered := 0
	var exited := 0

	func _ready() -> void:
		body_entered.connect(func(_body: Node) -> void: entered += 1)
		body_exited.connect(func(_body: Node) -> void: exited += 1)


class Toggler extends Node:
	var world: GekkoPhysicsWorld2D
	var ledge: GekkoColliderGroup2D
	var sensor: Sensor
	var ledge_hit := false
	var dropped := false

	func _gekko_tick(_input: GekkoInput) -> void:
		match Gekko.tick:
			100:
				var hit := world.raycast(Vector2i(250, -300) * GekkoFx.ONE, Vector2i(250, 0) * GekkoFx.ONE)
				ledge_hit = hit.get("group") == ledge
			200:
				ledge.disabled = true
			230:
				dropped = world.raycast(Vector2i(250, -300) * GekkoFx.ONE, Vector2i(250, 0) * GekkoFx.ONE).get("group") != ledge
			260:
				sensor.collision_mask = 0
			290:
				sensor.collision_mask = 1
			320:
				ledge.disabled = false
			360:
				ledge.collision_layer = 2
			400:
				ledge.collision_layer = 1


var game: Node
var shelf: GekkoBody2D
var runs: Array[Dictionary] = []
var failures := 0


func _initialize() -> void:
	start()


func start() -> void:
	game = PhysicsMatch.new()
	shelf = GekkoBody2D.new()
	shelf.name = "Shelf"
	shelf.type = GekkoBody2D.STATIC
	shelf.position = Vector2(60, -60)

	var ledge := GekkoColliderGroup2D.new()
	ledge.name = "Ledge"
	game.add_collider(ledge, Vector2(400, 10))
	shelf.add_child(ledge)

	var sensor := Sensor.new()
	sensor.name = "Sensor"
	sensor.trigger = true
	sensor.collision_layer = 2
	sensor.position = Vector2(0, -40)
	game.add_collider(sensor, Vector2(400, 40))
	game.add_sync(sensor, -1, ["entered", "exited"])
	shelf.add_child(sensor)
	game.world.add_child(shelf)

	var toggler := Toggler.new()
	toggler.name = "Toggler"
	toggler.world = game.world
	toggler.ledge = ledge
	toggler.sensor = sensor
	game.add_sync(toggler, -1, ["ledge_hit", "dropped"])
	game.add_child(toggler)
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	if Gekko.tick < TICKS:
		return false

	var sensor: Sensor = shelf.get_node("Sensor")
	var toggler: Node = game.get_node("Toggler")
	print("physics groups tick=%d desyncs=%d resimulated=%d entered=%d exited=%d ledge_hit=%s dropped=%s checksum=%d" % [
		Gekko.tick, game.desyncs, game.director.resimulated, sensor.entered, sensor.exited,
		toggler.ledge_hit, toggler.dropped, game.world.get_checksum()])
	if game.desyncs > 0 or game.director.resimulated == 0:
		failures += 1
	if sensor.entered == 0 or sensor.exited == 0 or not toggler.ledge_hit or not toggler.dropped:
		failures += 1
	runs.append(game.director.checksums.duplicate())
	game.session.stop()
	root.remove_child(game)
	game.free()

	if runs.size() < 2:
		start()
		return false

	var mismatches := 0
	for tick in TICKS:
		if runs[0].get(tick) != runs[1].get(tick):
			mismatches += 1
	print("physics groups repeat mismatches=%d" % mismatches)
	quit(0 if failures == 0 and mismatches == 0 else 1)
	return true
