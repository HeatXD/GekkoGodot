extends Node2D

const Field := preload("res://field.gd")

const SPEED := 4000
const SIDE_EXTENTS := Vector2i(15, 60) * Field.SCALE
const END_EXTENTS := Vector2i(60, 15) * Field.SCALE

var index := 0
var color := Color.WHITE
var extents := SIDE_EXTENTS

var position_fp := Vector2i.ZERO
var velocity := Vector2i.ZERO
var hitstop := 0


func _ready() -> void:
	var middle := Field.LIMIT / 2
	if guards_side():
		position_fp = Vector2i(Field.LIMIT * index, middle)
	else:
		extents = END_EXTENTS
		position_fp = Vector2i(middle, Field.LIMIT * (index - 2))
	position = Vector2(position_fp) / Field.SCALE
	$Visual.size = Vector2(extents) / Field.SCALE
	$Visual.color = color


func guards_side() -> bool:
	return index <= 1


func _gekko_tick(input: GekkoInput) -> void:
	if guards_side():
		velocity.y = direction(input, &"up", &"down")
	else:
		velocity.x = direction(input, &"left", &"right")

	if hitstop > 0:
		hitstop -= 1
	else:
		position_fp += velocity

	var before := position_fp
	if guards_side():
		position_fp.y = wrap_around(position_fp.y)
	else:
		position_fp.x = wrap_around(position_fp.x)
	if position_fp != before:
		Gekko.teleport(self)

	position = Vector2(position_fp) / Field.SCALE


func direction(input: GekkoInput, back: StringName, forward: StringName) -> int:
	if input.is_pressed(back):
		return -SPEED
	if input.is_pressed(forward):
		return SPEED
	return 0


func wrap_around(value: int) -> int:
	if value < 0:
		return Field.LIMIT
	if value > Field.LIMIT:
		return 0
	return value

