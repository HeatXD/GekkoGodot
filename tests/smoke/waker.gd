extends Node

var ticks := 0
var sleepers: Array[Node] = []


func _gekko_tick(_input: GekkoInput) -> void:
	ticks += 1
	if ticks % 7 == 0:
		sleepers[(ticks / 7) % sleepers.size()].wake(3 + ticks % 4, ticks % 11)
