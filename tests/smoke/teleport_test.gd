extends SceneTree

const ScriptedInput := preload("res://scripted_input.gd")
const Teleporter := preload("res://teleporter.gd")
const TICKS := 160

var session := GekkoSession.new()
var teleporter := Teleporter.new()
var smoothing := GekkoSmoothing.new()
var teleport_x := -1.0
var blending_before_teleport := false
var failures := 0


func _initialize() -> void:
	var game := Node.new()
	session.num_players = 1
	session.input_schema = ScriptedInput.new()
	game.add_child(session)

	var sync := GekkoSync.new()
	sync.properties = PackedStringArray(["x"])
	sync.ignored = PackedStringArray(["position"])
	teleporter.add_child(sync)
	var visual := Node3D.new()
	visual.name = "Visual"
	teleporter.add_child(visual)
	smoothing.visual = NodePath("../Visual")
	smoothing.blend_ticks = 8
	teleporter.add_child(smoothing)
	game.add_child(teleporter)

	root.add_child(game)
	session.start()


func _physics_process(_delta: float) -> bool:
	if Gekko.tick < TICKS:
		return false

	print("teleport tick=%d teleport_x=%.0f blending_before_teleport=%s failures=%d" % [Gekko.tick, teleport_x, blending_before_teleport, failures])
	quit(0 if failures == 0 and blending_before_teleport and teleport_x > 0 else 1)
	return true


func _process(_delta: float) -> bool:
	var presented := teleporter.position.x
	if presented < Teleporter.TELEPORT_OFFSET:
		blending_before_teleport = smoothing.is_blending()
		return false

	if teleport_x < 0:
		teleport_x = presented
	var low := presented if presented == teleport_x else presented - 1.0

	if presented == teleport_x and (smoothing.is_blending() or not smoothing.get_offset().is_zero_approx()):
		print("smoothing still active after teleport")
		failures += 1

	var x := teleporter.get_global_transform_interpolated().origin.x
	if x < low - 0.001 or x > presented + 0.001:
		print("interpolated %.2f outside %.2f..%.2f" % [x, low, presented])
		failures += 1
	return false
