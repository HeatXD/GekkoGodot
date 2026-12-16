extends GekkoArea3D

@export var idle_material: Material
@export var pressed_material: Material


func _process(_delta: float) -> void:
	$Visual.material_override = idle_material if get_overlapping_bodies().is_empty() else pressed_material
