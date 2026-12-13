extends SceneTree

const Sleeper := preload("res://sleeper.gd")
const ScriptedInput := preload("res://scripted_input.gd")
const TICKS := 120

var session := GekkoSession.new()
var sleeper: Node
var changed := false


func _initialize() -> void:
	session.num_players = 1
	session.input_schema = ScriptedInput.new(0)
	root.add_child(session)

	sleeper = Sleeper.new()
	sleeper.name = "Sleeper"
	var sync := GekkoSync.new()
	sync.name = "Sync"
	sync.properties = PackedStringArray(["cell", "awake_ticks"])
	sleeper.add_child(sync)
	sleeper.sync = sync
	root.add_child(sleeper)
	session.start()


func _physics_process(_delta: float) -> bool:
	if Gekko.tick >= 60 and not changed:
		sleeper.cell += 100
		changed = true
	if Gekko.tick < TICKS:
		return false

	quit(0)
	return true
