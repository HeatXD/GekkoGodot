extends GekkoInputSchema

var samples := 0
var pattern := 0


func _init(input_pattern := 0) -> void:
	pattern = input_pattern
	buttons = [&"jump"]
	axes = [
		{"name": &"move_x", "negative": &"left", "positive": &"right", "bits": 2},
		{"name": &"move_y", "negative": &"up", "positive": &"down", "bits": 2},
	]


func _sample(local_index: int, _prefix: String) -> Dictionary:
	samples += 1
	var phase := samples / 7 + (local_index + pattern) * 3
	return {
		&"move_x": phase % 3 - 1,
		&"move_y": (phase / 3) % 3 - 1,
		&"jump": phase % 5 == 0,
	}
