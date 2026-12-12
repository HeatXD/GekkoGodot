extends Node2D

var velocity := 0
var cell := 0


func _gekko_spawn(data: Dictionary) -> void:
	velocity = data.velocity


func _gekko_tick(_input: GekkoInput) -> void:
	cell += velocity


func _on_life_timeout() -> void:
	get_parent().despawn(self)
