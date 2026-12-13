extends GekkoInputSchema

var samples := 0
var pattern := 0
var neutral_after := -1
var prefixes := {}


func _init(input_pattern := 0) -> void:
	pattern = input_pattern
	buttons = [&"jump"]
	axes = [
		{"name": &"move_x", "negative": &"left", "positive": &"right", "bits": 2},
		{"name": &"move_y", "negative": &"up", "positive": &"down", "bits": 2},
	]


func _sample(local_index: int, prefix: String) -> Dictionary:
	samples += 1
	prefixes[local_index] = prefix
	if neutral_after >= 0 and samples > neutral_after:
		return {}
	var phase := samples / 7 + (local_index + pattern) * 3
	return {
		&"move_x": phase % 3 - 1,
		&"move_y": (phase / 3) % 3 - 1,
		&"jump": phase % 5 == 0,
	}
