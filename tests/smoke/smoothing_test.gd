extends SceneTree

const Match := preload("res://match.gd")
const JitteryMover := preload("res://jittery_mover.gd")
const TICKS := 600

var game: Node
var smoothings: Array[GekkoSmoothing] = []
var visuals: Array[Node2D] = []
var failures := 0
var blending_frames := 0


func _initialize() -> void:
	game = Match.new()
	for mover in game.movers:
		mover.set_script(JitteryMover)
		mover.get_node("Sync").ignored = PackedStringArray(["position"])
		var visual := Node2D.new()
		visual.name = "Visual"
		visual.position = Vector2(3, 4)
		mover.add_child(visual)
		var smoothing := GekkoSmoothing.new()
		smoothing.visual = NodePath("../Visual")
		smoothing.blend_ticks = 4
		smoothing.snap_distance = 16.0
		smoothing.interpolate = false
		mover.add_child(smoothing)
		smoothings.append(smoothing)
		visuals.append(visual)
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	for i in game.movers.size():
		var mover: Node2D = game.movers[i]
		var offset := smoothings[i].get_offset()
		if mover.position != Vector2(mover.cell):
			print("simulated position changed at tick %d: %s vs %s" % [Gekko.tick, mover.position, mover.cell])
			failures += 1
		if visuals[i].position != Vector2(3, 4) + Vector2(offset.x, offset.y):
			print("visual not offset at tick %d" % Gekko.tick)
			failures += 1
		if not smoothings[i].is_blending() and not offset.is_zero_approx():
			print("offset left after blending at tick %d" % Gekko.tick)
			failures += 1
		if smoothings[i].is_blending():
			blending_frames += 1

	if Gekko.tick < TICKS:
		return false

	print("smoothing tick=%d desyncs=%d blending_frames=%d failures=%d cells=%s" % [Gekko.tick, game.desyncs, blending_frames, failures, game.fingerprint()])
	quit(0 if game.desyncs == 0 and failures == 0 and blending_frames > 0 else 1)
	return true
