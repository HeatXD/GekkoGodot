extends "res://mover.gd"

const JITTER_EVERY := 60
const JITTER := Vector2(0, 5)


func _gekko_tick(input: GekkoInput) -> void:
	super(input)
	if Gekko.is_resimulating() and Gekko.tick % JITTER_EVERY == 0:
		position += JITTER
