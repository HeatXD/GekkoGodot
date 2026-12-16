extends GekkoPhysicsWorld3D

const PlayerScene := preload("res://player.tscn")

const FALL_LIMIT := -6 * GekkoFx.ONE
const DROP := Vector3i(-2 * GekkoFx.ONE, 5 * GekkoFx.ONE, -GekkoFx.ONE)
const DROP_SPREAD := 768
const SPAWNS: Array[Vector3i] = [
	Vector3i(-4096, 0, 2048), Vector3i(-3072, 0, 2048), Vector3i(-2048, 0, 2048), Vector3i(-1024, 0, 2048),
]
const COLORS: Array[Color] = [Color("e05a5a"), Color("5a8ee0"), Color("5ac46b"), Color("e0c45a")]

var scores := PackedInt32Array()


func spawn_players(count: int) -> void:
	scores.resize(count)
	scores.fill(0)

	for index in count:
		var player: GekkoCharacter3D = PlayerScene.instantiate()
		player.name = "Player%d" % (index + 1)
		player.index = index
		player.color = COLORS[index]
		player.spawn = SPAWNS[index]
		player.position = GekkoFx.to_vector(SPAWNS[index])
		player.get_node("GekkoSync").player = index
		add_child(player)


func _gekko_tick(_input: GekkoInput) -> void:
	for prop in get_tree().get_nodes_in_group(&"props"):
		if prop.fixed_position.y < FALL_LIMIT:
			var spread := Vector3i(Gekko.randi_range(-DROP_SPREAD, DROP_SPREAD), 0, Gekko.randi_range(-DROP_SPREAD, DROP_SPREAD))
			prop.drop(DROP + spread)


func _on_goal_body_entered(body: Node) -> void:
	if body.is_in_group(&"props") and body.last_touch >= 0:
		scores[body.last_touch] += 1
		body.last_touch = -1
