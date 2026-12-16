extends GekkoArea2D

var crates := 0


func _on_body_entered(body: Node) -> void:
	if body.is_in_group(&"crates"):
		crates += 1


func _on_body_exited(body: Node) -> void:
	if body.is_in_group(&"crates"):
		crates -= 1


func _process(_delta: float) -> void:
	$Visual.color = Color("ffd54f") if crates > 0 else Color("ffd54f", 0.3)
