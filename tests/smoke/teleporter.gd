extends Node3D

const TELEPORT_TICK := 100
const JITTER_TICK := 98
const TELEPORT_OFFSET := 1000

var x := 0


func _gekko_tick(_input: GekkoInput) -> void:
	x += 1
	if Gekko.tick == TELEPORT_TICK:
		x += TELEPORT_OFFSET
		Gekko.reset_physics_interpolation(self)
	position = Vector3(x, 0, 0)
	if Gekko.is_resimulating() and Gekko.tick == JITTER_TICK:
		position.y = 2
