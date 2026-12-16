extends GekkoBody3D

const MASK := 1 | 2 | 4
const LENGTH := 16 * GekkoFx.ONE
const ZAP := 7 * GekkoFx.ONE
const LIFT := 4 * GekkoFx.ONE

var reach := LENGTH

@onready var beam: MeshInstance3D = $Beam


func _gekko_tick(_input: GekkoInput) -> void:
	var from := fixed_position
	var hit := get_physics_world().raycast(from, from - Vector3i(LENGTH, 0, 0), MASK, self)
	reach = LENGTH if hit.is_empty() else from.x - hit.point.x
	if not hit.is_empty() and hit.body.is_in_group(&"players"):
		hit.body.knock(Vector3i(0, 0, GekkoFx.ONE), ZAP, LIFT)


func _process(_delta: float) -> void:
	var length := GekkoFx.to_float(reach)
	beam.scale.x = length
	beam.position.x = -length / 2
