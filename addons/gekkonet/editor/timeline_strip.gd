@tool
extends Control

signal tick_clicked(tick: int)

const BACKGROUND := Color(1, 1, 1, 0.06)
const DESYNC := Color(1.0, 0.4, 0.35)
const DESYNCED := Color(1.0, 0.4, 0.35, 0.35)
const CURSOR := Color(1, 1, 1, 0.85)

var ticks: Array[int] = []
var mismatches: Array[int] = []
var starts: Array[int] = []
var current := -1


func _init() -> void:
	custom_minimum_size.y = 10
	mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	tooltip_text = "Click to jump to a tick. Red marks are desyncs."


func show_ticks(all_ticks: Array[int], desyncs: Array[int], desync_starts: Array[int]) -> void:
	ticks = all_ticks
	mismatches = desyncs
	starts = desync_starts
	queue_redraw()


func set_current(tick: int) -> void:
	current = tick
	queue_redraw()


func x_of(tick: int) -> float:
	if ticks.size() < 2:
		return 0.0
	return remap(tick, ticks[0], ticks[-1], 0.0, size.x - 1.0)


func _draw() -> void:
	draw_rect(Rect2(Vector2.ZERO, size), BACKGROUND)
	for tick in mismatches:
		draw_rect(Rect2(x_of(tick), 0, 2, size.y), DESYNCED)
	for tick in starts:
		draw_rect(Rect2(x_of(tick) - 1, 0, 3, size.y), DESYNC)
	if current >= 0:
		draw_rect(Rect2(x_of(current) - 1, 0, 2, size.y), CURSOR)


func _gui_input(event: InputEvent) -> void:
	var button := event as InputEventMouseButton
	var motion := event as InputEventMouseMotion
	var dragging := motion and motion.button_mask & MOUSE_BUTTON_MASK_LEFT
	if not ((button and button.pressed and button.button_index == MOUSE_BUTTON_LEFT) or dragging):
		return
	if ticks.is_empty():
		return
	var position_x: float = event.position.x
	var wanted := roundi(remap(clampf(position_x, 0, size.x), 0, size.x, ticks[0], ticks[-1]))
	var nearest := ticks.bsearch(wanted)
	tick_clicked.emit(ticks[mini(nearest, ticks.size() - 1)])
