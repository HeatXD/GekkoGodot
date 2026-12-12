extends "res://mover.gd"

var combo := 0
var label_frame := 0


func _gekko_tick(input: GekkoInput) -> void:
	super(input)
	combo += 1
	label_frame = cell.x
