extends GekkoArea2D

var entered := 0
var exited := 0


func _ready() -> void:
	body_entered.connect(func(_body: Node) -> void: entered += 1)
	body_exited.connect(func(_body: Node) -> void: exited += 1)
