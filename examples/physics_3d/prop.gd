extends GekkoBody3D

const Arena := preload("res://arena.gd")

var last_touch := -1
var tag_material := StandardMaterial3D.new()

@onready var tag: MeshInstance3D = $Visual/Tag


func _ready() -> void:
	tag.material_override = tag_material


func drop(at: Vector3i) -> void:
	fixed_position = at
	velocity = Vector3i.ZERO
	last_touch = -1
	wake()
	Gekko.teleport(self)


func _process(_delta: float) -> void:
	tag.visible = last_touch >= 0
	if tag.visible:
		tag_material.albedo_color = Arena.COLORS[last_touch]
