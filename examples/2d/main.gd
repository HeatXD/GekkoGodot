extends Node2D

const REPLAYS := "user://gekko/replays"
const CONTROLS := "Hold Backspace to rewind, Shift for slow motion, P to pause."

@onready var session: GekkoSession = $Session
@onready var field: Node2D = $Field
@onready var lobby: Node = $Lobby
@onready var menu: Control = $Hud/Menu
@onready var player_count: SpinBox = $Hud/Menu/PlayerCount
@onready var address: LineEdit = $Hud/Menu/Address
@onready var status: Label = $Hud/Status

var paused := false


func _ready() -> void:
	multiplayer.connection_failed.connect(func() -> void: status.text = "Could not connect.")


func _on_replay_pressed() -> void:
	var replays := DirAccess.get_files_at(REPLAYS) if DirAccess.dir_exists_absolute(REPLAYS) else PackedStringArray()
	if replays.is_empty():
		status.text = "No replays yet, play a match first."
		return
	session.start_replay(REPLAYS.path_join(replays[replays.size() - 1]))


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
	field.spawn_players(session.num_players)
	menu.hide()
	paused = false
	status.text = CONTROLS if session.get_mode() == GekkoSession.MODE_REPLAY else ""


func _process(_delta: float) -> void:
	if session.get_mode() != GekkoSession.MODE_REPLAY:
		return
	if Input.is_physical_key_pressed(KEY_BACKSPACE):
		session.playback_speed = -1.0
	elif paused:
		session.playback_speed = 0.0
	elif Input.is_physical_key_pressed(KEY_SHIFT):
		session.playback_speed = 0.25
	else:
		session.playback_speed = 1.0


func _on_replay_finished() -> void:
	status.text = "Replay finished. %s Esc leaves." % CONTROLS


func _on_session_stopped(reason: String) -> void:
	status.text = "Session stopped: %s" % reason


func _on_player_disconnected(handle: int) -> void:
	status.text = "Player %d disconnected." % (handle + 1)


func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo and event.physical_keycode == KEY_P:
		paused = not paused
	if event.is_action_pressed(&"ui_cancel"):
		multiplayer.multiplayer_peer = null
		get_tree().reload_current_scene()
