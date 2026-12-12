extends Node2D

const PaddleScene := preload("res://paddle.tscn")

const SCALE := 1000
const SIZE := 600
const LIMIT := SIZE * SCALE
const MAX_PLAYERS := 4
const COLORS: Array[Color] = [Color(1, 0, 0), Color(0, 1, 0), Color8(71, 167, 199), Color(1, 0, 1)]

@onready var paddles: Node2D = $Paddles


func spawn_players(count: int) -> void:
	for index in count:
		var paddle: Node2D = PaddleScene.instantiate()
		paddle.name = "Paddle%d" % (index + 1)
		paddle.index = index
		paddle.color = COLORS[index]
		paddle.get_node("GekkoSync").player = index
		paddles.add_child(paddle)
