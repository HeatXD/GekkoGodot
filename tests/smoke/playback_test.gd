extends SceneTree

const Match := preload("res://match.gd")
const Token := preload("res://effect.tscn")
const TICKS := 240
const JUMP := 100
const TIMEOUT_MSEC := 30000


class Director extends Node:
	var spawner: GekkoSpawner

	func _gekko_tick(_input: GekkoInput) -> void:
		if Gekko.tick % 4 == 1:
			spawner.spawn(Token)
		if Gekko.tick % 6 == 1 and spawner.get_child_count() > 0:
			spawner.despawn(spawner.get_child(0))


var game: Node
var spawner: GekkoSpawner
var replay_path := ""
var first_pass := {}
var phase := "record"
var last_tick := 0
var lowest_tick := 0
var checked := 0
var mismatches := 0
var finishes := 0
var stalls := 0
var resimulated_before_back := 0
var resimulated_back := 0
var expected_tick := 0
var stalls_before_pause := 0
var phase_started_msec := 0
var paused_at := 0
var half_ticks := 0
var seek_landed := 0


func _initialize() -> void:
	ProjectSettings.set_setting("gekko/debug/record_matches", true)
	game = make_match()
	game.session.replay_saved.connect(func(path: String) -> void: replay_path = path)
	game.session.ticked.connect(record_at)
	root.add_child(game)
	game.session.start()


func make_match() -> Node:
	var made := Match.new()
	made.session.max_state_bytes = 4096
	spawner = GekkoSpawner.new()
	spawner.name = "Spawner"
	var director := Director.new()
	director.name = "Director"
	director.spawner = spawner
	var sync := GekkoSync.new()
	sync.name = "Sync"
	director.add_child(sync)
	made.add_child(spawner)
	made.add_child(director)
	return made


func fingerprint() -> String:
	var names := []
	for child in spawner.get_children():
		names.append(String(child.name))
	return "%s %s" % [game.fingerprint(), names]


func record_at(tick: int) -> void:
	if tick != TICKS:
		return

	game.session.stop()
	game.queue_free()
	ProjectSettings.set_setting("gekko/debug/record_matches", false)
	start_replay.call_deferred()


func start_replay() -> void:
	game = make_match()
	game.session.rewind_limit = 1000
	game.session.rewind_interval = 7
	game.session.ticked.connect(replay_at)
	game.session.replay_finished.connect(on_finished)
	game.session.stalled.connect(func() -> void: stalls += 1)
	root.add_child(game)
	phase = "first"
	game.session.start_replay(replay_path)


func replay_at(tick: int) -> void:
	lowest_tick = mini(lowest_tick, tick)
	match phase:
		"first":
			first_pass[tick] = fingerprint()
		"jump", "forward":
			compare(tick)
			phase = "forward"
		"back":
			compare(tick)
			if tick != expected_tick:
				print("backwards showed %d, expected %d" % [tick, expected_tick])
				mismatches += 1
			expected_tick -= 1
			if tick == -1:
				start_pause()
		"half":
			compare(tick)
			half_ticks += 1
		"seek":
			compare(tick)
			seek_landed = tick
			phase = "done"


func compare(tick: int) -> void:
	if not first_pass.has(tick):
		return
	checked += 1
	if first_pass[tick] != fingerprint():
		mismatches += 1
		print("tick %d: %s first %s" % [tick, fingerprint(), first_pass[tick]])


func on_finished() -> void:
	finishes += 1
	match phase:
		"first":
			last_tick = Gekko.tick
			phase = "jump"
			game.session.seek(last_tick - JUMP)
		"forward":
			phase = "back"
			expected_tick = last_tick - 1
			resimulated_before_back = game.session.get_stats().resimulated_ticks
			game.session.playback_speed = -1.0


func start_pause() -> void:
	phase = "pause"
	resimulated_back = game.session.get_stats().resimulated_ticks - resimulated_before_back
	stalls_before_pause = stalls
	game.session.playback_speed = 0.0
	phase_started_msec = Time.get_ticks_msec()


func _physics_process(_delta: float) -> bool:
	var now := Time.get_ticks_msec()
	if now > TIMEOUT_MSEC:
		print("playback timed out at tick %d in %s" % [Gekko.tick, phase])
		quit(2)
		return true

	if phase == "pause" and now - phase_started_msec > 500:
		paused_at = Gekko.tick
		phase = "half"
		game.session.playback_speed = 0.5
		phase_started_msec = now
	elif phase == "half" and now - phase_started_msec > 1000:
		phase = "seek"
		game.session.playback_speed = 1.0
		game.session.seek(last_tick - 3)

	if phase != "done":
		return false

	var playback_range: Vector2i = game.session.get_playback_range()
	print("playback last=%d lowest=%d checked=%d mismatches=%d finishes=%d desyncs=%d resimulated=%d paused_at=%d half_ticks=%d seek=%d range=%s stalls=%d/%d" % [last_tick, lowest_tick, checked, mismatches, finishes, game.desyncs, resimulated_back, paused_at, half_ticks, seek_landed, playback_range, stalls_before_pause, stalls])
	var passed: bool = mismatches == 0 and game.desyncs == 0 and finishes == 2 and lowest_tick == -1 and resimulated_back < last_tick * 2
	passed = passed and paused_at == -1 and half_ticks >= 20 and half_ticks <= 40 and seek_landed == last_tick - 3
	passed = passed and stalls == stalls_before_pause and playback_range == Vector2i(-1, last_tick)
	quit(0 if passed and checked >= last_tick + JUMP else 1)
	return true
