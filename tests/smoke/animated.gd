extends Node2D

const TICK := 1.0 / 60.0

var player := GekkoAnimationPlayer.new()
var sync := GekkoSync.new()
var total := 0
var real_ticks := 0
var resimulated_ticks := 0
var hits: Array[int] = []
var hits_while_resimulating := 0
var first_animation: StringName
var switching := true


func _init(animation := &"slide", switch_animations := true) -> void:
	first_animation = animation
	switching = switch_animations
	var library := AnimationLibrary.new()
	library.add_animation(&"slide", make_slide())
	library.add_animation(&"bounce", make_bounce())
	library.add_animation(&"pulse", make_pulse())
	player.name = "Player"
	player.add_animation_library(&"", library)
	add_child(player)

	sync.properties = PackedStringArray(["total", "position"])
	sync.ignored = PackedStringArray(["resimulated_ticks"])
	add_child(sync)


func _ready() -> void:
	player.play(first_animation)


func _gekko_tick(_input: GekkoInput) -> void:
	if Gekko.is_resimulating():
		resimulated_ticks += 1
	else:
		real_ticks += 1

	total += int(position.x)
	if not switching:
		return

	if Gekko.tick % 45 == 0:
		player.play(&"bounce", -1, 0.5 + Gekko.randf())
		player.queue(&"slide")
	elif Gekko.tick % 70 == 0:
		player.speed_scale = 0.5 + Gekko.randi_range(0, 3) * 0.5


func hit() -> void:
	if Gekko.is_resimulating():
		hits_while_resimulating += 1
	hits.append(Gekko.tick)


func make_slide() -> Animation:
	var animation := Animation.new()
	animation.length = 1.3
	var track := animation.add_track(Animation.TYPE_VALUE)
	animation.track_set_path(track, NodePath(".:position:x"))
	animation.track_insert_key(track, 0.0, 0.0)
	animation.track_insert_key(track, 1.3, 400.0)
	return animation


func make_bounce() -> Animation:
	var animation := Animation.new()
	animation.length = 0.7
	var track := animation.add_track(Animation.TYPE_VALUE)
	animation.track_set_path(track, NodePath(".:position:x"))
	animation.track_insert_key(track, 0.0, 400.0)
	animation.track_insert_key(track, 0.35, -150.0)
	animation.track_insert_key(track, 0.7, 50.0)
	return animation


func make_pulse() -> Animation:
	var animation := Animation.new()
	animation.length = 1.0
	animation.loop_mode = Animation.LOOP_LINEAR
	var track := animation.add_track(Animation.TYPE_METHOD)
	animation.track_set_path(track, NodePath("."))
	for i in 60:
		animation.track_insert_key(track, (i + 0.5) * TICK, {"method": &"hit", "args": []})
	return animation
