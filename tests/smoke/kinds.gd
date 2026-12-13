extends Node

var number := 0
var flag := false
var fraction := 0.0
var vector := Vector2.ZERO
var cell := Vector2i.ZERO
var cell_3d := Vector3i.ZERO
var label := ""
var history: Array = []
var counts := {}
var packed := PackedInt32Array()


func _gekko_tick(_input: GekkoInput) -> void:
	number += 3
	flag = not flag
	fraction += 0.25
	vector += Vector2(0.5, -1.0)
	cell += Vector2i(1, 2)
	cell_3d += Vector3i(1, 0, -1)
	label = "tick %d" % number
	history.append(number % 7)
	if history.size() > 5:
		history.pop_front()
	counts[number % 3] = counts.get(number % 3, 0) + 1
	packed.append(number)
	if packed.size() > 4:
		packed.remove_at(0)
