extends Node3D

const PlayerScene := preload("res://player.tscn")

const SUBUNITS := 1000
const PLATFORM_RADIUS := 8 * SUBUNITS
const PLAYER_RADIUS := SUBUNITS / 2
const PLAYER_HEIGHT := 1800
const FALL_LIMIT := -8 * SUBUNITS
const DROP_HEIGHT := 3 * SUBUNITS
const RESPAWN_SPREAD := SUBUNITS
const SPAWNS: Array[Vector2i] = [
	Vector2i(5000, 0), Vector2i(3536, 3536), Vector2i(0, 5000), Vector2i(-3536, 3536),
	Vector2i(-5000, 0), Vector2i(-3536, -3536), Vector2i(0, -5000), Vector2i(3536, -3536),
]
const COLORS: Array[Color] = [
	Color("e05a5a"), Color("5a8ee0"), Color("5ac46b"), Color("e0c45a"),
	Color("b05ae0"), Color("5ad4d4"), Color("e08a3c"), Color("e8e8e8"),
]

var scores := PackedInt32Array()
var last_hit_by := PackedInt32Array()
var players: Array[Node3D] = []


static func is_over_platform(point: Vector3i) -> bool:
	return point.x * point.x + point.z * point.z <= PLATFORM_RADIUS * PLATFORM_RADIUS


static func integer_sqrt(value: int) -> int:
	var root := 0
	var bit := 1 << 62
	while bit > value:
		bit >>= 2

	while bit != 0:
		if value >= root + bit:
			value -= root + bit
			root = (root >> 1) + bit
		else:
			root >>= 1
		bit >>= 2

	return root


func spawn_players(count: int) -> void:
	scores.resize(count)
	scores.fill(0)
	last_hit_by.resize(count)
	last_hit_by.fill(-1)

	for index in count:
		var spot := SPAWNS[index * SPAWNS.size() / count]
		var player: Node3D = PlayerScene.instantiate()
		player.name = "Player%d" % (index + 1)
		player.color = COLORS[index]
		player.spawn = Vector3i(spot.x, DROP_HEIGHT, spot.y)
		player.get_node("GekkoSync").player = index
		add_child(player)
		players.append(player)


func _gekko_tick(_input: GekkoInput) -> void:
	for first in players.size():
		for second in range(first + 1, players.size()):
			if bump(players[first], players[second]):
				last_hit_by[first] = second
				last_hit_by[second] = first

	for index in players.size():
		if players[index].position_fp.y >= FALL_LIMIT:
			continue
		if last_hit_by[index] >= 0:
			scores[last_hit_by[index]] += 1
		last_hit_by[index] = -1
		players[index].respawn(Gekko.randi_range(-RESPAWN_SPREAD, RESPAWN_SPREAD))


func bump(first: Node3D, second: Node3D) -> bool:
	var offset: Vector3i = second.position_fp - first.position_fp
	var reach := PLAYER_RADIUS * 2
	var distance_squared := offset.x * offset.x + offset.z * offset.z
	if distance_squared >= reach * reach or absi(offset.y) >= PLAYER_HEIGHT:
		return false

	var direction := Vector2i(offset.x, offset.z)
	var distance := integer_sqrt(distance_squared)
	if distance == 0:
		direction = Vector2i(1, 0)
		distance = 1

	var push := direction * (reach - distance) / distance
	var half := push / 2
	first.position_fp -= Vector3i(half.x, 0, half.y)
	second.position_fp += Vector3i(push.x - half.x, 0, push.y - half.y)

	var first_velocity: Vector3i = first.velocity
	first.velocity = Vector3i(second.velocity.x, first.velocity.y, second.velocity.z)
	second.velocity = Vector3i(first_velocity.x, second.velocity.y, first_velocity.z)
	return true
