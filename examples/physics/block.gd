@tool
extends Node2D

@export var size := Vector2.ONE:
	set(value):
		size = value
		queue_redraw()
@export var color := Color.WHITE:
	set(value):
		color = value
		queue_redraw()


func _draw() -> void:
	draw_rect(Rect2(-size, size * 2), color)
