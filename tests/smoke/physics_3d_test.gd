extends SceneTree

const ScriptedInput := preload("res://scripted_input.gd")
const TICKS := 400


class Walker extends GekkoCharacter3D:
	var fall := GekkoFx.ratio(98, 600)

	func _gekko_tick(input: GekkoInput) -> void:
		var motion := velocity
		motion.x = input.get_axis(&"move_x") * 4 * GekkoFx.ONE
		motion.z = input.get_axis(&"move_y") * 4 * GekkoFx.ONE
		motion.y -= fall
		if input.is_pressed(&"jump") and is_on_floor():
			motion.y = 5 * GekkoFx.ONE
		velocity = motion
		move()


class Recorder extends Node:
	var world: GekkoPhysicsWorld3D
	var checksums := {}

	func _gekko_tick(_input: GekkoInput) -> void:
		checksums[Gekko.tick] = world.get_checksum()


var session: GekkoSession
var recorder: Recorder
var desyncs := 0
var runs: Array[Dictionary] = []


func _initialize() -> void:
	start()


func start() -> void:
	var game := Node.new()
	game.name = "Game"
	session = GekkoSession.new()
	session.num_players = 1
	session.input_schema = ScriptedInput.new(2)
	session.desync_detected.connect(func(_report: Dictionary) -> void: desyncs += 1)
	game.add_child(session)

	var world := GekkoPhysicsWorld3D.new()
	world.name = "World"
	game.add_child(world)
	add_body(world, GekkoBody3D.new(), "Floor", GekkoBody3D.STATIC, Vector3(0, -0.5, 0), box(Vector3(20, 1, 20)))
	var shapes: Array[GekkoShape3D] = [box(Vector3(1, 1, 1)), sphere(0.5), capsule(0.4, 1.6)]
	for i in 9:
		add_body(world, GekkoBody3D.new(), "Piece%d" % i, GekkoBody3D.DYNAMIC, Vector3(i % 3 - 1, 2 + i, i / 3 - 1), shapes[i % 3])
	var walker := Walker.new()
	add_body(world, walker, "Walker", GekkoBody3D.KINEMATIC, Vector3(3, 1, 0), capsule(0.5, 2))
	var sync := GekkoSync.new()
	sync.player = 0
	walker.add_child(sync)
	var area := GekkoArea3D.new()
	add_body(world, area, "Zone", GekkoBody3D.STATIC, Vector3(0, 1, 0), box(Vector3(4, 2, 4)))

	recorder = Recorder.new()
	recorder.name = "Recorder"
	recorder.world = world
	var recorder_sync := GekkoSync.new()
	recorder_sync.ignored = PackedStringArray(["checksums"])
	recorder.add_child(recorder_sync)
	game.add_child(recorder)

	root.add_child(game)
	session.start()


func add_body(world: Node, body: GekkoBody3D, body_name: String, type: GekkoBody3D.Type, at: Vector3, shape: GekkoShape3D) -> void:
	body.name = body_name
	body.type = type
	body.position = at
	var collider := GekkoCollider3D.new()
	collider.shape = shape
	body.add_child(collider)
	world.add_child(body)


func box(size: Vector3) -> GekkoBoxShape3D:
	var shape := GekkoBoxShape3D.new()
	shape.size = size
	return shape


func sphere(radius: float) -> GekkoSphereShape3D:
	var shape := GekkoSphereShape3D.new()
	shape.radius = radius
	return shape


func capsule(radius: float, height: float) -> GekkoCapsuleShape3D:
	var shape := GekkoCapsuleShape3D.new()
	shape.radius = radius
	shape.height = height
	return shape


func _physics_process(_delta: float) -> bool:
	if Gekko.tick < TICKS:
		return false

	runs.append(recorder.checksums.duplicate())
	var walker: GekkoCharacter3D = root.get_node("Game/World/Walker")
	print("physics 3d tick=%d desyncs=%d walker=%s on_floor=%s" % [Gekko.tick, desyncs, walker.fixed_position, walker.is_on_floor()])
	session.stop()
	var game := root.get_node("Game")
	root.remove_child(game)
	game.free()
	if runs.size() < 2:
		start()
		return false

	var mismatches := 0
	for tick in TICKS:
		if runs[0].get(tick) != runs[1].get(tick):
			mismatches += 1
	print("physics 3d repeat mismatches=%d" % mismatches)
	quit(0 if desyncs == 0 and mismatches == 0 else 1)
	return true
