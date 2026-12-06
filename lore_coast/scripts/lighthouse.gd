class_name CoastLighthouse
extends Node3D
## A three-part toy lighthouse. The game owns collection, proximity, saves and UI.
## Place at (-19, 0, 23): its 3.8 m footprint clears Lore Square's furniture.
## set_stage(..., false) also cancels assembly motion for reduced-motion settings.

signal assembly_finished(value: int)

const RUBY := Color("c84f5b")
const CREAM := Color("fff0d2")
const GOLD := Color("edba50")
const TEAL := Color("388c97")
const INK := Color("294e66")
const STAGE_NAMES := ["ruby base", "cream tower", "golden lantern"]

var stage: int = 0
var _built: bool = false
var _levels: Array[Node3D] = []
var _colliders: Array[StaticBody3D] = []
var _milestones: Array[MeshInstance3D] = []
var _scaffold: Node3D
var _lens: MeshInstance3D
var _light: OmniLight3D
var _tween: Tween
var _materials: Dictionary = {}


static func earned_stages(collected: Array) -> int:
	# Count complete unique sets, not merely a total of four unrelated sparks.
	# Saved JSON numbers can arrive as floats; booleans/strings are not IDs.
	var found: Dictionary = {}
	for value: Variant in collected:
		if typeof(value) != TYPE_INT and typeof(value) != TYPE_FLOAT:
			continue
		var id: int = int(value)
		if id >= 0 and id < 12 and float(value) == float(id):
			found[id] = true
	var result: int = 0
	for group: int in range(3):
		var complete: bool = true
		for offset: int in range(4):
			if not found.has(group * 4 + offset):
				complete = false
		if complete:
			result += 1
	return result


func available(collected: Array) -> bool:
	return stage < 3 and earned_stages(collected) > stage


func caption(collected: Array) -> String:
	if stage == 3:
		return "The lighthouse is lit!"
	if available(collected):
		return "Assemble the %s" % STAGE_NAMES[stage]
	return "Finish a set of four sparks to build the %s" % STAGE_NAMES[stage]


func _ready() -> void:
	_ensure_built()
	set_stage(stage)


func set_stage(value: int, animate: bool = false) -> void:
	var previous: int = stage
	stage = clampi(value, 0, 3)
	_ensure_built()
	if _tween != null and _tween.is_valid():
		_tween.kill()
	_tween = null
	var animate_parts: Array[Node3D] = []
	for index: int in range(3):
		var level: Node3D = _levels[index]
		level.visible = index < stage
		_colliders[index].collision_layer = 1 if index < stage else 0
		for child: Node in level.get_children():
			var part: Node3D = child as Node3D
			if part == null:
				continue
			part.position = part.get_meta("rest_position", part.position)
			part.scale = part.get_meta("rest_scale", Vector3.ONE)
			if animate and is_inside_tree() and index >= previous and index < stage:
				animate_parts.append(part)
		var color: Color = [RUBY, CREAM, GOLD][index] if index < stage else Color("9ba9a4")
		_milestones[index].material_override = _material(color)
	_scaffold.visible = stage < 2
	_light.visible = stage == 3
	if animate_parts.is_empty():
		return
	_tween = create_tween().set_parallel(true)
	for index: int in range(animate_parts.size()):
		var part: Node3D = animate_parts[index]
		var rest: Vector3 = part.position
		var rest_scale: Vector3 = part.scale
		var delay: float = float(index) * 0.018
		part.position += Vector3(0.0, 0.46, 0.0)
		part.scale *= 0.86
		_tween.tween_property(part, "position", rest, 0.38).set_delay(delay).set_trans(Tween.TRANS_QUAD).set_ease(Tween.EASE_OUT)
		_tween.tween_property(part, "scale", rest_scale, 0.38).set_delay(delay).set_trans(Tween.TRANS_QUAD).set_ease(Tween.EASE_OUT)
	_tween.chain().tween_callback(func(): assembly_finished.emit(stage))


func _material(color: Color, metallic: float = 0.0, emission: float = 0.0) -> StandardMaterial3D:
	var key: String = color.to_html() + str(metallic) + str(emission)
	if _materials.has(key):
		return _materials[key] as StandardMaterial3D
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	material.metallic = metallic
	material.roughness = 0.38
	if emission > 0.0:
		material.emission_enabled = true
		material.emission = color
		material.emission_energy_multiplier = emission
	_materials[key] = material
	return material


func _part(parent: Node3D, part_name: String, shape: Mesh, at: Vector3, color: Color, metallic: float = 0.0, emission: float = 0.0) -> MeshInstance3D:
	var mesh := MeshInstance3D.new()
	mesh.name = part_name
	mesh.mesh = shape
	mesh.position = at
	mesh.material_override = _material(color, metallic, emission)
	mesh.set_meta("rest_position", at)
	mesh.set_meta("rest_scale", Vector3.ONE)
	parent.add_child(mesh)
	return mesh


func _box(parent: Node3D, part_name: String, at: Vector3, size: Vector3, color: Color) -> MeshInstance3D:
	var shape := BoxMesh.new()
	shape.size = size
	return _part(parent, part_name, shape, at, color)


func _cylinder(parent: Node3D, part_name: String, at: Vector3, radius: float, height: float, color: Color, top_radius: float = -1.0, segments: int = 16) -> MeshInstance3D:
	var shape := CylinderMesh.new()
	shape.bottom_radius = radius
	shape.top_radius = radius if top_radius < 0.0 else top_radius
	shape.height = height
	shape.radial_segments = segments
	return _part(parent, part_name, shape, at, color)


func _studs(parent: Node3D, at: Vector3, columns: int, rows: int, spacing: float, color: Color) -> void:
	var shape := CylinderMesh.new()
	shape.bottom_radius = 0.115
	shape.top_radius = 0.115
	shape.height = 0.09
	shape.radial_segments = 10
	var multi := MultiMesh.new()
	multi.transform_format = MultiMesh.TRANSFORM_3D
	multi.mesh = shape
	multi.instance_count = columns * rows
	for row: int in range(rows):
		for column: int in range(columns):
			var pos := Vector3((float(column) - float(columns - 1) * 0.5) * spacing, 0.0, (float(row) - float(rows - 1) * 0.5) * spacing)
			multi.set_instance_transform(row * columns + column, Transform3D(Basis.IDENTITY, pos))
	var studs := MultiMeshInstance3D.new()
	studs.name = "TactileStuds"
	studs.multimesh = multi
	studs.material_override = _material(color)
	studs.position = at
	studs.set_meta("rest_position", at)
	studs.set_meta("rest_scale", Vector3.ONE)
	parent.add_child(studs)


func _label(parent: Node3D, text: String, at: Vector3, size: float, color: Color) -> void:
	var label := Label3D.new()
	label.text = text
	label.font_size = 48
	label.pixel_size = size
	label.position = at
	label.modulate = color
	label.outline_size = 0
	label.no_depth_test = false
	label.set_meta("rest_position", at)
	label.set_meta("rest_scale", Vector3.ONE)
	parent.add_child(label)


func _collision(part_name: String, at: Vector3, size: Vector3) -> StaticBody3D:
	var body := StaticBody3D.new()
	body.name = part_name
	body.position = at
	body.collision_layer = 1
	body.collision_mask = 0
	var collision := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = size
	collision.shape = shape
	body.add_child(collision)
	add_child(body)
	return body


func _ensure_built() -> void:
	if _built:
		return
	_built = true
	name = "CoastLighthouse"
	_build_table()
	for title: String in ["RubyFoundation", "CreamTower", "LanternCrown"]:
		var level := Node3D.new()
		level.name = title
		add_child(level)
		_levels.append(level)
	_build_ruby_base(_levels[0])
	_build_tower(_levels[1])
	_build_lantern(_levels[2])
	_colliders.append(_collision("FoundationCollision", Vector3(0, 1.65, 0), Vector3(2.12, 1.28, 2.12)))
	_colliders.append(_collision("TowerCollision", Vector3(0, 2.98, 0), Vector3(1.72, 1.38, 1.72)))
	_colliders.append(_collision("LanternCollision", Vector3(0, 4.30, 0), Vector3(2.1, 1.28, 2.1)))
	_light = OmniLight3D.new()
	_light.name = "WarmLanternLight"
	_light.position = Vector3(0, 4.2, 0)
	_light.light_color = GOLD
	_light.light_energy = 0.55
	_light.omni_range = 4.5
	_light.shadow_enabled = false
	add_child(_light)


func _build_table() -> void:
	var table := Node3D.new()
	table.name = "BuildTable"
	add_child(table)
	_box(table, "GroundPlinth", Vector3(0, 0.24, 0), Vector3(3.8, 0.14, 3.6), Color("b5c6bc"))
	for x: float in [-1.42, 1.42]:
		for z: float in [-1.25, 1.25]:
			_box(table, "TableFoot", Vector3(x, 0.59, z), Vector3(0.23, 0.64, 0.23), CREAM)
	_box(table, "TealTableRim", Vector3(0, 0.91, 0), Vector3(3.65, 0.18, 3.35), TEAL)
	_box(table, "StuddedBuildPlate", Vector3(0, 1.02, 0), Vector3(3.5, 0.08, 3.2), Color("82b9b4"))
	_studs(table, Vector3(0, 1.10, 0), 8, 7, 0.40, Color("8bc6bf"))
	_collision("TableCollision", Vector3(0, 0.64, 0), Vector3(3.65, 0.91, 3.35))
	_box(table, "TitlePlaque", Vector3(0, 0.73, 1.70), Vector3(2.65, 0.30, 0.07), INK)
	_label(table, "BUILD THE LIGHT", Vector3(0, 0.73, 1.742), 0.005, CREAM)
	for index: int in range(3):
		var x: float = float(index - 1) * 0.78
		var milestone: MeshInstance3D = _box(table, "StageToken" + str(index + 1), Vector3(x, 1.13, 1.50), Vector3(0.66, 0.19, 0.22), Color("9ba9a4"))
		_milestones.append(milestone)
		_label(table, str(index + 1), Vector3(x, 1.13, 1.62), 0.004, INK)
	_scaffold = Node3D.new()
	_scaffold.name = "EmptyBuildGuide"
	add_child(_scaffold)
	for x: float in [-1.25, 1.25]:
		_box(_scaffold, "GuidePost", Vector3(x, 1.70, -1.20), Vector3(0.055, 1.20, 0.055), GOLD)
	_box(_scaffold, "GuideCrossbar", Vector3(0, 2.30, -1.20), Vector3(2.55, 0.055, 0.055), GOLD)
	# An architectural outline remains visible on the empty build plate.
	for side: float in [-1.0, 1.0]:
		_box(_scaffold, "BlueprintX", Vector3(side * 1.10, 1.065, 0), Vector3(0.035, 0.01, 2.2), CREAM)
		_box(_scaffold, "BlueprintZ", Vector3(0, 1.065, side * 1.10), Vector3(2.2, 0.01, 0.035), CREAM)


func _build_ruby_base(parent: Node3D) -> void:
	_box(parent, "CreamFoundationTrim", Vector3(0, 1.18, 0), Vector3(2.22, 0.16, 2.22), CREAM)
	_box(parent, "RubyBrickBody", Vector3(0, 1.70, 0), Vector3(1.95, 0.91, 1.95), RUBY)
	for y: float in [1.49, 1.79, 2.09]:
		_box(parent, "BrickCourse", Vector3(0, y, 0), Vector3(1.97, 0.028, 1.97), RUBY.darkened(0.13))
	_box(parent, "RubyTopPlate", Vector3(0, 2.19, 0), Vector3(2.12, 0.13, 2.12), RUBY.lightened(0.12))
	_studs(parent, Vector3(0, 2.30, 0), 4, 4, 0.44, RUBY.lightened(0.16))
	_box(parent, "CreamDoorFrame", Vector3(0, 1.64, 0.995), Vector3(0.65, 0.78, 0.075), CREAM)
	_box(parent, "TealDoor", Vector3(0, 1.62, 1.045), Vector3(0.47, 0.65, 0.06), TEAL)
	var knob: MeshInstance3D = _cylinder(parent, "GoldDoorHandle", Vector3(0.13, 1.61, 1.09), 0.04, 0.04, GOLD)
	knob.rotation.x = PI * 0.5
	for x: float in [-0.72, 0.72]:
		_box(parent, "CornerBrick", Vector3(x, 1.7, 1.0), Vector3(0.18, 0.86, 0.08), RUBY.lightened(0.15))


func _build_tower(parent: Node3D) -> void:
	_cylinder(parent, "CreamFooting", Vector3(0, 2.36, 0), 0.98, 0.18, CREAM, -1, 12)
	_cylinder(parent, "CreamTowerBody", Vector3(0, 2.91, 0), 0.83, 1.0, CREAM, 0.72, 12)
	_cylinder(parent, "RubyStripe", Vector3(0, 2.82, 0), 0.806, 0.19, RUBY, 0.785, 12)
	for side: float in [-1.0, 1.0]:
		var porthole: MeshInstance3D = _cylinder(parent, "PortholeRim", Vector3(0, 3.14, side * 0.75), 0.17, 0.06, GOLD)
		porthole.rotation.x = PI * 0.5
		var window: MeshInstance3D = _cylinder(parent, "PortholeGlass", Vector3(0, 3.14, side * 0.79), 0.12, 0.025, TEAL)
		window.rotation.x = PI * 0.5
	_cylinder(parent, "BalconyUnderside", Vector3(0, 3.48, 0), 1.13, 0.16, TEAL, -1, 12)
	_cylinder(parent, "BalconyDeck", Vector3(0, 3.59, 0), 1.18, 0.07, CREAM, -1, 12)
	for index: int in range(8):
		var angle: float = float(index) * TAU / 8.0
		_cylinder(parent, "BalconyPost", Vector3(sin(angle) * 1.04, 3.78, cos(angle) * 1.04), 0.035, 0.34, TEAL, -1, 8)
	var rail := TorusMesh.new()
	rail.inner_radius = 1.0
	rail.outer_radius = 1.08
	rail.rings = 24
	rail.ring_segments = 6
	_part(parent, "BalconyHandrail", rail, Vector3(0, 3.95, 0), TEAL)


func _build_lantern(parent: Node3D) -> void:
	_cylinder(parent, "LanternFloor", Vector3(0, 3.71, 0), 0.72, 0.15, CREAM, -1, 8)
	for index: int in range(6):
		var angle: float = float(index) * TAU / 6.0
		_cylinder(parent, "CreamLanternColumn", Vector3(sin(angle) * 0.64, 4.12, cos(angle) * 0.64), 0.055, 0.76, CREAM, -1, 8)
	_cylinder(parent, "LensStand", Vector3(0, 3.90, 0), 0.22, 0.25, GOLD, -1, 12)
	var lens_shape := SphereMesh.new()
	lens_shape.radius = 0.32
	lens_shape.height = 0.61
	lens_shape.radial_segments = 16
	lens_shape.rings = 8
	_lens = _part(parent, "GoldenLens", lens_shape, Vector3(0, 4.22, 0), GOLD, 0.35, 1.05)
	for y: float in [4.07, 4.18, 4.29, 4.40]:
		_cylinder(parent, "LensRidge", Vector3(0, y, 0), 0.32, 0.027, CREAM, -1, 16)
	_cylinder(parent, "CreamLanternLintel", Vector3(0, 4.52, 0), 0.76, 0.13, CREAM, -1, 8)
	_cylinder(parent, "RubyRoofEaves", Vector3(0, 4.64, 0), 1.0, 0.12, RUBY, -1, 12)
	_cylinder(parent, "RubyRoof", Vector3(0, 4.86, 0), 0.91, 0.35, RUBY, 0.28, 12)
	_cylinder(parent, "GoldRoofCap", Vector3(0, 5.07, 0), 0.30, 0.08, GOLD)
	_cylinder(parent, "GoldFinial", Vector3(0, 5.21, 0), 0.085, 0.22, GOLD)
