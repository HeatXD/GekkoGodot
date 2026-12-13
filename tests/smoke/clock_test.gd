extends SceneTree

const Match := preload("res://match.gd")
const TICKS_PER_SECOND := 30
const SECONDS := 2.0

var game: Node
var started_msec := 0
var started_tick := 0


func _initialize() -> void:
	Engine.time_scale = 0.5
	game = Match.new()
	game.session.ticks_per_second = TICKS_PER_SECOND
	root.add_child(game)
	game.session.start()


func _process(_delta: float) -> bool:
	if Gekko.tick < 10:
		return false
	if started_msec == 0:
		started_msec = Time.get_ticks_msec()
		started_tick = Gekko.tick
		return false

	var seconds := (Time.get_ticks_msec() - started_msec) / 1000.0
	if seconds < SECONDS:
		return false

	var rate := (Gekko.tick - started_tick) / seconds
	var fraction: float = game.session.get_tick_fraction()
	print("clock rate=%.1f fraction=%.2f desyncs=%d" % [rate, fraction, game.desyncs])
	var on_time := absf(rate - TICKS_PER_SECOND) < TICKS_PER_SECOND * 0.05
	quit(0 if on_time and fraction >= 0.0 and fraction <= 1.0 and game.desyncs == 0 else 1)
	return true
