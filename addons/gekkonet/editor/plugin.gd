@tool
extends EditorPlugin

const MatchLogInspector := preload("match_log_inspector.gd")

var inspector: Control


func _enter_tree() -> void:
	inspector = MatchLogInspector.new()
	add_control_to_bottom_panel(inspector, "GekkoNet")


func _exit_tree() -> void:
	remove_control_from_bottom_panel(inspector)
	inspector.queue_free()
