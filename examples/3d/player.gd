extends Node3D

const Arena := preload("res://arena.gd")

const ACCELERATION := 12
const FRICTION := 8
const MAX_SPEED := 120
const GRAVITY := 10
const MAX_FALL_SPEED := 400
const JUMP_SPEED := 220

@export var color := Color.WHITE
@export var spawn := Vector3i.ZERO

var position_fp := Vector3i.ZERO
var velocity := Vector3i.ZERO
var on_floor := false


func _ready() -> void:
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	$Body.material_override = material
	respawn()


func respawn(offset := 0) -> void:
	position_fp = spawn + Vector3i(offset, 0, 0)
	velocity = Vector3i.ZERO
	on_floor = false
	position = Vector3(position_fp) / Arena.SUBUNITS
	Gekko.teleport(self)


func _gekko_tick(input: GekkoInput) -> void:
	velocity.x = steer(velocity.x, input.get_axis(&"move_x"))
	velocity.z = steer(velocity.z, input.get_axis(&"move_z"))

	if on_floor and input.is_just_pressed(&"jump"):
		velocity.y = JUMP_SPEED

	velocity.y = maxi(velocity.y - GRAVITY, -MAX_FALL_SPEED)
	var previous_y := position_fp.y
	position_fp += velocity
	on_floor = false

	if Arena.is_over_platform(position_fp) and previous_y >= 0 and position_fp.y <= 0:
		position_fp.y = 0
		velocity.y = 0
		on_floor = true

	position = Vector3(position_fp) / Arena.SUBUNITS


func steer(speed: int, direction: int) -> int:
	if direction != 0:
		return clampi(speed + direction * ACCELERATION, -MAX_SPEED, MAX_SPEED)
	return speed - signi(speed) * mini(absi(speed), FRICTION)
