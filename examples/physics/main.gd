extends Node2D

@onready var session: GekkoSession = $Session
@onready var stage: GekkoPhysicsWorld2D = $Stage
@onready var goal: GekkoArea2D = $Stage/Goal
@onready var lobby: Node = $Lobby
@onready var menu: Control = $Hud/Menu
@onready var player_count: SpinBox = $Hud/Menu/PlayerCount
@onready var address: LineEdit = $Hud/Menu/Address
@onready var status: Label = $Hud/Status
@onready var score: Label = $Hud/Score


func _ready() -> void:
	multiplayer.connection_failed.connect(func() -> void: status.text = "Could not connect.")


func _on_local_pressed() -> void:
	session.num_players = int(player_count.value)
	session.start()


func _on_host_pressed() -> void:
	session.num_players = int(player_count.value)
	if lobby.host(session.num_players) != OK:
		status.text = "Could not open port %d." % lobby.LOBBY_PORT
		return
	menu.hide()


func _on_join_pressed() -> void:
	if lobby.join(address.text) != OK:
		status.text = "Invalid address."
		return
	menu.hide()


func _on_lobby_status_changed(text: String) -> void:
	status.text = text


func _on_mesh_ready(players: PackedInt32Array) -> void:
	if multiplayer.get_unique_id() == players[0]:
		session.start_online(players)


func _on_session_starting() -> void:
	stage.spawn_players(session.num_players)
	menu.hide()
	status.text = ""


func _on_session_stopped(reason: String) -> void:
	status.text = "Session stopped: %s" % reason


func _on_player_disconnected(handle: int) -> void:
	status.text = "Player %d disconnected." % (handle + 1)


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed(&"ui_cancel"):
		multiplayer.multiplayer_peer = null
		get_tree().reload_current_scene()


func _process(_delta: float) -> void:
	score.text = "Crates in the goal: %d" % goal.crates
