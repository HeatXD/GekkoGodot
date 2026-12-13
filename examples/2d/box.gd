extends Node2D

var size := Vector2.ONE
var color := Color.WHITE


func _draw() -> void:
	draw_rect(Rect2(-size, size * 2), color)
