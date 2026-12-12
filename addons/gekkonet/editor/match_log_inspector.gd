@tool
extends VBoxContainer

const MatchLogs := preload("match_logs.gd")
const TimelineStrip := preload("timeline_strip.gd")
const DIFFERENT_BACKGROUND := Color(1.0, 0.35, 0.3, 0.18)
const DIFFERENT_TEXT := Color(1.0, 0.55, 0.5)
const DESYNCED_TEXT := Color(1.0, 0.55, 0.5, 0.55)
const MATCH_TEXT := Color(0.55, 0.9, 0.6)
const STATE_COLUMN_WIDTH := 240

var logs := MatchLogs.new()
var matches: Array[Dictionary] = []

var match_picker := OptionButton.new()
var summary := Label.new()
var only_differences := Button.new()
var timeline := TimelineStrip.new()
var tick_list := ItemList.new()
var state_tree := Tree.new()
var status := Label.new()
var empty := Label.new()
var body := HSplitContainer.new()
var folder_dialog := FileDialog.new()


func _ready() -> void:
	name = "GekkoNet"
	custom_minimum_size.y = 220
	add_theme_constant_override("separation", 2)
	build_toolbar()
	build_body()
	refresh_matches()


func icon(icon_name: String) -> Texture2D:
	return get_theme_icon(icon_name, &"EditorIcons")


func build_toolbar() -> void:
	var toolbar := HBoxContainer.new()
	toolbar.add_theme_constant_override("separation", 2)
	add_child(toolbar)

	match_picker.custom_minimum_size.x = 240
	match_picker.fit_to_longest_item = false
	match_picker.tooltip_text = "Recorded matches, newest first"
	match_picker.item_selected.connect(func(index: int) -> void: open_match(matches[index].path))
	toolbar.add_child(match_picker)

	toolbar.add_child(icon_button("Reload", "Reload match logs", refresh_matches))
	toolbar.add_child(icon_button("Folder", "Open a folder of match logs", folder_dialog.popup_file_dialog))
	toolbar.add_child(VSeparator.new())
	toolbar.add_child(icon_button("PagePrevious", "Previous desync", func() -> void: jump_mismatch(-1)))
	toolbar.add_child(icon_button("StatusError", "First desync", func() -> void: select_tick(logs.first_mismatch())))
	toolbar.add_child(icon_button("PageNext", "Next desync", func() -> void: jump_mismatch(1)))
	toolbar.add_child(VSeparator.new())

	only_differences.flat = true
	only_differences.toggle_mode = true
	only_differences.icon = icon("Search")
	only_differences.text = "Differences"
	only_differences.tooltip_text = "Only show values that differ between peers"
	only_differences.toggled.connect(func(_on: bool) -> void: show_tick(selected_tick()))
	toolbar.add_child(only_differences)

	summary.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	summary.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	summary.clip_text = true
	toolbar.add_child(summary)

	folder_dialog.file_mode = FileDialog.FILE_MODE_OPEN_DIR
	folder_dialog.access = FileDialog.ACCESS_FILESYSTEM
	folder_dialog.title = "Open a folder of GekkoNet match logs"
	folder_dialog.dir_selected.connect(open_match)
	add_child(folder_dialog)


func icon_button(icon_name: String, tooltip: String, pressed: Callable) -> Button:
	var button := Button.new()
	button.flat = true
	button.icon = icon(icon_name)
	button.tooltip_text = tooltip
	button.pressed.connect(pressed)
	return button


func build_body() -> void:
	timeline.tick_clicked.connect(select_tick)
	add_child(timeline)

	body.size_flags_vertical = Control.SIZE_EXPAND_FILL
	body.dragger_visibility = SplitContainer.DRAGGER_HIDDEN_COLLAPSED
	body.add_theme_constant_override("separation", 2)
	add_child(body)

	tick_list.custom_minimum_size.x = 96
	tick_list.same_column_width = true
	tick_list.add_theme_constant_override("v_separation", 0)
	tick_list.item_selected.connect(func(_index: int) -> void: show_tick(selected_tick()))
	body.add_child(tick_list)

	var details := VBoxContainer.new()
	details.add_theme_constant_override("separation", 2)
	body.add_child(details)

	state_tree.size_flags_vertical = Control.SIZE_EXPAND_FILL
	state_tree.hide_root = true
	state_tree.column_titles_visible = true
	state_tree.add_theme_constant_override("v_separation", 0)
	state_tree.add_theme_constant_override("item_margin", 12)
	details.add_child(state_tree)

	status.add_theme_color_override("font_color", DIFFERENT_TEXT)
	status.clip_text = true
	status.visible = false
	details.add_child(status)

	empty.text = "No match logs yet. Play a match in a debug build to record one."
	empty.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	empty.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	empty.size_flags_vertical = Control.SIZE_EXPAND_FILL
	empty.modulate = Color(1, 1, 1, 0.6)
	add_child(empty)


func refresh_matches() -> void:
	matches = MatchLogs.list_matches()
	match_picker.clear()
	for entry in matches:
		var time := Time.get_datetime_string_from_unix_time(entry.modified, true)
		match_picker.add_item("%s   %s" % [time, ", ".join(entry.peers)])

	var has_matches := not matches.is_empty()
	empty.visible = not has_matches
	body.visible = has_matches
	timeline.visible = has_matches
	summary.text = ""
	if has_matches:
		match_picker.select(0)
		open_match(matches[0].path)


func open_match(path: String) -> void:
	logs.load_match(path)

	tick_list.clear()
	for tick in logs.ticks:
		var start := tick in logs.desync_starts
		var index := tick_list.add_item(str(tick), icon("StatusError") if start else null)
		tick_list.set_item_metadata(index, tick)
		if start:
			tick_list.set_item_custom_fg_color(index, DIFFERENT_TEXT)
		elif tick in logs.mismatches:
			tick_list.set_item_custom_fg_color(index, DESYNCED_TEXT)
	timeline.show_ticks(logs.ticks, logs.mismatches, logs.desync_starts)

	state_tree.columns = logs.peers.size() + 1
	state_tree.set_column_title(0, "State")
	state_tree.set_column_expand(0, false)
	state_tree.set_column_custom_minimum_width(0, STATE_COLUMN_WIDTH)
	state_tree.set_column_title_alignment(0, HORIZONTAL_ALIGNMENT_LEFT)
	for column in logs.peers.size():
		state_tree.set_column_title(column + 1, logs.peers[column].label)
		state_tree.set_column_title_alignment(column + 1, HORIZONTAL_ALIGNMENT_LEFT)
		state_tree.set_column_clip_content(column + 1, true)

	var first := logs.first_mismatch()
	var counts := "%d peers, %d ticks" % [logs.peers.size(), logs.ticks.size()]
	if first >= 0:
		summary.text = "%s, first desync at tick %d" % [counts, first]
		summary.add_theme_color_override("font_color", DIFFERENT_TEXT)
	else:
		summary.text = "%s, in sync" % counts
		summary.add_theme_color_override("font_color", MATCH_TEXT)

	select_tick(first if first >= 0 else (logs.ticks[0] if not logs.ticks.is_empty() else -1))


func selected_tick() -> int:
	var selected := tick_list.get_selected_items()
	return tick_list.get_item_metadata(selected[0]) if not selected.is_empty() else -1


func select_tick(tick: int) -> void:
	var index := logs.ticks.find(tick)
	if index < 0:
		return
	tick_list.select(index)
	tick_list.ensure_current_is_visible()
	show_tick(tick)


func jump_mismatch(step: int) -> void:
	select_tick(logs.next_mismatch(selected_tick(), step))


func show_tick(tick: int) -> void:
	timeline.set_current(tick)
	state_tree.clear()
	var root := state_tree.create_item()
	var branches := {}

	for row in logs.rows_at(tick):
		if only_differences.button_pressed and not row.differs:
			continue

		var parent := root
		var path: PackedStringArray = row.path
		for depth in path.size() - 1:
			var key := "/".join(path.slice(0, depth + 1))
			if not branches.has(key):
				var branch := state_tree.create_item(parent)
				branch.set_text(0, path[depth])
				branch.set_selectable(0, false)
				branches[key] = branch
			parent = branches[key]

		var item := state_tree.create_item(parent)
		item.set_text(0, path[path.size() - 1])
		for column in row.values.size():
			item.set_text(column + 1, row.values[column])
			item.set_tooltip_text(column + 1, row.values[column])
		if row.differs:
			mark_different(item)

	var lines := logs.events_at(tick)
	status.text = "   ".join(lines)
	status.visible = not lines.is_empty()


func mark_different(item: TreeItem) -> void:
	for column in state_tree.columns:
		item.set_custom_bg_color(column, DIFFERENT_BACKGROUND)
	while item and item != state_tree.get_root():
		item.set_custom_color(0, DIFFERENT_TEXT)
		item = item.get_parent()
