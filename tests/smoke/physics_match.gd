extends Node

const ScriptedInput := preload("res://scripted_input.gd")
const Player := preload("res://physics_player.gd")
const Counter := preload("res://physics_counter.gd")
const Crate := preload("res://physics_crate.tscn")


class Director extends Node:
	var spawner: GekkoSpawner
	var world: GekkoPhysicsWorld2D
	var checksums := {}
	var resimulated := 0

	func _gekko_tick(_input: GekkoInput) -> void:
		checksums[Gekko.tick] = world.get_checksum()
		if Gekko.is_resimulating():
			resimulated += 1
		if Gekko.tick % 45 == 1:
			spawner.spawn(Crate, {"position": Vector2i((Gekko.tick % 7) * 40 - 120, -200) * GekkoFx.ONE})
		if Gekko.tick % 90 == 2 and spawner.get_child_count() > 3:
			spawner.despawn(spawner.get_child(0))


var session := GekkoSession.new()
var world := GekkoPhysicsWorld2D.new()
var spawner := GekkoSpawner.new()
var director := Director.new()
var player := Player.new()
var counter := Counter.new()
var desyncs := 0


func _init() -> void:
	session.num_players = 1
	session.input_schema = ScriptedInput.new(1)
	session.desync_detected.connect(func(_report: Dictionary) -> void: desyncs += 1)
	add_child(session)

	world.name = "World"
	add_child(world)
	add_body(world, "Floor", GekkoBody2D.STATIC, Vector2(0, 100), Vector2(800, 40))
	add_body(world, "WallLeft", GekkoBody2D.STATIC, Vector2(-380, 0), Vector2(40, 400))
	add_body(world, "WallRight", GekkoBody2D.STATIC, Vector2(380, 0), Vector2(40, 400))
	for i in 3:
		add_body(world, "Crate%d" % i, GekkoBody2D.DYNAMIC, Vector2(-176 + i * 60, 60), Vector2(24, 24))

	player.name = "Player"
	player.position = Vector2(-200, 40)
	add_collider(player, Vector2(20, 40))
	add_sync(player, 0, [])
	world.add_child(player)

	counter.name = "Counter"
	counter.position = Vector2(-200, 0)
	add_collider(counter, Vector2(120, 40))
	add_sync(counter, -1, ["entered", "exited"])
	world.add_child(counter)

	spawner.name = "Spawner"
	world.add_child(spawner)

	director.name = "Director"
	director.spawner = spawner
	director.world = world
	var sync := add_sync(director, -1, [])
	sync.ignored = PackedStringArray(["checksums", "resimulated"])
	add_child(director)


func add_body(parent: Node, body_name: String, type: GekkoBody2D.Type, at: Vector2, size: Vector2) -> GekkoBody2D:
	var body := GekkoBody2D.new()
	body.name = body_name
	body.type = type
	body.position = at
	add_collider(body, size)
	parent.add_child(body)
	return body


func add_collider(body: Node, size: Vector2) -> void:
	var shape := GekkoRectShape2D.new()
	shape.size = size
	var collider := GekkoCollider2D.new()
	collider.shape = shape
	body.add_child(collider)


func add_sync(node: Node, player_handle: int, properties: Array) -> GekkoSync:
	var sync := GekkoSync.new()
	sync.player = player_handle
	sync.properties = PackedStringArray(properties)
	node.add_child(sync)
	return sync
