extends GekkoCharacter2D

const SPEED := 180 * GekkoFx.ONE
const JUMP := 420 * GekkoFx.ONE
const PUSH := 90 * GekkoFx.ONE
var fall := GekkoFx.ratio(980, 60)


func _gekko_tick(input: GekkoInput) -> void:
	var motion := velocity
	motion.x = input.get_axis(&"move_x") * SPEED
	motion.y += fall
	if input.is_pressed(&"jump") and is_on_floor():
		motion.y = -JUMP
	velocity = motion
	move()
	for hit in get_hits():
		var crate := hit.body as GekkoBody2D
		if crate and crate.type == GekkoBody2D.DYNAMIC and hit.normal.y == 0:
			crate.velocity = Vector2i(-signi(hit.normal.x) * PUSH, crate.velocity.y)
