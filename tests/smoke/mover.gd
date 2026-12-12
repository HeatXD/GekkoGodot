extends Node2D

var velocity := Vector2i.ZERO
var cell := Vector2i.ZERO
var drift := Vector2i.ZERO


func _gekko_tick(input: GekkoInput) -> void:
	velocity += Vector2i(input.get_axis(&"move_x"), input.get_axis(&"move_y")) + drift
	velocity = velocity.clamp(Vector2i(-8, -8), Vector2i(8, 8))
	if input.is_just_pressed(&"jump"):
		velocity.x = Gekko.randi_range(-3, 3)
	cell += velocity
	if absi(cell.x) > 200:
		velocity.x = -signi(cell.x) * absi(velocity.x)
	position = Vector2(cell)
