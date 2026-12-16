extends SceneTree

const TIMEOUT_MSEC := 60000

var main: Node
var role := "local"
var ticks := 900
var desyncs := 0
var lagged := false
var player_actions: Array[StringName] = []


func _initialize() -> void:
	var args := OS.get_cmdline_user_args()
	role = args[0]
	var players := int(args[1])
	ticks = int(args[2])
	if args.size() > 3:
		lagged = true
		ProjectSettings.set_setting("gekko/debug/simulated_latency_ms", int(args[3]))
		ProjectSettings.set_setting("gekko/debug/simulated_jitter_ms", 20)
		ProjectSettings.set_setting("gekko/debug/simulated_packet_loss", 5)

	for action in InputMap.get_actions():
		if String(action).begins_with("p") and String(action)[1].is_valid_int():
			player_actions.append(action)

	main = load("res://main.tscn").instantiate()
	root.add_child(main)
	start.call_deferred(players)


func start(players: int) -> void:
	main.player_count.value = players
	main.session.desync_detected.connect(func(_report: Dictionary) -> void: desyncs += 1)
	main.session.ticked.connect(finish_at)
	match role:
		"local":
			main._on_local_pressed()
		"host":
			main._on_host_pressed()
		_:
			main._on_join_pressed()


func _physics_process(_delta: float) -> bool:
	var tick: int = main.session.get_tick()
	press_inputs(tick)

	if Time.get_ticks_msec() > TIMEOUT_MSEC:
		print("%s timed out at tick %d: %s" % [role, tick, main.status.text])
		quit(2)
		return true

	return false


func finish_at(tick: int) -> void:
	if tick != ticks:
		return

	print("%s tick=%d desyncs=%d" % [role, tick, desyncs])
	print("fingerprint=%d" % fingerprint())
	quit(1 if desyncs > 0 else 0)


func press_inputs(tick: int) -> void:
	var seed := role.hash()
	for index in player_actions.size():
		var action := player_actions[index]
		if lagged and tick > ticks - 120:
			Input.action_release(action)
		elif (tick / 12 * 31 + index * 7 + seed) % 3 == 0:
			Input.action_press(action)
		else:
			Input.action_release(action)


func fingerprint() -> int:
	var values := []
	for sync in root.find_children("*", "GekkoSync", true, false):
		for property in sync.properties:
			values.append(sync.get_parent().get(property))
	return str(values).hash()
