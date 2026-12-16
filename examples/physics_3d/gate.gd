extends GekkoBody3D

const OPEN_TICKS := 120

@export var plate: GekkoArea3D
@export var closed_material: Material
@export var open_material: Material

var open_ticks := 0

@onready var bars: GekkoColliderGroup3D = $Bars


func _gekko_tick(_input: GekkoInput) -> void:
	if not plate.get_overlapping_bodies().is_empty():
		open_ticks = OPEN_TICKS
	elif open_ticks > 0:
		open_ticks -= 1

	if bars.disabled != (open_ticks > 0):
		bars.disabled = open_ticks > 0


func _process(_delta: float) -> void:
	for bar in $BarsVisual.get_children():
		bar.material_override = open_material if bars.disabled else closed_material
