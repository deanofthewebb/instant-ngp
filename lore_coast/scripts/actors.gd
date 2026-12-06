class_name LoreActors
extends RefCounted
## Self-contained, vector-based fan characters and a coastal buggy.
## All actors face -Z and stand on y=0. No colliders are included.

static var _materials: Dictionary = {}
static var _font: Font = null

static func _mat(color: Color, metallic: float = 0.0, roughness: float = 0.55) -> StandardMaterial3D:
	var key: String = color.to_html() + str(metallic) + str(roughness)
	if _materials.has(key):
		return _materials[key] as StandardMaterial3D
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	material.metallic = metallic
	material.roughness = roughness
	_materials[key] = material
	return material

static func _mesh(parent: Node3D, name_text: String, shape: Mesh, position: Vector3, material: Material) -> MeshInstance3D:
	var part := MeshInstance3D.new()
	part.name = name_text
	part.mesh = shape
	part.position = position
	part.material_override = material
	parent.add_child(part)
	return part

static func _box(parent: Node3D, name_text: String, size: Vector3, position: Vector3, color: Color, metallic: float = 0.0) -> MeshInstance3D:
	var shape := BoxMesh.new()
	shape.size = size
	return _mesh(parent, name_text, shape, position, _mat(color, metallic))

static func _sphere(parent: Node3D, name_text: String, radius: float, position: Vector3, color: Color, scale_vector: Vector3 = Vector3.ONE) -> MeshInstance3D:
	var shape := SphereMesh.new()
	shape.radius = radius
	shape.height = radius * 2.0
	shape.radial_segments = 16
	shape.rings = 8
	var part: MeshInstance3D = _mesh(parent, name_text, shape, position, _mat(color, 0.0, 0.38))
	part.scale = scale_vector
	return part

static func _rod(parent: Node3D, name_text: String, a: Vector3, b: Vector3, radius: float, color: Color, metallic: float = 0.0) -> MeshInstance3D:
	var shape := CylinderMesh.new()
	shape.top_radius = radius
	shape.bottom_radius = radius
	shape.height = a.distance_to(b)
	shape.radial_segments = 12
	var part: MeshInstance3D = _mesh(parent, name_text, shape, (a + b) * 0.5, _mat(color, metallic))
	var direction: Vector3 = (b - a).normalized()
	var axis: Vector3 = Vector3.UP.cross(direction)
	if axis.length_squared() > 0.0001:
		part.quaternion = Quaternion(axis.normalized(), Vector3.UP.angle_to(direction))
	elif direction.y < 0.0:
		part.rotation.x = PI
	return part

static func _text(parent: Node3D, text_value: String, height: float, at: Vector3, color: Color, depth: float = 0.12) -> Node3D:
	if _font == null:
		_font = load("res://assets/fonts/CharacterBold.ttf") as Font
	var text_mesh := TextMesh.new()
	text_mesh.font = _font
	text_mesh.text = text_value
	text_mesh.font_size = 96
	text_mesh.pixel_size = 0.02
	text_mesh.depth = depth
	var bounds: AABB = text_mesh.get_aabb()
	var factor: float = height / maxf(bounds.size.y, 0.01)
	var holder := Node3D.new()
	holder.name = "Glyph" + text_value
	holder.position = at
	holder.rotation.y = PI
	holder.scale = Vector3.ONE * factor
	parent.add_child(holder)
	_mesh(holder, "ExtrudedLetter", text_mesh, Vector3(-bounds.get_center().x, -bounds.position.y, 0.0), _mat(color, 0.1, 0.35))
	return holder

static func _eye(parent: Node3D, eye_name: String, at: Vector3, radius: float, pupil_offset: float = 0.0) -> void:
	_sphere(parent, eye_name, radius, at, Color("fffdf5"), Vector3(1.0, 1.12, 0.5))
	_sphere(parent, eye_name + "Pupil", radius * 0.49, at + Vector3(pupil_offset, -radius * 0.03, -radius * 0.48), Color("182633"), Vector3(1.0, 1.12, 0.32))
	_sphere(parent, eye_name + "Shine", radius * 0.15, at + Vector3(pupil_offset - radius * 0.14, radius * 0.19, -radius * 0.66), Color.WHITE, Vector3(1.0, 1.0, 0.32))

static func _mouth(parent: Node3D, at: Vector3, width: float, happy: bool = true) -> void:
	_sphere(parent, "Mouth", width, at, Color("38263b"), Vector3(1.0, 0.42 if happy else 0.25, 0.16))
	_box(parent, "Smile", Vector3(width * 1.48, width * 0.16, 0.03), at + Vector3(0.0, width * 0.15, -0.035), Color("fffbea"))
	if happy:
		_sphere(parent, "Tongue", width * 0.45, at + Vector3(0.0, -width * 0.19, -0.036), Color("f38394"), Vector3(1.0, 0.4, 0.12))

static func create_character(kind: String) -> Node3D:
	var root := Node3D.new()
	root.name = "Character" + kind
	root.set_meta("kind", kind)
	var body := Node3D.new()
	body.name = "Body"
	root.add_child(body)
	var color := Color("f44a53")
	var limb_color := Color("b82b43")
	var limb_x: float = 0.65
	if kind == "A" or kind == "F" or kind == "Digit1":
		color = Color("f34e56") if kind == "A" else Color("282936")
		limb_color = Color("a7283c") if kind == "A" else Color("151923")
		if kind == "Digit1":
			color = Color("4b9edd")
			limb_color = Color("24618d")
			limb_x = 0.48
		_text(body, "1" if kind == "Digit1" else kind, 1.42, Vector3(0, 0.28, 0), color, 0.28)
		if kind == "Digit1":
			# Number Lore-inspired inventor: a slim numeral, distinct from block One.
			_eye(body, "EyeLeft", Vector3(-0.145, 1.26, -0.27), 0.128)
			_eye(body, "EyeRight", Vector3(0.145, 1.26, -0.27), 0.128)
			for x: float in [-0.145, 0.145]:
				var ring := TorusMesh.new()
				ring.inner_radius = 0.12
				ring.outer_radius = 0.16
				ring.rings = 16
				ring.ring_segments = 8
				var goggle: MeshInstance3D = _mesh(body, "InventorGoggle", ring, Vector3(x, 1.26, -0.36), _mat(Color("80e1df"), 0.4))
				goggle.rotation.x = PI * 0.5
			_rod(body, "GoggleBridge", Vector3(-0.025, 1.27, -0.37), Vector3(0.025, 1.27, -0.37), 0.023, Color("ffda88"), 0.4)
			_mouth(body, Vector3(0.02, 0.91, -0.29), 0.13)
			_box(body, "InventorBelt", Vector3(0.43, 0.10, 0.38), Vector3(0.04, 0.63, 0), Color("dbb774"))
			_box(body, "BeltBuckle", Vector3(0.10, 0.07, 0.04), Vector3(0.04, 0.63, -0.22), Color("fff0c0"), 0.4)
		elif kind == "A":
			_eye(body, "EyeLeft", Vector3(-0.19, 1.30, -0.27), 0.155)
			_eye(body, "EyeRight", Vector3(0.19, 1.30, -0.27), 0.155)
			_mouth(body, Vector3(0, 0.86, -0.29), 0.18)
			_rod(body, "BrowLeft", Vector3(-0.31, 1.51, -0.29), Vector3(-0.08, 1.49, -0.29), 0.031, limb_color)
			_rod(body, "BrowRight", Vector3(0.08, 1.49, -0.29), Vector3(0.31, 1.51, -0.29), 0.031, limb_color)
		else:
			_eye(body, "EyeLeft", Vector3(-0.19, 1.38, -0.26), 0.15, 0.015)
			_eye(body, "EyeRight", Vector3(0.15, 1.38, -0.26), 0.15, 0.015)
			_mouth(body, Vector3(-0.12, 1.05, -0.30), 0.16)
			_rod(body, "BrowLeft", Vector3(-0.33, 1.59, -0.30), Vector3(-0.06, 1.55, -0.30), 0.04, Color("10121c"))
			_rod(body, "BrowRight", Vector3(0.03, 1.55, -0.30), Vector3(0.28, 1.62, -0.30), 0.04, Color("10121c"))
	else:
		var count: int = 1
		if kind == "Two":
			count = 2
		elif kind == "Three":
			count = 3
		color = [Color("f04b55"), Color("ff9a32"), Color("f8d448")][count - 1]
		limb_color = [Color("b7243c"), Color("d26720"), Color("d1a120")][count - 1]
		var block_height: float = 1.25 / float(count)
		var width: float = 1.0 if count == 1 else 0.85
		limb_x = width * 0.5 + 0.14
		for i in range(count):
			var y: float = 0.29 + block_height * (float(i) + 0.5)
			_box(body, "Block" + str(i + 1), Vector3(width, block_height - 0.025, 0.55), Vector3(0, y, 0), color.lightened(float(i) * 0.035))
			_box(body, "BlockEdge" + str(i + 1), Vector3(width + 0.025, 0.025, 0.57), Vector3(0, y - block_height * 0.5 + 0.026, 0), limb_color)
		if count == 1:
			_eye(body, "EyeLeft", Vector3(0, 1.08, -0.29), 0.28)
			_mouth(body, Vector3(0, 0.66, -0.30), 0.22)
		else:
			_eye(body, "EyeLeft", Vector3(-0.20, 1.29, -0.30), 0.165)
			_eye(body, "EyeRight", Vector3(0.20, 1.29, -0.30), 0.165)
			_mouth(body, Vector3(0, 0.96, -0.30), 0.18)
		if count == 2:
			# A pair of cheerful round glasses.
			for x: float in [-0.20, 0.20]:
				var ring := TorusMesh.new()
				ring.inner_radius = 0.165
				ring.outer_radius = 0.197
				ring.rings = 16
				ring.ring_segments = 8
				var glasses: MeshInstance3D = _mesh(body, "Glasses", ring, Vector3(x, 1.29, -0.40), _mat(Color("db5139"), 0.2))
				glasses.rotation.x = PI * 0.5
			_rod(body, "Bridge", Vector3(-0.04, 1.32, -0.40), Vector3(0.04, 1.32, -0.40), 0.024, Color("db5139"))
		if count == 3:
			_box(body, "CrownBand", Vector3(0.62, 0.10, 0.40), Vector3(0, 1.60, 0), Color("ffb92c"), 0.45)
			for x: float in [-0.24, 0.0, 0.24]:
				var cone := CylinderMesh.new()
				cone.top_radius = 0.0
				cone.bottom_radius = 0.11
				cone.height = 0.22
				cone.radial_segments = 4
				_mesh(body, "CrownPoint", cone, Vector3(x, 1.73, 0), _mat(Color("ffcf49"), 0.4))
		else:
			_text(body, str(count), 0.25, Vector3(0, 1.63, 0), limb_color, 0.06)
	# Limbs are separate pivots so walk animation remains cheap.
	for side: float in [-1.0, 1.0]:
		var suffix: String = "Left" if side < 0.0 else "Right"
		var arm := Node3D.new()
		arm.name = "Arm" + suffix
		arm.position = Vector3(side * limb_x, 0.91, 0.02)
		body.add_child(arm)
		_rod(arm, "Sleeve", Vector3.ZERO, Vector3(side * 0.12, -0.28, 0), 0.065, limb_color)
		_sphere(arm, "Hand", 0.105, Vector3(side * 0.12, -0.31, 0), color, Vector3(1.0, 1.1, 0.85))
		var leg := Node3D.new()
		leg.name = "Leg" + suffix
		leg.position = Vector3(side * 0.29, 0.29, 0.01)
		body.add_child(leg)
		_rod(leg, "Shin", Vector3.ZERO, Vector3(0, -0.15, 0), 0.075, limb_color)
		_sphere(leg, "Shoe", 0.14, Vector3(0, -0.19, -0.07), limb_color, Vector3(1.0, 0.65, 1.45))
	return root

static func animate_character(root: Node3D, time: float, moving: bool) -> void:
	var body: Node3D = root.get_node_or_null("Body") as Node3D
	if body == null:
		return
	var pace: float = time * (11.0 if moving else 2.5)
	body.position.y = absf(sin(pace)) * 0.07 if moving else sin(pace) * 0.018
	body.rotation.z = sin(pace * 0.5) * (0.045 if moving else 0.012)
	for suffix: String in ["Left", "Right"]:
		var side: float = 1.0 if suffix == "Left" else -1.0
		var arm: Node3D = body.get_node_or_null("Arm" + suffix) as Node3D
		var leg: Node3D = body.get_node_or_null("Leg" + suffix) as Node3D
		if arm != null:
			arm.rotation.x = sin(pace) * side * (0.48 if moving else 0.045)
		if leg != null:
			leg.rotation.x = sin(pace) * -side * (0.42 if moving else 0.0)
	# Brief blink every few seconds, without timers or animation resources.
	var blink: float = 0.12 if fmod(time, 4.8) > 4.65 else 1.0
	for eye_name: String in ["EyeLeft", "EyeRight"]:
		for end: String in ["", "Pupil", "Shine"]:
			var eye: Node3D = body.get_node_or_null(eye_name + end) as Node3D
			if eye != null:
				eye.scale.y = blink * (1.0 if end == "Shine" else 1.12)

static func create_vehicle(color: Color = Color("#ff8e56")) -> Node3D:
	var root := Node3D.new()
	root.name = "CoastBuggy"
	var body := Node3D.new()
	body.name = "Body"
	root.add_child(body)
	var dark := Color("253647")
	var chrome := Color("dce7e5")
	var leather := Color("eacfa4")
	_box(body, "Chassis", Vector3(1.63, 0.24, 3.40), Vector3(0, 0.48, 0), dark)
	_box(body, "Tub", Vector3(1.80, 0.37, 2.35), Vector3(0, 0.77, 0.25), color, 0.22)
	_box(body, "Hood", Vector3(1.75, 0.22, 1.14), Vector3(0, 0.94, -1.12), color.lightened(0.06), 0.28)
	_box(body, "FrontGrille", Vector3(1.3, 0.25, 0.05), Vector3(0, 0.69, -1.73), dark)
	for x: float in [-0.45, -0.30, -0.15, 0.0, 0.15, 0.30, 0.45]:
		_box(body, "GrilleBar", Vector3(0.025, 0.18, 0.035), Vector3(x, 0.69, -1.77), chrome, 0.8)
	_box(body, "HoodStripe", Vector3(0.20, 0.015, 1.09), Vector3(0, 1.059, -1.12), Color("fff8e5"))
	_box(body, "CabinFloor", Vector3(1.41, 0.08, 1.65), Vector3(0, 0.98, 0.35), dark)
	_box(body, "RearDeck", Vector3(1.75, 0.17, 0.52), Vector3(0, 1.0, 1.43), color, 0.2)
	for x: float in [-0.90, 0.90]:
		_box(body, "DoorSill", Vector3(0.12, 0.22, 1.45), Vector3(x, 1.02, 0.3), color.lightened(0.10), 0.25)
		_box(body, "SideStripe", Vector3(0.015, 0.07, 2.04), Vector3(x * 1.01, 0.80, 0.37), Color("fff8e5"))
		_rod(body, "GrabRail", Vector3(x, 1.17, -0.3), Vector3(x, 1.17, 0.65), 0.035, chrome, 0.75)
	# Seating, dashboard, steering wheel and a fitted rollover frame.
	for x: float in [-0.43, 0.43]:
		_box(body, "SeatCushion", Vector3(0.59, 0.16, 0.59), Vector3(x, 1.04, 0.25), leather)
		var seat: MeshInstance3D = _box(body, "SeatBack", Vector3(0.59, 0.55, 0.15), Vector3(x, 1.32, 0.57), leather)
		seat.rotation.x = -0.10
		_box(body, "SeatSeam", Vector3(0.045, 0.43, 0.018), Vector3(x, 1.31, 0.48), Color("cfaa82"))
		_box(body, "Headrest", Vector3(0.32, 0.16, 0.15), Vector3(x, 1.66, 0.62), leather)
	_box(body, "Dashboard", Vector3(1.48, 0.20, 0.20), Vector3(0, 1.20, -0.39), dark)
	var steering := TorusMesh.new()
	steering.inner_radius = 0.14
	steering.outer_radius = 0.18
	steering.rings = 16
	steering.ring_segments = 8
	var steering_node: MeshInstance3D = _mesh(body, "SteeringWheel", steering, Vector3(-0.43, 1.36, -0.17), _mat(dark))
	steering_node.rotation.x = 0.7
	_rod(body, "SteeringColumn", Vector3(-0.43, 1.20, -0.40), Vector3(-0.43, 1.34, -0.17), 0.035, chrome, 0.8)
	for x: float in [-0.76, 0.76]:
		_rod(body, "WindscreenPillar", Vector3(x, 1.1, -0.60), Vector3(x, 1.75, -0.38), 0.045, chrome, 0.7)
		_rod(body, "RollBar", Vector3(x, 1.03, 0.94), Vector3(x, 1.93, 0.94), 0.055, dark, 0.3)
		_rod(body, "RollBrace", Vector3(x, 1.90, 0.94), Vector3(x, 1.06, 1.52), 0.04, dark)
	_rod(body, "WindscreenTop", Vector3(-0.76, 1.75, -0.38), Vector3(0.76, 1.75, -0.38), 0.045, chrome, 0.7)
	_rod(body, "RollBarTop", Vector3(-0.76, 1.93, 0.94), Vector3(0.76, 1.93, 0.94), 0.055, dark)
	var windshield_material := StandardMaterial3D.new()
	windshield_material.albedo_color = Color(0.50, 0.84, 0.91, 0.28)
	windshield_material.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	windshield_material.roughness = 0.15
	windshield_material.cull_mode = BaseMaterial3D.CULL_DISABLED
	var windshield_shape := BoxMesh.new()
	windshield_shape.size = Vector3(1.42, 0.60, 0.018)
	var windshield: MeshInstance3D = _mesh(body, "Windscreen", windshield_shape, Vector3(0, 1.43, -0.49), windshield_material)
	windshield.rotation.x = -0.33
	# Wheels rotate around local X. The factory leaves hubs separate for simple animation.
	for x: float in [-0.96, 0.96]:
		for z: float in [-1.10, 1.12]:
			var wheel := Node3D.new()
			wheel.name = ("Front" if z < 0 else "Rear") + ("LeftWheel" if x < 0 else "RightWheel")
			wheel.position = Vector3(x, 0.43, z)
			root.add_child(wheel)
			var tire := CylinderMesh.new()
			tire.top_radius = 0.43
			tire.bottom_radius = 0.43
			tire.height = 0.31
			tire.radial_segments = 20
			var tire_node: MeshInstance3D = _mesh(wheel, "Tire", tire, Vector3.ZERO, _mat(Color("222c36")))
			tire_node.rotation.z = PI * 0.5
			var hub := CylinderMesh.new()
			hub.top_radius = 0.24
			hub.bottom_radius = 0.24
			hub.height = 0.33
			hub.radial_segments = 16
			var hub_node: MeshInstance3D = _mesh(wheel, "Alloy", hub, Vector3.ZERO, _mat(chrome, 0.75, 0.24))
			hub_node.rotation.z = PI * 0.5
			_sphere(wheel, "AxleCap", 0.10, Vector3(signf(x) * 0.18, 0, 0), color, Vector3(0.3, 1, 1))
			for spoke in range(5):
				var angle: float = float(spoke) * TAU / 5.0
				_rod(wheel, "Spoke", Vector3(signf(x) * 0.175, 0, 0), Vector3(signf(x) * 0.175, sin(angle) * 0.20, cos(angle) * 0.20), 0.026, dark)
			_box(body, "WheelArch", Vector3(0.35, 0.11, 1.02), Vector3(x * 0.96, 0.92, z), color, 0.25)
	for x: float in [-0.64, 0.64]:
		_sphere(body, "HeadlightHousing", 0.19, Vector3(x, 0.94, -1.69), chrome, Vector3(1, 1, 0.45))
		_sphere(body, "Headlight", 0.15, Vector3(x, 0.94, -1.78), Color("fff4c2"), Vector3(1, 1, 0.22))
		_box(body, "TailLight", Vector3(0.23, 0.15, 0.04), Vector3(x, 0.92, 1.72), Color("ff5161"))
		_box(body, "Mirror", Vector3(0.19, 0.13, 0.09), Vector3(x * 1.55, 1.45, -0.41), color, 0.3)
	for z: float in [-1.84, 1.80]:
		_rod(body, "Bumper", Vector3(-0.83, 0.60, z), Vector3(0.83, 0.60, z), 0.075, chrome, 0.7)
	_box(body, "RearPlate", Vector3(0.50, 0.19, 0.02), Vector3(0, 0.76, 1.77), Color("fff4d9"))
	return root

static func animate_vehicle(root: Node3D, distance: float, steering: float) -> void:
	for name_text: String in ["FrontLeftWheel", "FrontRightWheel", "RearLeftWheel", "RearRightWheel"]:
		var wheel: Node3D = root.get_node_or_null(name_text) as Node3D
		if wheel != null:
			wheel.rotation.x = distance / 0.43
			wheel.rotation.y = steering * 0.32 if name_text.begins_with("Front") else 0.0
