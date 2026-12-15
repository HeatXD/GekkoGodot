extends SceneTree

const ScriptedInput := preload("res://scripted_input.gd")
const COUNT := 32
const SETTLE_TICKS := 240
const MAX_BYTES_PER_BODY := 160

var measured := {}
var settling: Node
var settle_world: GekkoPhysicsWorld
var settle_base := 0
var settle_2d := true


func _process(_delta: float) -> bool:
	if measured.is_empty():
		for is_2d in [true, false]:
			for type in [GekkoBody2D.STATIC, GekkoBody2D.KINEMATIC, GekkoBody2D.DYNAMIC]:
				measured[label(is_2d, type)] = idle_bytes(is_2d, type)
		start_settling(true)
	return false


func _physics_process(_delta: float) -> bool:
	if not settling or Gekko.tick < SETTLE_TICKS:
		return false

	measured[label(settle_2d, -1)] = (settle_world.get_state_bytes() - settle_base) / COUNT
	settling.get_child(0).stop()
	root.remove_child(settling)
	settling.free()
	settling = null
	if settle_2d:
		start_settling(false)
		return false

	var failures := 0
	for key in measured:
		print("physics size %s=%d bytes per body" % [key, measured[key]])
		if measured[key] <= 0 or measured[key] > MAX_BYTES_PER_BODY:
			failures += 1
	quit(0 if failures == 0 else 1)
	return true


func label(is_2d: bool, type: int) -> String:
	var names := ["static", "kinematic", "dynamic"]
	return "%s %s" % ["2d" if is_2d else "3d", "dynamic resting" if type < 0 else names[type]]


func idle_bytes(is_2d: bool, type: int) -> int:
	var world := new_world(is_2d)
	root.add_child(world)
	var empty := world.get_state_bytes()
	for i in COUNT:
		add_body(world, is_2d, type, i, 0)
	var bytes := world.get_state_bytes()
	root.remove_child(world)
	world.free()
	return (bytes - empty) / COUNT


func start_settling(is_2d: bool) -> void:
	settle_2d = is_2d
	settling = Node.new()
	var session := GekkoSession.new()
	session.num_players = 1
	session.input_schema = ScriptedInput.new(0)
	settling.add_child(session)
	settle_world = new_world(is_2d)
	settling.add_child(settle_world)
	var ground := add_body(settle_world, is_2d, GekkoBody2D.STATIC, 0, 0)
	ground.name = "Ground"
	var ground_collider: Node = ground.get_child(0)
	if is_2d:
		ground.position = Vector2(COUNT * 32, 40)
		ground_collider.shape.size = Vector2(COUNT * 64 + 64, 40)
	else:
		ground.position = Vector3(COUNT, -0.5, 0)
		ground_collider.shape.size = Vector3(COUNT * 2 + 2, 1, 4)
	root.add_child(settling)
	settle_base = settle_world.get_state_bytes()
	for i in COUNT:
		add_body(settle_world, is_2d, GekkoBody2D.DYNAMIC, i, 1)
	session.start()


func new_world(is_2d: bool) -> GekkoPhysicsWorld:
	var world: GekkoPhysicsWorld = GekkoPhysicsWorld2D.new() if is_2d else GekkoPhysicsWorld3D.new()
	world.name = "World"
	return world


func add_body(world: Node, is_2d: bool, type: int, index: int, row: int) -> Node:
	var body: Node
	var collider: Node
	if is_2d:
		body = GekkoBody2D.new()
		body.position = Vector2(index * 64 + 16, -row * 24)
		collider = GekkoCollider2D.new()
		collider.shape = GekkoRectShape2D.new()
		collider.shape.size = Vector2(24, 24)
	else:
		body = GekkoBody3D.new()
		body.position = Vector3(index * 2 + 0.5, row * 0.75, 0.25)
		collider = GekkoCollider3D.new()
		collider.shape = GekkoBoxShape3D.new()
		collider.shape.size = Vector3(1, 1, 1)
	body.name = "Body%d_%d" % [row, index]
	body.type = type
	body.add_child(collider)
	world.add_child(body)
	return body
