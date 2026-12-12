extends SceneTree

const Match := preload("res://match.gd")
const Token := preload("res://effect.tscn")
const TICKS := 300


class Director extends Node:
	var spawner: GekkoSpawner
	var resimulated := 0

	func _gekko_tick(_input: GekkoInput) -> void:
		if Gekko.is_resimulating():
			resimulated += 1
		if Gekko.tick % 4 == 1:
			spawner.spawn(Token)
		if Gekko.tick % 6 == 1 and spawner.get_child_count() > 0:
			spawner.despawn(spawner.get_child(0))


var game: Node
var spawner := GekkoSpawner.new()
var director := Director.new()
var failures := 0


func _initialize() -> void:
	game = Match.new()
	spawner.name = "Spawner"
	director.name = "Director"
	director.spawner = spawner
	var sync := GekkoSync.new()
	sync.ignored = PackedStringArray(["resimulated"])
	director.add_child(sync)
	game.add_child(spawner)
	game.add_child(director)
	root.add_child(game)
	game.session.start()


func expected_names(last_tick: int) -> Array[String]:
	var names: Array[String] = []
	var next_id := 0
	for tick in last_tick + 1:
		if tick % 4 == 1:
			names.append("Spawn%d" % next_id)
			next_id += 1
		if tick % 6 == 1 and not names.is_empty():
			names.pop_front()
	return names


func _physics_process(_delta: float) -> bool:
	var names: Array[String] = []
	for child in spawner.get_children():
		names.append(String(child.name))
	if names != expected_names(Gekko.tick) or names.size() != spawner.spawn_count:
		failures += 1
		print("tick %d: %s expected %s" % [Gekko.tick, names, expected_names(Gekko.tick)])

	if Gekko.tick < TICKS:
		return false

	print("spawn rollback tick=%d desyncs=%d resimulated=%d nodes=%d failures=%d" % [Gekko.tick, game.desyncs, director.resimulated, spawner.spawn_count, failures])
	quit(0 if failures == 0 and game.desyncs == 0 and director.resimulated > 0 else 1)
	return true
