extends SceneTree

const Match := preload("res://match.gd")
const Bullet := preload("res://bullet.tscn")
const Effect := preload("res://effect.tscn")
const TICKS := 600

var game: Node
var spawner := GekkoSpawner.new()
var timer := GekkoTimer.new()
var timeouts := 0
var effects := 0
var sounds := 0
var sound := AudioStreamWAV.new()


func _initialize() -> void:
	game = Match.new()
	spawner.name = "Spawner"
	timer.name = "Timer"
	timer.wait_ticks = 5
	timer.autostart = true
	timer.timeout.connect(_on_timeout)
	game.add_child(spawner)
	game.add_child(timer)
	root.add_child(game)
	game.session.start()


func _on_timeout() -> void:
	spawner.spawn(Bullet, {"velocity": Gekko.randi_range(-3, 3)})
	if not Gekko.is_resimulating():
		timeouts += 1
	if Gekko.spawn_effect(Effect, game):
		effects += 1
	if Gekko.play_sound(sound, Vector2.ZERO):
		sounds += 1


func _physics_process(_delta: float) -> bool:
	if Gekko.tick < TICKS:
		return false

	print("helpers tick=%d desyncs=%d spawns=%d timeouts=%d effects=%d sounds=%d" % [Gekko.tick, game.desyncs, spawner.spawn_count, timeouts, effects, sounds])
	var ok: bool = game.desyncs == 0 and timeouts > 100 and effects == timeouts and sounds == timeouts and spawner.spawn_count == spawner.get_child_count() and spawner.spawn_count > 0
	quit(0 if ok else 1)
	return true
