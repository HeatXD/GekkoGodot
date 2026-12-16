extends GekkoCharacter3D

const SPEED := 5 * GekkoFx.ONE
const JUMP := 7 * GekkoFx.ONE
const PUSH := 4 * GekkoFx.ONE
const SHOVE := 6 * GekkoFx.ONE
const TICK_RATE := 60
const FALL_LIMIT := -6 * GekkoFx.ONE
const SHADOW_MASK := 1 | 4
const SHADOW_DEPTH := 20 * GekkoFx.ONE

var fall := GekkoFx.ratio(20, TICK_RATE)
var grip := GekkoFx.ratio(40, TICK_RATE)
var air_grip := GekkoFx.ratio(10, TICK_RATE)
var index := 0
var color := Color.WHITE
var spawn := Vector3i.ZERO

@onready var model: Node3D = $Visual/Model
@onready var shadow: MeshInstance3D = $Shadow


func _ready() -> void:
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	$Visual/Model/Body.material_override = material
	$Visual/Model/Nose.material_override = material


func _gekko_tick(input: GekkoInput) -> void:
	if fixed_position.y < FALL_LIMIT:
		respawn()
		return

	var change := grip if is_on_floor() else air_grip
	var motion := velocity
	motion.x = clampi(input.get_axis(&"move_x") * SPEED, motion.x - change, motion.x + change)
	motion.z = clampi(input.get_axis(&"move_z") * SPEED, motion.z - change, motion.z + change)
	motion.y -= fall
	if input.is_just_pressed(&"jump") and is_on_floor():
		motion.y = JUMP
	velocity = motion
	move()

	var carried := Vector3i.ZERO
	for hit in get_hits():
		var body := hit.body as GekkoBody3D
		var normal: Vector3i = hit.normal
		if body == null:
			continue
		if body.type == GekkoBody3D.KINEMATIC and normal.y > GekkoFx.ONE / 2:
			carried = Vector3i(body.velocity.x, 0, body.velocity.z) / TICK_RATE
		elif absi(normal.y) < GekkoFx.ONE / 2 and body.is_in_group(&"props"):
			body.velocity = Vector3i(-normal.x * PUSH / GekkoFx.ONE, body.velocity.y, -normal.z * PUSH / GekkoFx.ONE)
			body.last_touch = index
			body.wake()
		elif absi(normal.y) < GekkoFx.ONE / 2 and body.is_in_group(&"players"):
			body.velocity = Vector3i(-normal.x * SHOVE / GekkoFx.ONE, body.velocity.y, -normal.z * SHOVE / GekkoFx.ONE)
	fixed_position += carried


func knock(away: Vector3i, strength: int, lift: int) -> void:
	var direction: Vector3i = GekkoFx.normalized(Vector3i(away.x, 0, away.z))
	if direction == Vector3i.ZERO:
		direction = Vector3i(GekkoFx.ONE, 0, 0)
	velocity = Vector3i(GekkoFx.mul(direction.x, strength), lift, GekkoFx.mul(direction.z, strength))


func respawn() -> void:
	fixed_position = spawn
	velocity = Vector3i.ZERO
	Gekko.teleport(self)


func _process(delta: float) -> void:
	var heading := Vector2(velocity.x, velocity.z)
	if heading.length() > GekkoFx.ONE:
		model.rotation.y = lerp_angle(model.rotation.y, atan2(-heading.x, -heading.y), minf(delta * 12.0, 1.0))

	var feet := fixed_position + Vector3i(0, GekkoFx.ONE / 4, 0)
	var hit := get_physics_world().raycast(feet, feet - Vector3i(0, SHADOW_DEPTH, 0), SHADOW_MASK, self)
	shadow.visible = not hit.is_empty()
	if shadow.visible:
		var visual: Vector3 = $Visual.global_position
		shadow.global_position = Vector3(visual.x, GekkoFx.to_float(hit.point.y) + 0.02, visual.z)
