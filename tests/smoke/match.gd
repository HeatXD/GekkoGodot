extends Node

const Mover := preload("res://mover.gd")
const ScriptedInput := preload("res://scripted_input.gd")

var session := GekkoSession.new()
var movers: Array[Node2D] = []
var desyncs := 0


func _init(input_pattern := 0, synced := PackedStringArray(["velocity", "cell"]), players := 2) -> void:
	session.num_players = players
	session.input_schema = ScriptedInput.new(input_pattern)
	session.desync_detected.connect(func(_report: Dictionary) -> void: desyncs += 1)
	add_child(session)

	for player in session.num_players:
		var mover := Mover.new()
		mover.name = "Mover%d" % player
		var sync := GekkoSync.new()
		sync.name = "Sync"
		sync.properties = synced
		sync.player = player
		mover.add_child(sync)
		add_child(mover)
		movers.append(mover)


func fingerprint() -> String:
	var cells := []
	for mover in movers:
		cells.append(mover.cell)
	return str(cells)
