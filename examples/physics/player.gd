extends GekkoCharacter2D

const SPEED := 240 * GekkoFx.ONE
const JUMP := 560 * GekkoFx.ONE
const PUSH := 150 * GekkoFx.ONE
const COLORS := [Color("4fc3f7"), Color("ff8a65")]

var fall := GekkoFx.ratio(1500, 60)
var index := 0


func _ready() -> void:
	$Visual.color = COLORS[index % COLORS.size()]


func _gekko_tick(input: GekkoInput) -> void:
	var motion := velocity
	motion.x = input.get_axis(&"move_x") * SPEED
	motion.y += fall
	if input.is_pressed(&"up") and is_on_floor():
		motion.y = -JUMP
	velocity = motion
	move()

	for hit in get_hits():
		var crate := hit.body as GekkoBody2D
		if crate and crate.is_in_group(&"crates") and hit.normal.y == 0:
			crate.velocity = Vector2i(-signi(hit.normal.x) * PUSH, crate.velocity.y)
