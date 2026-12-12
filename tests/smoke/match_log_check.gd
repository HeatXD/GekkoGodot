extends SceneTree

const MatchLogs := preload("res://addons/gekkonet/editor/match_logs.gd")


func _initialize() -> void:
	var matches := MatchLogs.list_matches()
	var logs := MatchLogs.new()
	logs.load_match(matches[0].path)

	var tick := logs.first_mismatch()
	var differing := PackedStringArray()
	for row in logs.rows_at(tick):
		if row.differs:
			differing.append("/".join(row.path))

	print("match log peers=%d ticks=%d first_desync=%d differing=%s" % [logs.peers.size(), logs.ticks.size(), tick, differing])
	var found := tick >= 0 and Array(differing).any(func(path: String) -> bool: return path.begins_with("Nodes/Mover1/"))
	quit(0 if logs.peers.size() == 2 and found else 1)
