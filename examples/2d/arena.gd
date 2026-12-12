extends Node2D

const PlayerScene := preload("res://player.tscn")

const SUBPIXELS := 16
const PLAYER_SIZE := 32
const FLOOR_Y := 420 * SUBPIXELS
const FLOOR_LEFT := 120 * SUBPIXELS
const FLOOR_RIGHT := 840 * SUBPIXELS
const FALL_LIMIT := 640 * SUBPIXELS
const DROP_HEIGHT := 160
const RESPAWN_SPREAD := 40
const COLORS: Array[Color] = [
	Color("e05a5a"), Color("5a8ee0"), Color("5ac46b"), Color("e0c45a"),
	Color("b05ae0"), Color("5ad4d4"), Color("e08a3c"), Color("e8e8e8"),
]

var scores := PackedInt32Array()
var last_hit_by := PackedInt32Array()
var players: Array[Node2D] = []


func spawn_players(count: int) -> void:
	scores.resize(count)
	scores.fill(0)
	last_hit_by.resize(count)
	last_hit_by.fill(-1)

	var floor_width := (FLOOR_RIGHT - FLOOR_LEFT) / SUBPIXELS
	for index in count:
		var player: Node2D = PlayerScene.instantiate()
		player.name = "Player%d" % (index + 1)
		player.color = COLORS[index]
		player.spawn = Vector2i(
			FLOOR_LEFT / SUBPIXELS + floor_width * (index + 1) / (count + 1),
			FLOOR_Y / SUBPIXELS - DROP_HEIGHT)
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
		if players[index].position_fp.y <= FALL_LIMIT:
			continue
		if last_hit_by[index] >= 0:
			scores[last_hit_by[index]] += 1
		last_hit_by[index] = -1
		players[index].respawn(Gekko.randi_range(-RESPAWN_SPREAD, RESPAWN_SPREAD))


func bump(first: Node2D, second: Node2D) -> bool:
	var width := PLAYER_SIZE * SUBPIXELS
	var distance: Vector2i = second.position_fp - first.position_fp
	if absi(distance.x) >= width or absi(distance.y) >= width:
		return false

	var direction := 1 if distance.x >= 0 else -1
	var overlap := width - absi(distance.x)
	first.position_fp.x -= direction * (overlap / 2)
	second.position_fp.x += direction * (overlap - overlap / 2)

	var first_speed: int = first.velocity.x
	first.velocity.x = second.velocity.x
	second.velocity.x = first_speed
	return true


func _draw() -> void:
	var left := float(FLOOR_LEFT) / SUBPIXELS
	var right := float(FLOOR_RIGHT) / SUBPIXELS
	var top := float(FLOOR_Y) / SUBPIXELS
	draw_rect(Rect2(left, top, right - left, 24), Color(0.35, 0.38, 0.45))
