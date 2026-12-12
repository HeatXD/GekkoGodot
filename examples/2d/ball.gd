extends Node2D

const Field := preload("res://field.gd")

const EXTENTS := Vector2i(10, 10) * Field.SCALE
const SERVE_VELOCITY := Vector2i(-1800, 0)
const MAX_HITSTOP := 14
const BOUNCES: Array[Vector2i] = [Vector2i(1200, 2000), Vector2i(1400, 1400), Vector2i(1600, 800), Vector2i(1800, 0)]
const TRAIL_LENGTH := 4

var position_fp := Vector2i.ZERO
var velocity := Vector2i.ZERO
var move_speed := 1
var hitstop := 0

var trail: Array[Vector2i] = []

@onready var paddles: Node2D = $"../Paddles"


func _ready() -> void:
	trail.resize(TRAIL_LENGTH)
	serve()


func serve() -> void:
	move_speed = 1
	position_fp = Vector2i(Field.LIMIT / 2, Field.LIMIT / 2)
	velocity = SERVE_VELOCITY
	position = Vector2(position_fp) / Field.SCALE


func _gekko_tick(_input: GekkoInput) -> void:
	trail[Gekko.tick % TRAIL_LENGTH] = position_fp

	if hitstop > 0:
		hitstop -= 1
	else:
		position_fp += velocity

	position_fp = position_fp.clamp(Vector2i(-1, -1), Vector2i(Field.LIMIT + 1, Field.LIMIT + 1))

	if hitstop == 0:
		for paddle in paddles.get_children():
			if overlaps(paddle):
				bounce_off(paddle)

	bounce_off_walls()
	position = Vector2(position_fp) / Field.SCALE
	queue_redraw()


func overlaps(paddle: Node2D) -> bool:
	var distance: Vector2i = (position_fp - paddle.position_fp).abs()
	var reach: Vector2i = EXTENTS + paddle.extents
	return distance.x <= reach.x and distance.y <= reach.y


func bounce_off(paddle: Node2D) -> void:
	move_speed = mini(move_speed + 1, 255)

	var axis := Vector2i.AXIS_X if paddle.guards_side() else Vector2i.AXIS_Y
	var cross := 1 - axis
	var paddle_half: int = paddle.extents[cross]
	var offset: int = position_fp[cross] - paddle.position_fp[cross]
	var segment := clampi((offset + paddle_half) / (paddle_half * 2 / 8), 0, 7)
	var bounce := BOUNCES[segment if segment < 4 else 7 - segment]
	var cross_sign := -1 if segment < 4 else 1
	var side_sign := 1 if position_fp[axis] - velocity[axis] > paddle.position_fp[axis] else -1

	velocity[axis] = side_sign * bounce.x * move_speed
	velocity[cross] = cross_sign * bounce.y * move_speed
	position_fp[axis] = paddle.position_fp[axis] + side_sign * (paddle.extents[axis] + EXTENTS[axis] + 2)

	hitstop = mini(move_speed, MAX_HITSTOP)
	paddle.hitstop = hitstop


func bounce_off_walls() -> void:
	var players := paddles.get_child_count()
	var scored := false

	for axis in [Vector2i.AXIS_X, Vector2i.AXIS_Y]:
		if position_fp[axis] >= 0 and position_fp[axis] <= Field.LIMIT:
			continue
		var guard: int = axis * 2 + (0 if position_fp[axis] < 0 else 1)
		if guard < players:
			scored = true
		else:
			velocity[axis] = -velocity[axis]
		position_fp[axis] = clampi(position_fp[axis], 0, Field.LIMIT)

	if scored:
		serve()


func _draw() -> void:
	var size := Vector2(EXTENTS) / Field.SCALE
	for age in TRAIL_LENGTH:
		var past := trail[(Gekko.tick - age + TRAIL_LENGTH) % TRAIL_LENGTH]
		var alpha := float(TRAIL_LENGTH - age) / TRAIL_LENGTH
		draw_rect(Rect2(Vector2(past) / Field.SCALE - position - size, size * 2), Color(1, 1, 1, alpha))
	draw_rect(Rect2(-size, size * 2), Color.WHITE)
