extends Node2D

const Field := preload("res://field.gd")
const Ball := preload("res://ball.gd")


func _process(_delta: float) -> void:
	queue_redraw()


func _draw() -> void:
	var ball: Node2D = get_parent()
	var field: Node2D = ball.get_parent()
	var size := Vector2(Ball.EXTENTS) / Field.SCALE
	for age in Ball.TRAIL_LENGTH:
		var past: Vector2i = ball.trail[(Gekko.tick - age + Ball.TRAIL_LENGTH) % Ball.TRAIL_LENGTH]
		var alpha := float(Ball.TRAIL_LENGTH - age) / Ball.TRAIL_LENGTH
		var center := to_local(field.to_global(Vector2(past) / Field.SCALE))
		draw_rect(Rect2(center - size, size * 2), Color(1, 1, 1, alpha))
	draw_rect(Rect2(-size, size * 2), Color.WHITE)
