extends Node3D

@onready var session: GekkoSession = $Session
@onready var arena: Node3D = $Arena
@onready var lobby: Node = $Lobby
@onready var menu: Control = $Hud/Menu
@onready var player_count: SpinBox = $Hud/Menu/PlayerCount
@onready var address: LineEdit = $Hud/Menu/Address
@onready var status: Label = $Hud/Status
@onready var scoreboard: Label = $Hud/Scoreboard
@onready var stats: Label = $Hud/Stats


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
	arena.spawn_players(session.num_players)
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
	var scores := PackedStringArray()
	for index in arena.scores.size():
		scores.append("P%d %d" % [index + 1, arena.scores[index]])
	scoreboard.text = "   ".join(scores)

	if not session.is_running():
		stats.text = ""
		return

	var info := session.get_stats()
	var lines := PackedStringArray(["tick %d" % info.tick])
	if info.has("rollback"):
		lines.append("rollbacks %d (avg %.1f)" % [info.rollback.count, info.rollback.avg])
	for handle in info.get("peers", {}):
		lines.append("P%d ping %d ms" % [handle + 1, info.peers[handle].ping])
	stats.text = "\n".join(lines)
