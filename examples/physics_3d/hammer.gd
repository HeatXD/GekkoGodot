extends GekkoBody3D

const PIVOT := Vector3i(2560, 640, 512)
const RADIUS := 2560
const DEGREES_PER_TICK := 2
const KNOCK := 9 * GekkoFx.ONE
const LIFT := 5 * GekkoFx.ONE

var speed := GekkoFx.parse("5.236")

@onready var arm: MeshInstance3D = $Arm


func _gekko_tick(_input: GekkoInput) -> void:
	var angle: int = Gekko.tick * DEGREES_PER_TICK % 360 * GekkoFx.ONE
	var cosine := GekkoFx.cos(angle)
	var sine := GekkoFx.sin(angle)
	fixed_position = PIVOT + Vector3i(GekkoFx.mul(cosine, RADIUS), 0, GekkoFx.mul(sine, RADIUS))
	velocity = Vector3i(GekkoFx.mul(-sine, speed), 0, GekkoFx.mul(cosine, speed))


func _on_danger_body_entered(body: Node) -> void:
	if body.is_in_group(&"players"):
		body.knock(body.fixed_position - fixed_position, KNOCK, LIFT)


func _process(_delta: float) -> void:
	var pivot: Vector3 = GekkoFx.to_vector(PIVOT)
	var head: Vector3 = $Visual.global_position
	arm.scale.z = pivot.distance_to(head)
	arm.look_at_from_position((pivot + head) / 2, head, Vector3.UP)
