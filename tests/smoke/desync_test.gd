extends SceneTree

const Match := preload("res://match.gd")
const TICKS := 240

var game: Node
var report := {}


func _initialize() -> void:
	ProjectSettings.set_setting("gekko/debug/tick_log", true)
	game = Match.new()
	game.movers[1].get_child(0).properties = PackedStringArray(["velocity"])
	game.movers[1].get_child(0).ignored = PackedStringArray(["cell", "position"])
	game.session.desync_detected.connect(func(desync: Dictionary) -> void: report = desync)
	root.add_child(game)
	game.session.start()


func _physics_process(_delta: float) -> bool:
	if report.is_empty() and Gekko.tick < TICKS:
		return false

	var nodes: Array = report.get("nodes", [])
	var paths := nodes.map(func(node: Dictionary) -> String: return node.path)
	var properties: PackedStringArray = nodes[0].properties if nodes.size() == 1 else PackedStringArray()
	var written := FileAccess.get_file_as_string(report.get("file", "")).contains("Tick log")
	print("desync tick=%s nodes=%s properties=%s file=%s" % [report.get("tick"), paths, properties, report.get("file")])
	quit(0 if paths == ["Mover1"] and properties == PackedStringArray(["velocity"]) and written else 1)
	return true
