extends GekkoPhysicsWorld2D

const PLAYER := preload("res://player.tscn")


func spawn_players(count: int) -> void:
	for index in count:
		var player := PLAYER.instantiate()
		player.name = "Player%d" % (index + 1)
		player.index = index
		player.get_node("GekkoSync").player = index
		player.position = Vector2(140 + index * 70, 440)
		add_child(player)
