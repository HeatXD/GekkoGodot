extends Node2D

const Arena := preload("res://arena.gd")

const ACCELERATION := 10
const FRICTION := 6
const MAX_SPEED := 80
const GRAVITY := 12
const MAX_FALL_SPEED := 240
const JUMP_SPEED := -260

@export var color := Color.WHITE
@export var spawn := Vector2i.ZERO

var position_fp := Vector2i.ZERO
var velocity := Vector2i.ZERO
var on_floor := false


func _ready() -> void:
	respawn()


func respawn(offset := 0) -> void:
	position_fp = (spawn + Vector2i(offset, 0)) * Arena.SUBPIXELS
	velocity = Vector2i.ZERO
	on_floor = false
	position = Vector2(spawn + Vector2i(offset, 0))


func _gekko_tick(input: GekkoInput) -> void:
	var move := input.get_axis(&"move_x")
	if move != 0:
		velocity.x = clampi(velocity.x + move * ACCELERATION, -MAX_SPEED, MAX_SPEED)
	else:
		velocity.x -= signi(velocity.x) * mini(absi(velocity.x), FRICTION)

	if on_floor and input.is_just_pressed(&"jump"):
		velocity.y = JUMP_SPEED

	velocity.y = mini(velocity.y + GRAVITY, MAX_FALL_SPEED)
	var previous_y := position_fp.y
	position_fp += velocity
	on_floor = false

	var above_floor := position_fp.x >= Arena.FLOOR_LEFT and position_fp.x <= Arena.FLOOR_RIGHT
	if above_floor and previous_y <= Arena.FLOOR_Y and position_fp.y >= Arena.FLOOR_Y:
		position_fp.y = Arena.FLOOR_Y
		velocity.y = 0
		on_floor = true

	position = Vector2(position_fp) / Arena.SUBPIXELS


func _draw() -> void:
	var size := Arena.PLAYER_SIZE
	draw_rect(Rect2(-size / 2, -size, size, size), color)
