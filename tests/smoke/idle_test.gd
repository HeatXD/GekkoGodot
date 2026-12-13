extends SceneTree

const Sleeper := preload("res://sleeper.gd")
const Kinds := preload("res://kinds.gd")
const Waker := preload("res://waker.gd")
const ScriptedInput := preload("res://scripted_input.gd")
const TICKS := 600
const SLEEPERS := 24

var session := GekkoSession.new()
var sleepers: Array[Node] = []
var kinds: Node
var desyncs := 0


func _initialize() -> void:
	session.num_players = 1
	session.input_schema = ScriptedInput.new(0)
	session.desync_detected.connect(func(_report: Dictionary) -> void: desyncs += 1)
	root.add_child(session)

	for i in SLEEPERS:
		var sleeper := Sleeper.new()
		sleeper.name = "Sleeper%d" % i
		sleeper.sync = add_sync(sleeper, ["cell", "awake_ticks"])
		sleeper.awake_ticks = i % 5
		root.add_child(sleeper)
		sleepers.append(sleeper)

	var waker := Waker.new()
	waker.name = "Waker"
	waker.sleepers = sleepers
	add_sync(waker, ["ticks"])
	root.add_child(waker)

	kinds = Kinds.new()
	kinds.name = "Kinds"
	add_sync(kinds, ["number", "flag", "fraction", "vector", "cell", "cell_3d", "label", "history", "counts", "packed"])
	root.add_child(kinds)

	session.start()


func add_sync(node: Node, properties: Array) -> GekkoSync:
	var sync := GekkoSync.new()
	sync.name = "Sync"
	sync.properties = PackedStringArray(properties)
	node.add_child(sync)
	return sync


func _physics_process(_delta: float) -> bool:
	var tick := Gekko.tick
	if tick < TICKS:
		return false

	var cells := []
	var asleep := 0
	for sleeper in sleepers:
		cells.append(sleeper.cell)
		if not sleeper.sync.active:
			asleep += 1
	print("idle tick=%d desyncs=%d asleep=%d cells=%s kinds=%d" % [tick, desyncs, asleep, cells, kinds.number])
	quit(1 if desyncs > 0 else 0)
	return true
