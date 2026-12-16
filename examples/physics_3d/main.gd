extends Node3D

const MESH_VIEW := 1 | 4
const COLLISION_VIEW := 2 | 4
const SHAPE_LAYER := 2
const SOLID_FILL := 0.3
const SENSOR_FILL := 0.1
const SENSOR_OUTLINE := 0.5
const PART_SHADE := 0.1
const DISABLED_COLOR := Color("80848c", 0.3)
const TRIGGER_COLOR := Color("d98080")
const TOGGLED_COLOR := Color("6fc2c9")
const PLAYER_COLORS: Array[Color] = [Color("d98a8a"), Color("8aa9d9"), Color("8fc99a"), Color("d9c58a")]
const LAYER_COLORS := {
	1: Color("8f9bb3"),
	4: Color("e3cfb4"),
	8: Color("e6cf7a"),
	16: Color("a08fd9"),
	32: Color("d98c5f"),
}

var collision_view := false
var warmup_frames := 2
var shapes := {}
var shape_materials := {}

@onready var session: GekkoSession = $Session
@onready var arena: GekkoPhysicsWorld3D = $Arena
@onready var lobby: Node = $Lobby
@onready var menu: Control = $Hud/Menu
@onready var player_count: SpinBox = $Hud/Menu/PlayerCount
@onready var address: LineEdit = $Hud/Menu/Address
@onready var status: Label = $Hud/Status
@onready var scoreboard: Label = $Hud/Scoreboard
@onready var camera: Camera3D = $Camera


func _init() -> void:
	var tree: SceneTree = Engine.get_main_loop()
	tree.debug_collisions_hint = true
	tree.node_added.connect(_on_node_added)


func _on_node_added(node: Node) -> void:
	if node is MeshInstance3D and node.get_parent() is GekkoCollider3D:
		shapes[node] = null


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
	elif event.is_action_pressed(&"toggle_view"):
		collision_view = not collision_view


func _process(_delta: float) -> void:
	var scores := PackedStringArray()
	for index in arena.scores.size():
		scores.append("P%d %d" % [index + 1, arena.scores[index]])
	scoreboard.text = "   ".join(scores)

	if warmup_frames > 0:
		warmup_frames -= 1
		camera.cull_mask = MESH_VIEW | COLLISION_VIEW
	else:
		camera.cull_mask = COLLISION_VIEW if collision_view else MESH_VIEW

	for shape: Object in shapes.keys():
		if not is_instance_valid(shape):
			shapes.erase(shape)
			continue
		var disabled := is_disabled(shape.get_parent())
		if shapes[shape] != disabled or not shape.visible:
			shapes[shape] = disabled
			paint(shape, shape.get_parent(), disabled)


func is_disabled(collider: GekkoCollider3D) -> bool:
	var group := collider.get_parent() as GekkoColliderGroup3D
	return collider.disabled or group != null and group.disabled


func paint(shape: MeshInstance3D, collider: GekkoCollider3D, disabled: bool) -> void:
	var holder := collider.get_parent()
	var group := holder as GekkoColliderGroup3D
	var color := role_color(holder).lightened(collider.get_index() % 3 * PART_SHADE)
	var fill := SOLID_FILL
	var outline := 1.0
	shape.layers = SHAPE_LAYER
	shape.visible = true
	if disabled:
		color = DISABLED_COLOR
		fill = SENSOR_FILL
		outline = color.a
	elif group and group.trigger or holder is GekkoArea3D:
		fill = SENSOR_FILL
		outline = SENSOR_OUTLINE
	shape.set_surface_override_material(0, shape_material(Color(color.lightened(0.25), outline)))
	shape.set_surface_override_material(1, shape_material(Color(color, fill)))


func role_color(holder: Node) -> Color:
	if holder.is_in_group(&"players"):
		return PLAYER_COLORS[holder.index]
	if holder.is_in_group(&"toggled"):
		return TOGGLED_COLOR
	if holder is GekkoColliderGroup3D and holder.trigger:
		return TRIGGER_COLOR
	return LAYER_COLORS.get(holder.collision_layer, Color.WHITE)


func shape_material(color: Color) -> StandardMaterial3D:
	if not shape_materials.has(color):
		var material := StandardMaterial3D.new()
		material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		material.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		material.albedo_color = color
		shape_materials[color] = material
	return shape_materials[color]
