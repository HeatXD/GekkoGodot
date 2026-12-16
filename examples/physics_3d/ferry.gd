extends GekkoBody3D

const LEFT := -GekkoFx.ONE / 2
const RIGHT := 5 * GekkoFx.ONE


func _gekko_tick(_input: GekkoInput) -> void:
	if fixed_position.x >= RIGHT and velocity.x > 0 or fixed_position.x <= LEFT and velocity.x < 0:
		velocity = -velocity
