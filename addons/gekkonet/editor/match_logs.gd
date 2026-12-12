@tool
extends RefCounted

const LOG_DIRECTORY := "user://gekko/logs"
const LOG_EXTENSION := "gklog"
const SIMULATED_ROW := "Tick/simulated"

var directory := ""
var peers: Array[Dictionary] = []
var ticks: Array[int] = []
var mismatches: Array[int] = []
var desync_starts: Array[int] = []


static func list_matches(root := LOG_DIRECTORY) -> Array[Dictionary]:
	var matches: Array[Dictionary] = []
	for name in DirAccess.get_directories_at(root):
		var path := root.path_join(name)
		var labels := PackedStringArray()
		var modified := 0
		for file in DirAccess.get_files_at(path):
			if file.get_extension() == LOG_EXTENSION:
				labels.append(file.get_basename())
				modified = maxi(modified, FileAccess.get_modified_time(path.path_join(file)))
		if not labels.is_empty():
			matches.append({"path": path, "peers": labels, "modified": modified})
	matches.sort_custom(func(a: Dictionary, b: Dictionary) -> bool: return a.modified > b.modified)
	return matches


func load_match(path: String) -> void:
	directory = path
	peers.clear()
	for file in DirAccess.get_files_at(path):
		if file.get_extension() == LOG_EXTENSION:
			peers.append(read_peer(path.path_join(file)))
	peers.sort_custom(func(a: Dictionary, b: Dictionary) -> bool: return a.label < b.label)
	collect_ticks()


func read_peer(path: String) -> Dictionary:
	var peer := {"label": path.get_file().get_basename(), "header": {}, "ticks": {}, "events": {}}
	var file := FileAccess.open(path, FileAccess.READ)
	if file == null:
		return peer

	peer.header = file.get_var()
	while file.get_position() < file.get_length():
		var record = file.get_var()
		if not record is Dictionary:
			break
		if record.has("event"):
			peer.events.get_or_add(record.tick, []).append(record)
		else:
			peer.ticks[record.tick] = record
	return peer


func collect_ticks() -> void:
	var seen := {}
	for peer in peers:
		for tick in peer.ticks:
			seen[tick] = true
	ticks.assign(seen.keys())
	ticks.sort()

	mismatches.clear()
	desync_starts.clear()
	var previous := false
	for tick in ticks:
		var differ := checksums_differ(tick)
		if differ:
			mismatches.append(tick)
			if not previous:
				desync_starts.append(tick)
		previous = differ


func checksums_differ(tick: int) -> bool:
	var checksum = null
	for peer in peers:
		var record: Dictionary = peer.ticks.get(tick, {})
		if record.is_empty() or not record.get("confirmed", true):
			continue
		if checksum == null:
			checksum = record.checksum
		elif record.checksum != checksum:
			return true
	return false


func first_mismatch() -> int:
	return mismatches[0] if not mismatches.is_empty() else -1


func next_mismatch(tick: int, step: int) -> int:
	if step > 0:
		for mismatch in desync_starts:
			if mismatch > tick:
				return mismatch
	else:
		for index in range(desync_starts.size() - 1, -1, -1):
			if desync_starts[index] < tick:
				return desync_starts[index]
	return -1


func events_at(tick: int) -> Array[String]:
	var reporters := {}
	for peer in peers:
		for event in peer.events.get(tick, []):
			reporters.get_or_add(event.text, PackedStringArray()).append(peer.label)

	var lines: Array[String] = []
	for text in reporters:
		lines.append("%s (%s)" % [text, ", ".join(reporters[text])])
	return lines


func rows_at(tick: int) -> Array[Dictionary]:
	var order: Array[String] = []
	var columns: Array[Dictionary] = []
	for peer in peers:
		var values := flatten(peer.ticks.get(tick, {}))
		for key in values:
			if not key in order:
				order.append(key)
		columns.append(values)

	var rows: Array[Dictionary] = []
	for key in order:
		var values: Array[String] = []
		for column in columns:
			values.append(format_value(column[key]) if column.has(key) else "")
		rows.append({"path": key.split("/"), "values": values, "differs": key != SIMULATED_ROW and differs(values)})
	return rows


func flatten(record: Dictionary) -> Dictionary:
	var values := {}
	if record.is_empty():
		return values

	values[SIMULATED_ROW] = record.saves
	values["Tick/checksum"] = "%08x" % record.checksum
	values["Tick/random"] = record.random
	for handle in record.inputs.size():
		var input: Dictionary = record.inputs[handle]
		for action in input:
			values["Inputs/P%d/%s" % [handle + 1, action]] = input[action]
	for node in record.nodes:
		var properties: Dictionary = record.nodes[node]
		for property in properties:
			values["Nodes/%s/%s" % [node, property]] = properties[property]
	for section in ["states", "animations"]:
		for node in record[section]:
			values["%s/%s" % [section.capitalize(), node]] = record[section][node]
	return values


func differs(values: Array[String]) -> bool:
	for value in values:
		if value != values[0]:
			return true
	return false


func format_value(value: Variant) -> String:
	return value if value is String else var_to_str(value)
