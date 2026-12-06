class_name CoastWorld
extends Node3D

## A compact, entirely offline coastal playground. Distances are in metres.
## Repeated architecture is batched by geometry and material for mobile GPUs.
const WORLD_RECT := Rect2(-150.0, -160.0, 300.0, 320.0)
const AVENUES := [-96.0, 0.0, 96.0]
const SAND := Color("e8cfa4")
const PAVEMENT := Color("e8dcca")
const ASPHALT := Color("526574")
const WHITE := Color("fff0d3")
const TEAL := Color("247a80")
const INK := Color("28465b")

var _materials: Dictionary = {}
var _batches: Dictionary = {}
var _meshes: Dictionary = {}
var _rng := RandomNumberGenerator.new()
var _water_material: ShaderMaterial
var _reduced_motion: bool = false

func _ready() -> void:
	_rng.seed = 62026
	_make_meshes()
	_build_land()
	_build_roads()
	_build_neighborhoods()
	_build_plaza()
	_build_coast()
	_build_landmarks_and_wayfinding()
	_build_street_life()
	_build_horizon()
	_finish_batches()
	_build_bounds()

func get_spawn() -> Vector3:
	return Vector3(0.0, 0.1, 18.0)

func get_bounds() -> Rect2:
	return WORLD_RECT

func set_reduced_motion(enabled: bool) -> void:
	_reduced_motion = enabled
	if _water_material != null:
		_water_material.set_shader_parameter("motion_rate", 0.0 if enabled else 1.0)

func get_district(pos: Vector3) -> String:
	if pos.x > 106.0:
		return "SUNSHINE BEACH"
	if absf(pos.x) < 36.0 and absf(pos.z) < 36.0:
		return "LORE SQUARE"
	if pos.z < -98.0:
		return "PALM HEIGHTS"
	if pos.z > 98.0:
		return "SOUTH MARINA"
	if pos.x < -95.0:
		return "COLOR QUARTER"
	if pos.x > 12.0:
		return "OCEAN DRIVE"
	return "ALPHABET AVENUE"

func _make_meshes() -> void:
	var box := BoxMesh.new()
	box.size = Vector3.ONE
	_meshes["box"] = box
	var cylinder := CylinderMesh.new()
	cylinder.top_radius = 0.5
	cylinder.bottom_radius = 0.5
	cylinder.height = 1.0
	cylinder.radial_segments = 12
	_meshes["cylinder"] = cylinder
	var cone := CylinderMesh.new()
	cone.top_radius = 0.0
	cone.bottom_radius = 0.5
	cone.height = 1.0
	cone.radial_segments = 12
	_meshes["cone"] = cone
	var sphere := SphereMesh.new()
	sphere.radius = 0.5
	sphere.height = 1.0
	sphere.radial_segments = 12
	sphere.rings = 6
	_meshes["sphere"] = sphere
	var leaf := ArrayMesh.new()
	var verts := PackedVector3Array([
		Vector3(0, 0, 0), Vector3(-0.65, -0.12, -1.3), Vector3(-0.55, -0.45, -2.8),
		Vector3(0, -1.1, -4.3), Vector3(0.55, -0.45, -2.8), Vector3(0.65, -0.12, -1.3)])
	var arrays: Array = []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = verts
	arrays[Mesh.ARRAY_NORMAL] = PackedVector3Array([Vector3.UP, Vector3.UP, Vector3.UP, Vector3.UP, Vector3.UP, Vector3.UP])
	arrays[Mesh.ARRAY_INDEX] = PackedInt32Array([0, 2, 1, 0, 3, 2, 0, 4, 3, 0, 5, 4])
	leaf.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arrays)
	_meshes["leaf"] = leaf

func _material(color: Color, emission: float = 0.0) -> StandardMaterial3D:
	var key := color.to_html() + str(emission)
	if _materials.has(key):
		return _materials[key] as StandardMaterial3D
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	material.roughness = 0.78
	material.cull_mode = BaseMaterial3D.CULL_DISABLED
	if emission > 0.0:
		material.emission_enabled = true
		material.emission = color
		material.emission_energy_multiplier = emission
	_materials[key] = material
	return material

func _shape(shape: String, pos: Vector3, size: Vector3, color: Color, rotation_y: float = 0.0, emission: float = 0.0, shadows: bool = true) -> void:
	var key := shape + color.to_html() + str(emission) + str(shadows)
	if not _batches.has(key):
		_batches[key] = {"mesh": _meshes[shape], "material": _material(color, emission), "transforms": [], "shadows": shadows}
	var basis := Basis(Vector3.UP, rotation_y) * Basis.from_scale(size)
	_batches[key]["transforms"].append(Transform3D(basis, pos))

func _box(pos: Vector3, size: Vector3, color: Color, rotation_y: float = 0.0, shadows: bool = true) -> void:
	_shape("box", pos, size, color, rotation_y, 0.0, shadows)

func _finish_batches() -> void:
	for key: String in _batches:
		var info: Dictionary = _batches[key]
		var transforms: Array = info["transforms"]
		var multi := MultiMesh.new()
		multi.transform_format = MultiMesh.TRANSFORM_3D
		multi.mesh = info["mesh"]
		multi.instance_count = transforms.size()
		for index: int in range(transforms.size()):
			multi.set_instance_transform(index, transforms[index])
		var instance := MultiMeshInstance3D.new()
		instance.multimesh = multi
		instance.material_override = info["material"]
		instance.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON if info["shadows"] else GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(instance)
	_batches.clear()

func _collision_box(pos: Vector3, size: Vector3) -> void:
	var body := StaticBody3D.new()
	body.collision_layer = 1
	body.collision_mask = 0
	body.position = pos
	var collider := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = size
	collider.shape = shape
	body.add_child(collider)
	add_child(body)

func _build_land() -> void:
	_box(Vector3(0, -0.5, 0), Vector3(300, 1, 320), SAND, 0.0, false)
	_collision_box(Vector3(0, -0.5, 0), Vector3(300, 1, 320))
	_box(Vector3(-21, 0.012, 0), Vector3(258, 0.025, 316), PAVEMENT, 0.0, false)
	_box(Vector3(111, 0.025, 0), Vector3(9, 0.05, 313), Color("be9776"), 0.0, false)
	for z: int in range(-154, 156, 2):
		_box(Vector3(111, 0.057, z), Vector3(8.9, 0.02, 0.06), Color("9b785c"), 0.0, false)
	# Lower edge and beach promenade are visually continuous around the island.
	_box(Vector3(0, 0.06, 153), Vector3(291, 0.12, 5), Color("c3a68b"), 0.0, false)

func _build_roads() -> void:
	for avenue: float in AVENUES:
		_box(Vector3(avenue, 0.04, 0), Vector3(14, 0.055, 316), ASPHALT, 0.0, false)
		_box(Vector3(-21, 0.041, avenue), Vector3(258, 0.055, 14), ASPHALT, 0.0, false)
		for side: float in [-1.0, 1.0]:
			_box(Vector3(avenue + side * 7.4, 0.09, 0), Vector3(0.55, 0.16, 316), Color("f2e5d1"), 0.0, false)
			_box(Vector3(-21, 0.09, avenue + side * 7.4), Vector3(258, 0.16, 0.55), Color("f2e5d1"), 0.0, false)
		for d: int in range(-148, 153, 9):
			if _near_crossing(float(d)):
				continue
			_box(Vector3(avenue, 0.076, d), Vector3(0.13, 0.015, 4), Color("f4cc72"), 0.0, false)
			if d < 104:
				_box(Vector3(d, 0.077, avenue), Vector3(4, 0.015, 0.13), Color("f4cc72"), 0.0, false)
	for x: float in AVENUES:
		for z: float in AVENUES:
			# Interrupt raised curb at each junction.
			_box(Vector3(x, 0.18, z), Vector3(16.4, 0.025, 16.4), ASPHALT, 0.0, false)
			for offset: int in range(-5, 6, 2):
				for side: float in [-1.0, 1.0]:
					_box(Vector3(x + offset, 0.21, z + side * 10), Vector3(0.9, 0.02, 2.7), WHITE, 0.0, false)
					_box(Vector3(x + side * 10, 0.21, z + offset), Vector3(2.7, 0.02, 0.9), WHITE, 0.0, false)
			_traffic_light(Vector3(x - 9, 0, z - 9), 0.0)
			_traffic_light(Vector3(x + 9, 0, z + 9), PI)

func _near_crossing(value: float) -> bool:
	for a: float in AVENUES:
		if absf(value - a) < 15.0:
			return true
	return false

func _build_neighborhoods() -> void:
	# Each address has a readable facade, roofline and generous pedestrian space.
	_building(Vector3(-48, 0, -49), Vector3(40, 22, 33), Color("f3b0a4"), "PALM HOUSE", 0)
	_building(Vector3(47, 0, -50), Vector3(39, 30, 33), Color("9bcbd0"), "THE OCEANIC", 1)
	_building(Vector3(-49, 0, 50), Vector3(41, 15, 34), Color("d9bdde"), "LETTER HOUSE", 2)
	_building(Vector3(48, 0, 50), Vector3(38, 19, 35), Color("f2d596"), "BLOCK GALLERY", 3)
	_building(Vector3(-47, 0, -130), Vector3(36, 38, 30), Color("ece1b9"), "ROYAL PALM", 1)
	_building(Vector3(48, 0, -131), Vector3(39, 26, 29), Color("d8adc2"), "SUNSET CLUB", 0)
	_building(Vector3(-48, 0, 130), Vector3(39, 13, 26), Color("9bbeb0"), "MARINA MARKET", 3)
	_building(Vector3(48, 0, 129), Vector3(39, 24, 27), Color("edb69c"), "CORAL HOTEL", 1)
	_building(Vector3(-127, 0, -127), Vector3(26, 19, 30), Color("a1c9d4"), "SKYLINE", 2)
	_building(Vector3(-127, 0, -47), Vector3(25, 27, 37), Color("d6a9bc"), "COLOR LAB", 0)
	_building(Vector3(-127, 0, 48), Vector3(25, 18, 36), Color("ead58a"), "ARCADE", 3)
	_building(Vector3(-126, 0, 128), Vector3(27, 30, 28), Color("9ec6bc"), "THE PORT", 1)
	# Small courtyards make the blocks feel inhabited, without blocking travel routes.
	for point: Vector2 in [Vector2(-73, -28), Vector2(75, -26), Vector2(-73, 76), Vector2(76, 76), Vector2(75, -153)]:
		_garden(Vector3(point.x, 0, point.y), Vector2(14, 13))

func _building(pos: Vector3, size: Vector3, color: Color, title: String, style: int) -> void:
	var w := size.x
	var h := size.y
	var d := size.z
	_box(pos + Vector3(0, h * 0.5, 0), size, color)
	_collision_box(pos + Vector3(0, h * 0.5, 0), size)
	_box(pos + Vector3(0, 0.23, 0), Vector3(w + 1.3, 0.45, d + 1.3), Color("cab99f"))
	_box(pos + Vector3(0, h + 0.25, 0), Vector3(w + 0.65, 0.5, d + 0.65), WHITE)
	_box(pos + Vector3(0, 4.2, 0), Vector3(w + 0.4, 0.32, d + 0.4), WHITE)
	# Tinted shopfront glass, recesses and striped fabric awnings.
	var glass := Color("3d7482")
	for x: float in [-w * 0.32, 0.0, w * 0.32]:
		_box(pos + Vector3(x, 2, -d * 0.5 - 0.07), Vector3(w * 0.23, 3, 0.12), glass, 0.0, false)
		_box(pos + Vector3(x, 1.8, -d * 0.5 - 0.16), Vector3(0.14, 3.3, 0.2), WHITE, 0.0, false)
		_box(pos + Vector3(x, 3.6, -d * 0.5 - 1.1), Vector3(w * 0.25, 0.3, 2.4), color.darkened(0.14))
		for stripe: int in range(5):
			_box(pos + Vector3(x - w * 0.1 + stripe * w * 0.05, 3.77, -d * 0.5 - 1.1), Vector3(w * 0.022, 0.025, 2.35), WHITE, 0.0, false)
	# Window rhythm on all sides gives every street a finished elevation.
	var stories := int((h - 5.0) / 4.0)
	for floor_index: int in range(stories):
		var y := 6.2 + floor_index * 4.0
		for x: float in [-w * 0.36, -w * 0.12, w * 0.12, w * 0.36]:
			var tint := Color("f4d895") if (floor_index + int(absf(x))) % 5 == 0 else glass
			for side: float in [-1.0, 1.0]:
				_box(pos + Vector3(x, y, side * (d * 0.5 + 0.07)), Vector3(w * 0.155, 2.2, 0.14), tint, 0.0, false)
				_box(pos + Vector3(x, y - 1.2, side * (d * 0.5 + 0.3)), Vector3(w * 0.18, 0.17, 0.65), WHITE)
		for z: float in [-d * 0.32, 0.0, d * 0.32]:
			for side: float in [-1.0, 1.0]:
				_box(pos + Vector3(side * (w * 0.5 + 0.07), y, z), Vector3(0.14, 2.2, d * 0.19), glass, 0.0, false)
		if style == 0 or style == 2:
			_box(pos + Vector3(0, y + 1.4, 0), Vector3(w + 0.6, 0.2, d + 0.6), WHITE)
	if style == 1:
		# Stepped Art Deco crown with vertical fins.
		_box(pos + Vector3(0, h + 2.2, 0), Vector3(w * 0.65, 4, d * 0.68), color.lightened(0.13))
		_box(pos + Vector3(0, h + 4.9, 0), Vector3(w * 0.32, 1.6, d * 0.36), WHITE)
		for x: float in [-2.4, 0.0, 2.4]:
			_box(pos + Vector3(x, h * 0.55 + 2, -d * 0.5 - 0.3), Vector3(0.7, h * 0.75, 0.6), WHITE)
	elif style == 2:
		_box(pos + Vector3(-w * 0.27, h + 1.7, 0), Vector3(w * 0.23, 3.2, d * 0.6), color)
		_box(pos + Vector3(w * 0.27, h + 1.7, 0), Vector3(w * 0.23, 3.2, d * 0.6), color)
	else:
		_box(pos + Vector3(0, h + 0.8, 0), Vector3(w * 0.72, 1.1, d * 0.7), color.darkened(0.09))
	# Rooftop lounge, mechanical units and planters visible from the chase camera.
	for x: float in [-w * 0.3, w * 0.3]:
		_box(pos + Vector3(x, h + 0.8, d * 0.24), Vector3(2.8, 1, 2.2), Color("9bada9"))
		_box(pos + Vector3(x, h + 1.35, d * 0.24), Vector3(2.5, 0.12, 1.8), Color("687d80"))
	_sign(title, pos + Vector3(0, 4.9, -d * 0.5 - 0.25), 0.7, INK)
	for x: float in [-w * 0.5 - 3.2, w * 0.5 + 3.2]:
		_palm(pos + Vector3(x, 0, -d * 0.5 - 4.5), 0.9)

func _build_plaza() -> void:
	# Broad safe plaza around the main crossing, with four garden islands.
	for sx: float in [-1.0, 1.0]:
		for sz: float in [-1.0, 1.0]:
			var p := Vector3(sx * 23, 0, sz * 23)
			_box(p + Vector3(0, 0.08, 0), Vector3(23, 0.12, 23), Color("f3e3c9"), 0.0, false)
			_box(p + Vector3(0, 0.155, 0), Vector3(20.7, 0.02, 20.7), Color("d6c1a6"), 0.0, false)
			_box(p + Vector3(0, 0.17, 0), Vector3(20.1, 0.02, 20.1), Color("f3e3c9"), 0.0, false)
			_palm(Vector3(sx * 31.5, 0, sz * 31.5), 1.15)
			_bench(Vector3(sx * 31.5, 0, sz * 23), sx * PI * 0.5)
			_bench(Vector3(sx * 23, 0, sz * 31.5), 0.0 if sz < 0 else PI)
	# Fountain in the northwest garden, with low walls that cannot trap a child.
	var center := Vector3(-25, 0, -25)
	_shape("cylinder", center + Vector3(0, 0.35, 0), Vector3(9, 0.7, 9), WHITE)
	_shape("cylinder", center + Vector3(0, 0.73, 0), Vector3(7.5, 0.07, 7.5), Color("69c9cc"), 0, 0.15, false)
	_shape("cylinder", center + Vector3(0, 1.4, 0), Vector3(1.1, 2.1, 1.1), Color("e7cf9e"))
	_shape("sphere", center + Vector3(0, 2.65, 0), Vector3(1.6, 1.6, 1.6), Color("f6cf75"))
	_collision_box(center + Vector3(0, 0.4, 0), Vector3(8.5, 0.8, 8.5))
	# An emblem sculpture echoes vector characters without using external assets.
	var monument := Vector3(26, 0, -26)
	_shape("cylinder", monument + Vector3(0, 0.35, 0), Vector3(7, 0.7, 7), Color("d2be9e"))
	_box(monument + Vector3(0, 2.7, 0), Vector3(3.5, 4.7, 0.8), Color("ed846f"), -0.15)
	_sign("A", monument + Vector3(0, 2.9, -0.5), 3.8, WHITE)
	_sign("LORE SQUARE", Vector3(25, 1.5, 31), 0.65, INK)

func _build_coast() -> void:
	# Beach chairs, umbrellas, boardwalk kiosks and striped changing cabins.
	for z: int in range(-135, 145, 28):
		# Preserve the pier gateway's sight line and walk-through opening.
		var palm_z: float = float(z) - 10.0 if absf(float(z) - 91.0) < 8.0 else float(z)
		_palm(Vector3(117.8, 0, palm_z), 0.95 + _rng.randf_range(-0.15, 0.15))
		_bench(Vector3(107.6, 0, z + 10), -PI * 0.5)
		_umbrella(Vector3(132, 0, z + 3), Color("e58c7d") if z % 3 == 0 else Color("5dafb2"))
		_beach_chair(Vector3(129, 0, z + 4), PI * 0.5)
		_beach_chair(Vector3(134, 0, z + 4), PI * 0.5)
		_shape("sphere", Vector3(142.5, 0.15, z + 13), Vector3(1.1, 0.3, 0.8), Color("c7ad8c"), 0.0, 0.0, false)
	_kiosk(Vector3(115, 0, -58), Color("e6a4b2"), "GELATO")
	_kiosk(Vector3(115, 0, 57), Color("7fbbc2"), "SURF SHOP")
	# Lifeguard station at the southern end of the beach.
	var station := Vector3(137, 0, 124)
	for x: float in [-2.3, 2.3]:
		for z: float in [-2, 2]:
			_box(station + Vector3(x, 1.4, z), Vector3(0.2, 2.8, 0.2), WHITE)
	_box(station + Vector3(0, 3.2, 0), Vector3(5.5, 2.4, 4.6), Color("f09e91"))
	_box(station + Vector3(0, 4.5, 0), Vector3(6.6, 0.3, 5.8), WHITE)
	_box(station + Vector3(0, 3.4, -2.35), Vector3(4.1, 1, 0.12), Color("3e7f8b"), 0.0, false)
	_sign("BEACH PATROL", station + Vector3(0, 2.8, -2.45), 0.4, WHITE)
	for i: int in range(6):
		_box(station + Vector3(0, 0.2 + i * 0.4, -5 + i * 0.4), Vector3(1.4, 0.14, 0.55), WHITE)
	_collision_box(station + Vector3(0, 2.9, 0), Vector3(5.5, 3.5, 4.6))
	# Accessible short promenade deck.
	_box(Vector3(133, 0.3, 91), Vector3(28, 0.4, 6.5), Color("b89576"))
	for x: int in range(120, 148, 2):
		_box(Vector3(x, 0.52, 91), Vector3(0.07, 0.03, 6.5), Color("876e58"), 0.0, false)
		_box(Vector3(x, 0.85, 87.8), Vector3(0.15, 1.6, 0.15), WHITE)
		_box(Vector3(x, 0.85, 94.2), Vector3(0.15, 1.6, 0.15), WHITE)
	_box(Vector3(134, 1.6, 87.8), Vector3(28, 0.15, 0.15), WHITE)
	_box(Vector3(134, 1.6, 94.2), Vector3(28, 0.15, 0.15), WHITE)
	_collision_box(Vector3(133, 0.14, 91), Vector3(28, 0.5, 6.5))
	_sign("SUNSHINE BEACH", Vector3(116, 4.4, -95), 0.7, INK, PI * 0.5)

func _build_street_life() -> void:
	for x: float in AVENUES:
		for z: int in range(-145, 147, 32):
			if absf(float(z)) < 18.0:
				continue
			_lamp(Vector3(x - 10.8, 0, z))
			if absf(float(z)) > 35.0:
				_palm(Vector3(x + 11.4, 0, z + 5), 0.9)
			_box(Vector3(x - 10.6, 0.55, z + 2.5), Vector3(0.7, 1.1, 0.7), TEAL)
	for z: float in [-96.0, 96.0]:
		for x: int in range(-76, 86, 28):
			_lamp(Vector3(x, 0, z - 10.8))
	# Stationary cars are scenery only; interactive cars are owned by the game.
	for point: Vector3 in [Vector3(-5, 0, -64), Vector3(91, 0, 46), Vector3(-101, 0, 58), Vector3(-58, 0, 101), Vector3(57, 0, -101)]:
		_parked_car(point, Color("e8aa75") if point.x < 0 else Color("73aebb"), 0.0 if absf(point.z) < 90 else PI * 0.5)
	# Low planted islands soften the broad streets.
	for x: float in [-76.0, 76.0]:
		for z: float in [-77.0, 77.0]:
			_garden(Vector3(x, 0, z), Vector2(12, 10))

func _build_landmarks_and_wayfinding() -> void:
	# Three distinct silhouettes identify the exploration route without flashing
	# arrows or animated scenery. Supports remain outside road and spark lanes.
	_gateway(Vector3(0, 0, -35), 20.0, "PALM WALK", Color("d58270"), 0.0)
	_gateway(Vector3(118, 0, 91), 12.0, "SUNSHINE PIER", Color("3c8990"), -PI * 0.5)
	# The pier's stepped sun crest is recognizable from Ocean Drive.
	_shape("sphere", Vector3(118, 7.55, 91), Vector3(0.38, 2.4, 2.4), Color("e4b653"))
	_box(Vector3(118, 6.8, 91), Vector3(0.5, 0.28, 4.6), Color("e4b653"))
	_box(Vector3(118, 6.45, 91), Vector3(0.5, 0.2, 6.2), WHITE)
	# These south-facing marquees address the square. The original shopfronts
	# face the quieter northern side of each block.
	_square_marquee(Vector3(-48, 0, -32.1), 25.0, "PALM HOUSE", Color("985c56"))
	_square_marquee(Vector3(47, 0, -33.1), 25.0, "THE OCEANIC", Color("326b78"))
	# A stacked, tactile crown makes the square's fountain a meeting landmark.
	var center := Vector3(-25, 0, -25)
	_shape("cylinder", center + Vector3(0, 1.75, 0), Vector3(3.5, 0.24, 3.5), Color("d6b98b"))
	_shape("cylinder", center + Vector3(0, 1.9, 0), Vector3(3.05, 0.07, 3.05), Color("5caaaf"), 0, 0.0, false)
	_shape("cylinder", center + Vector3(0, 0.08, 0), Vector3(10.3, 0.16, 10.3), Color("bd9778"))
	_wayfinding(Vector3(-12, 0, 24), "LORE SQUARE", "PALM WALK  ↑", "SUNSHINE PIER  →")
	_wayfinding(Vector3(10, 0, -63), "PALM WALK", "LORE SQUARE  ↓", "OCEAN DRIVE  →")
	_wayfinding(Vector3(105, 0, 72), "OCEAN DRIVE", "SUNSHINE PIER  ↑", "LORE SQUARE  ←", -PI * 0.5)

func _gateway(pos: Vector3, width: float, title: String, color: Color, angle: float) -> void:
	var b := Basis(Vector3.UP, angle)
	for side: float in [-1.0, 1.0]:
		var p := pos + b * Vector3(side * width * 0.5, 0, 0)
		_box(p + Vector3(0, 2.8, 0), Vector3(0.75, 5.6, 0.8), WHITE, angle)
		_box(p + Vector3(0, 0.45, 0), Vector3(1.2, 0.9, 1.2), color, angle)
		_box(p + Vector3(0, 4.95, 0), Vector3(1.15, 0.22, 1.15), color, angle)
		_collision_box(p + Vector3(0, 2.7, 0), Vector3(0.85, 5.4, 0.85))
	_box(pos + Vector3(0, 5.8, 0), Vector3(width + 1.1, 1.45, 0.7), color, angle)
	_box(pos + Vector3(0, 6.6, 0), Vector3(width + 1.9, 0.18, 1.0), WHITE, angle)
	_box(pos + Vector3(0, 4.98, 0), Vector3(width + 1.1, 0.16, 0.85), WHITE, angle)
	_sign(title, pos + b * Vector3(0, 5.8, 0.38), 0.85 if width > 15 else 0.62, WHITE, angle)
	# Reverse face remains readable when returning to the square.
	_sign(title, pos + b * Vector3(0, 5.8, -0.38), 0.85 if width > 15 else 0.62, WHITE, angle + PI)

func _square_marquee(pos: Vector3, width: float, title: String, color: Color) -> void:
	_box(pos + Vector3(0, 4.7, 0), Vector3(width, 1.7, 0.5), color)
	_box(pos + Vector3(0, 5.65, 0.15), Vector3(width + 1.2, 0.2, 1.0), WHITE)
	_box(pos + Vector3(0, 3.7, 0.8), Vector3(width + 1.2, 0.2, 2.5), WHITE)
	_sign(title, pos + Vector3(0, 4.7, 0.3), 1.0, WHITE)
	for x: float in [-width * 0.34, 0.0, width * 0.34]:
		_box(pos + Vector3(x, 1.9, -0.2), Vector3(width * 0.26, 3.2, 0.15), Color("426f7b"), 0.0, false)
		_box(pos + Vector3(x, 1.9, -0.08), Vector3(0.16, 3.3, 0.13), WHITE, 0.0, false)

func _wayfinding(pos: Vector3, district: String, line_one: String, line_two: String, angle: float = 0.0) -> void:
	var b := Basis(Vector3.UP, angle)
	_shape("cylinder", pos + Vector3(0, 1.8, 0), Vector3(0.12, 3.6, 0.12), INK)
	_box(pos + Vector3(0, 3.3, 0), Vector3(4.2, 0.7, 0.16), TEAL, angle)
	_box(pos + Vector3(0, 2.6, 0), Vector3(4.2, 0.65, 0.16), WHITE, angle)
	_box(pos + Vector3(0, 1.93, 0), Vector3(4.2, 0.65, 0.16), WHITE, angle)
	_sign(district, pos + b * Vector3(0, 3.3, 0.1), 0.34, WHITE, angle)
	_sign(line_one, pos + b * Vector3(0, 2.6, 0.1), 0.3, INK, angle)
	_sign(line_two, pos + b * Vector3(0, 1.93, 0.1), 0.3, INK, angle)

func _build_horizon() -> void:
	var plane := PlaneMesh.new()
	plane.size = Vector2(2400, 2400)
	plane.subdivide_width = 12
	plane.subdivide_depth = 12
	var water := MeshInstance3D.new()
	water.mesh = plane
	water.position = Vector3(0, -0.26, 0)
	water.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	_water_material = ShaderMaterial.new()
	_water_material.shader = load("res://shaders/coast_water.gdshader") as Shader
	_water_material.set_shader_parameter("motion_rate", 0.0 if _reduced_motion else 1.0)
	water.material_override = _water_material
	add_child(water)
	# Distant silhouettes give depth while remaining cheap, static scenery.
	for i: int in range(22):
		var h := _rng.randf_range(16, 58)
		var x := -290.0 + i * 22.0
		var z := -310.0 - _rng.randf_range(0, 75)
		_box(Vector3(x, h * 0.5 - 1, z), Vector3(_rng.randf_range(13, 25), h, _rng.randf_range(13, 26)), Color("9eafb3"), 0.0, false)
	_box(Vector3(-60, -0.55, -330), Vector3(650, 0.8, 120), Color("9eb4ad"), 0.0, false)
	_boat(Vector3(202, -0.1, -76), 0.4)
	_boat(Vector3(218, -0.1, 112), -0.6)
	_boat(Vector3(-194, -0.1, 128), 1.1)

func _build_bounds() -> void:
	_collision_box(Vector3(-150, 6, 0), Vector3(2, 14, 324))
	_collision_box(Vector3(150, 6, 0), Vector3(2, 14, 324))
	_collision_box(Vector3(0, 6, -160), Vector3(304, 14, 2))
	_collision_box(Vector3(0, 6, 160), Vector3(304, 14, 2))

func _palm(pos: Vector3, scale_factor: float = 1.0) -> void:
	var h := 7.0 * scale_factor
	_shape("cylinder", pos + Vector3(0, h * 0.5, 0), Vector3(0.38 * scale_factor, h, 0.38 * scale_factor), Color("9e8064"))
	for ring: int in range(5):
		_shape("cylinder", pos + Vector3(0, h * 0.2 + ring * h * 0.14, 0), Vector3(0.43 * scale_factor, 0.09, 0.43 * scale_factor), Color("b09776"))
	for i: int in range(8):
		var angle := float(i) * TAU / 8.0 + pos.x * 0.1
		var shade := Color("387d63") if i % 2 == 0 else Color("66a572")
		_shape("leaf", pos + Vector3(0, h, 0), Vector3.ONE * scale_factor, shade, angle)
	for i: int in range(3):
		var angle := float(i) * TAU / 3.0
		_shape("sphere", pos + Vector3(cos(angle) * 0.3, h - 0.3, sin(angle) * 0.3), Vector3.ONE * 0.45 * scale_factor, Color("a38d56"))

func _garden(pos: Vector3, size: Vector2) -> void:
	_box(pos + Vector3(0, 0.12, 0), Vector3(size.x, 0.24, size.y), Color("cdbb9d"))
	_box(pos + Vector3(0, 0.25, 0), Vector3(size.x - 0.6, 0.04, size.y - 0.6), Color("8eaa74"), 0.0, false)
	for i: int in range(5):
		var p := pos + Vector3(_rng.randf_range(-size.x * 0.34, size.x * 0.34), 0.65, _rng.randf_range(-size.y * 0.34, size.y * 0.34))
		_shape("sphere", p, Vector3(2, 1.2, 2), Color("60936a"))
	_palm(pos, 1.0)

func _bench(pos: Vector3, angle: float) -> void:
	var basis := Basis(Vector3.UP, angle)
	for side: float in [-1.0, 1.0]:
		_box(pos + basis * Vector3(side * 1.1, 0.43, 0), Vector3(0.12, 0.85, 0.8), INK, angle)
	for i: int in range(3):
		_box(pos + basis * Vector3(0, 0.78, -0.28 + i * 0.24), Vector3(2.8, 0.12, 0.18), Color("ba8c65"), angle)
		_box(pos + basis * Vector3(0, 1.15 + i * 0.18, 0.4), Vector3(2.8, 0.12, 0.12), Color("ba8c65"), angle)

func _lamp(pos: Vector3) -> void:
	_shape("cylinder", pos + Vector3(0, 2.8, 0), Vector3(0.16, 5.6, 0.16), INK)
	_shape("cylinder", pos + Vector3(0, 0.15, 0), Vector3(0.5, 0.3, 0.5), INK)
	_shape("sphere", pos + Vector3(0, 5.7, 0), Vector3(0.7, 0.7, 0.7), Color("ffe4ac"), 0.0, 0.4, false)
	_shape("cone", pos + Vector3(0, 6.2, 0), Vector3(0.9, 0.4, 0.9), INK)

func _traffic_light(pos: Vector3, angle: float) -> void:
	_shape("cylinder", pos + Vector3(0, 2.5, 0), Vector3(0.14, 5, 0.14), INK)
	_box(pos + Vector3(0, 4.5, 0), Vector3(0.65, 1.5, 0.5), INK, angle)
	for i: int in range(3):
		var color := Color("ea8d79") if i == 0 else (Color("dcb56c") if i == 1 else Color("6dcbb0"))
		var p := pos + Vector3(0, 5.0 - i * 0.48, -0.29 if angle == 0 else 0.29)
		_shape("sphere", p, Vector3(0.31, 0.31, 0.08), color, 0, 0.2, false)

func _umbrella(pos: Vector3, color: Color) -> void:
	_shape("cylinder", pos + Vector3(0, 1.5, 0), Vector3(0.09, 3, 0.09), WHITE)
	_shape("cone", pos + Vector3(0, 3.1, 0), Vector3(5.4, 1.1, 5.4), color)
	_shape("cone", pos + Vector3(0, 3.45, 0), Vector3(2.0, 0.4, 2.0), WHITE)

func _beach_chair(pos: Vector3, angle: float) -> void:
	_box(pos + Vector3(0, 0.33, 0), Vector3(1.2, 0.12, 2.3), WHITE, angle)
	_box(pos + Basis(Vector3.UP, angle) * Vector3(0, 0.72, 0.85), Vector3(1.2, 0.8, 0.13), Color("69aeb7"), angle)

func _kiosk(pos: Vector3, color: Color, title: String) -> void:
	_box(pos + Vector3(0, 1.8, 0), Vector3(5, 3.6, 5), color)
	_box(pos + Vector3(0, 3.7, 0), Vector3(6.2, 0.35, 6.2), WHITE)
	_box(pos + Vector3(-2.56, 2.3, 0), Vector3(0.12, 1.5, 3.4), INK, 0.0, false)
	_box(pos + Vector3(-2.9, 1.55, 0), Vector3(0.8, 0.15, 3.8), WHITE)
	_sign(title, pos + Vector3(-2.7, 3.1, 0), 0.55, WHITE, PI * 0.5)
	_collision_box(pos + Vector3(0, 1.8, 0), Vector3(5, 3.6, 5))

func _parked_car(pos: Vector3, color: Color, angle: float) -> void:
	var b := Basis(Vector3.UP, angle)
	_box(pos + Vector3(0, 0.8, 0), Vector3(2.3, 0.7, 4.5), color, angle)
	_box(pos + b * Vector3(0, 1.35, 0.1), Vector3(1.85, 0.65, 2.3), Color("416478"), angle)
	_box(pos + b * Vector3(0, 1.72, 0.1), Vector3(1.85, 0.13, 2.3), color, angle)
	for x: float in [-1.12, 1.12]:
		for z: float in [-1.4, 1.4]:
			_shape("sphere", pos + b * Vector3(x, 0.44, z), Vector3(0.34, 0.86, 0.86), INK, angle)
	for x: float in [-0.75, 0.75]:
		_box(pos + b * Vector3(x, 0.85, -2.27), Vector3(0.5, 0.28, 0.08), WHITE, angle, false)
	_collision_box(pos + Vector3(0, 0.7, 0), Vector3(2.3, 1.4, 4.5) if absf(angle) < 0.1 else Vector3(4.5, 1.4, 2.3))

func _boat(pos: Vector3, angle: float) -> void:
	var b := Basis(Vector3.UP, angle)
	_box(pos + Vector3(0, 0.5, 0), Vector3(5, 1.3, 12), WHITE, angle)
	_box(pos + b * Vector3(0, 1.5, 0.8), Vector3(3.6, 1.2, 5.8), Color("a9d6d5"), angle)
	_shape("cylinder", pos + Vector3(0, 8, 0), Vector3(0.16, 15, 0.16), WHITE)
	# Stylized sail is a triangle mesh whose silhouette reads at distance.
	var mesh := ImmediateMesh.new()
	mesh.surface_begin(Mesh.PRIMITIVE_TRIANGLES)
	mesh.surface_set_normal(Vector3.RIGHT)
	mesh.surface_add_vertex(Vector3(0, 3, -4.8))
	mesh.surface_add_vertex(Vector3(0, 14.5, 0))
	mesh.surface_add_vertex(Vector3(0, 3, 0))
	mesh.surface_end()
	var sail := MeshInstance3D.new()
	sail.mesh = mesh
	sail.material_override = _material(Color("f7e4c7"))
	sail.position = pos
	sail.rotation.y = angle
	add_child(sail)

func _sign(text: String, pos: Vector3, letter_height: float, color: Color, angle: float = 0.0) -> void:
	var label := Label3D.new()
	label.text = text
	label.font_size = 64
	label.pixel_size = letter_height / 64.0
	label.modulate = color
	label.outline_size = 0
	label.position = pos
	label.rotation.y = angle
	label.no_depth_test = false
	label.shaded = false
	label.double_sided = true
	add_child(label)
