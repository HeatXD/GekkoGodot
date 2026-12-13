extends Node2D

var cell := 0
var awake_ticks := 0
var sync: GekkoSync


func _gekko_tick(_input: GekkoInput) -> void:
	cell += 1
	awake_ticks -= 1
	if awake_ticks <= 0:
		sync.active = false


func wake(ticks: int, push: int) -> void:
	sync.active = true
	awake_ticks = ticks
	cell += push
