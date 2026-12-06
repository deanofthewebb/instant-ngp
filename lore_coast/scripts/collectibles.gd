class_name CoastCollectibles
extends RefCounted
## Twelve readable, self-contained keepsakes. IDs match the collection album.
## Roots are centered at their visual origin and face -Z. The caller owns bob/spin.
## Meshes, fonts, and materials are cached; no per-token lights or external assets.

const NAMES: Array[String] = [
	"Scarlet A", "Friendly F", "Golden Z", "Letter Star",
	"Number One", "Twin Blocks", "Triple Crown", "Lucky Seven",
	"Ocean Shell", "Boardwalk Board", "Harbor Anchor", "Sunset Compass"
]
const COLORS: Array[Color] = [
	Color("f45c68"), Color("687ac7"), Color("f6c957"), Color("61d7b7"),
	Color("f66a5d"), Color("ffaa55"), Color("ffda65"), Color("b382ef"),
	Color("f5a0b1"), Color("55d6d1"), Color("4a8cbd"), Color("ffc27a")
]
const GOLD := Color("ffd98a")
const INK := Color("334c68")
const CREAM := Color("fff7dc")

static var _materials: Dictionary = {}
static var _meshes: Dictionary = {}
static var _font: Font

static func create_token(index: int) -> Node3D:
	assert(index >= 0 and index < NAMES.size(), "Keepsake index must be 0–11")
	var root := Node3D.new()
	root.name = "Keepsake" + str(index)
	root.set_meta("id", index)
	root.set_meta("keepsake_name", NAMES[index])
	match index:
		0: _letter(root, "A", COLORS[index], Color("a93158"))
		1: _letter(root, "F", COLORS[index], Color("344379"))
		2: _letter(root, "Z", COLORS[index], Color("bd7b31"))
		3: _letter_star(root)
		4: _number_one(root)
		5: _twin_blocks(root)
		6: _crown(root)
		7: _letter(root, "7", COLORS[index], Color("69519d"))
		8: _shell(root)
		9: _surfboard(root)
		10: _anchor(root)
		11: _compass(root)
	return root

static func _material(color: Color, metallic: float = 0.28) -> StandardMaterial3D:
	var key: String = color.to_html() + str(metallic)
	if _materials.has(key):
		return _materials[key] as StandardMaterial3D
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	material.metallic = metallic
	material.roughness = 0.3
	material.emission_enabled = true
	material.emission = color
	material.emission_energy_multiplier = 0.12
	material.cull_mode = BaseMaterial3D.CULL_DISABLED
	_materials[key] = material
	return material

static func _add(parent: Node3D, title: String, mesh: Mesh, at: Vector3, color: Color, metallic: float = 0.28) -> MeshInstance3D:
	var item := MeshInstance3D.new()
	item.name = title
	item.mesh = mesh
	item.material_override = _material(color, metallic)
	item.position = at
	item.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(item)
	return item

static func _triangle(surface: SurfaceTool, a: Vector3, b: Vector3, c: Vector3, normal: Vector3) -> void:
	# Godot's front faces use clockwise winding; keep it aligned with our normals.
	for point: Vector3 in [a, c, b]:
		surface.set_normal(normal)
		surface.add_vertex(point)

static func _prism(points: PackedVector2Array, depth: float) -> ArrayMesh:
	var key: String = "prism" + str(points) + str(depth)
	if _meshes.has(key):
		return _meshes[key] as ArrayMesh
	var triangles: PackedInt32Array = Geometry2D.triangulate_polygon(points)
	var surface := SurfaceTool.new()
	surface.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in range(0, triangles.size(), 3):
		var a: Vector2 = points[triangles[i]]
		var b: Vector2 = points[triangles[i + 1]]
		var c: Vector2 = points[triangles[i + 2]]
		_triangle(surface, Vector3(a.x,a.y,-depth/2), Vector3(c.x,c.y,-depth/2), Vector3(b.x,b.y,-depth/2), Vector3.FORWARD)
		_triangle(surface, Vector3(a.x,a.y,depth/2), Vector3(b.x,b.y,depth/2), Vector3(c.x,c.y,depth/2), Vector3.BACK)
	for i in range(points.size()):
		var a: Vector2 = points[i]
		var b: Vector2 = points[(i + 1) % points.size()]
		var normal := Vector3(b.y-a.y, a.x-b.x, 0).normalized()
		var front_a := Vector3(a.x,a.y,-depth/2)
		var front_b := Vector3(b.x,b.y,-depth/2)
		var back_a := Vector3(a.x,a.y,depth/2)
		var back_b := Vector3(b.x,b.y,depth/2)
		_triangle(surface, front_a, front_b, back_b, normal)
		_triangle(surface, front_a, back_b, back_a, normal)
	var mesh: ArrayMesh = surface.commit()
	_meshes[key] = mesh
	return mesh

static func _emblem(parent: Node3D, title: String, points: PackedVector2Array, color: Color, outline: Color = GOLD, depth: float = 0.18) -> void:
	var rim: MeshInstance3D = _add(parent, title + "Rim", _prism(points,depth), Vector3.ZERO, outline, 0.55)
	rim.scale = Vector3(1.075,1.075,1.0)
	_add(parent, title + "Face", _prism(points,depth*0.82), Vector3(0,0,-depth*0.22), color)
	# A matching reverse face keeps rotating objects attractive from both sides.
	_add(parent, title + "Reverse", _prism(points,depth*0.50), Vector3(0,0,depth*0.3), color.darkened(0.06))

static func _glyph_mesh(text: String) -> TextMesh:
	var key: String = "glyph" + text
	if _meshes.has(key):
		return _meshes[key] as TextMesh
	if _font == null:
		_font = load("res://assets/fonts/CharacterBold.ttf") as Font
	var mesh := TextMesh.new()
	mesh.font = _font
	mesh.text = text
	mesh.font_size = 96
	mesh.pixel_size = 0.018
	mesh.depth = 0.16
	_meshes[key] = mesh
	return mesh

static func _glyph(parent: Node3D, text: String, height: float, at: Vector3, color: Color, outline: Color = Color.TRANSPARENT) -> void:
	var mesh: TextMesh = _glyph_mesh(text)
	var bounds: AABB = mesh.get_aabb()
	var factor: float = height / maxf(bounds.size.y,0.01)
	var holder := Node3D.new()
	holder.name = "Glyph" + text
	holder.position = at
	holder.rotation.y = PI
	holder.scale = Vector3.ONE * factor
	parent.add_child(holder)
	var center: Vector3 = bounds.get_center()
	if outline.a > 0.0:
		var back: MeshInstance3D = _add(holder, "EnamelRim", mesh, Vector3(-center.x*1.075,-center.y*1.075,-0.035), outline,0.5)
		back.scale = Vector3(1.075,1.075,1.0)
	_add(holder, "GlyphFace", mesh, Vector3(-center.x,-center.y,0.035), color)

static func _circle(radius: float, segments: int = 24) -> PackedVector2Array:
	var points := PackedVector2Array()
	for i in range(segments):
		var angle: float = TAU * float(i) / float(segments)
		points.append(Vector2(cos(angle),sin(angle))*radius)
	return points

static func _star(radius: float, inside: float, tips: int = 5) -> PackedVector2Array:
	var points := PackedVector2Array()
	for i in range(tips*2):
		var angle: float = PI/2 + float(i)*PI/float(tips)
		points.append(Vector2(cos(angle),sin(angle))*(radius if i%2 == 0 else inside))
	return points

static func _sphere(parent: Node3D, title: String, at: Vector3, radius: float, color: Color, size: Vector3 = Vector3.ONE) -> void:
	var key: String = "sphere" + str(radius)
	if not _meshes.has(key):
		var shape := SphereMesh.new()
		shape.radius = radius
		shape.height = radius*2
		shape.radial_segments = 12
		shape.rings = 6
		_meshes[key] = shape
	var part: MeshInstance3D = _add(parent,title,_meshes[key] as Mesh,at,color)
	part.scale = size

static func _rod(parent: Node3D, title: String, a: Vector3, b: Vector3, radius: float, color: Color) -> void:
	var length: float = a.distance_to(b)
	var key: String = "rod" + str(length) + str(radius)
	if not _meshes.has(key):
		var shape := CylinderMesh.new()
		shape.top_radius = radius
		shape.bottom_radius = radius
		shape.height = length
		shape.radial_segments = 10
		_meshes[key] = shape
	var part: MeshInstance3D = _add(parent,title,_meshes[key] as Mesh,(a+b)*0.5,color)
	var direction: Vector3 = (b-a).normalized()
	var axis: Vector3 = Vector3.UP.cross(direction)
	if axis.length_squared()>0.0001:
		part.quaternion = Quaternion(axis.normalized(),Vector3.UP.angle_to(direction))
	elif direction.y<0:
		part.rotation.x = PI

static func _ring(parent: Node3D, at: Vector3, radius: float, thickness: float, color: Color) -> void:
	var key: String = "ring" + str(radius) + str(thickness)
	if not _meshes.has(key):
		var shape := TorusMesh.new()
		shape.inner_radius = radius-thickness
		shape.outer_radius = radius
		shape.rings = 24
		shape.ring_segments = 8
		_meshes[key] = shape
	var ring: MeshInstance3D = _add(parent,"PolishedLoop",_meshes[key] as Mesh,at,color,0.55)
	ring.rotation.x = PI/2

static func _letter(parent: Node3D, text: String, color: Color, edge: Color) -> void:
	_glyph(parent,text,1.12,Vector3.ZERO,color,edge)
	var glint: MeshInstance3D = _add(parent,"EnamelGlint",_prism(_star(0.11,0.036,4),0.04),Vector3(0.43,0.47,-0.20),CREAM)
	glint.rotation.z = 0.2

static func _letter_star(parent: Node3D) -> void:
	_emblem(parent,"LetterStar",_star(0.61,0.29),COLORS[3],Color("287f79"),0.18)
	_glyph(parent,"L",0.48,Vector3(0,-0.035,-0.18),CREAM)
	_sphere(parent,"GoldPin",Vector3(0,0.43,-0.20),0.045,GOLD)

static func _number_one(parent: Node3D) -> void:
	# Scalloped racing badge, distinct from the letters and blocks.
	var points := PackedVector2Array()
	for i in range(24):
		var angle: float = TAU * float(i)/24.0
		points.append(Vector2(cos(angle),sin(angle))*(0.53 if i%2==0 else 0.47))
	_emblem(parent,"OneMedal",points,COLORS[4],Color("a83f4b"),0.17)
	_glyph(parent,"1",0.67,Vector3(0,0.02,-0.19),CREAM)
	var ribbon := PackedVector2Array([Vector2(-0.32,-0.22),Vector2(0.32,-0.22),Vector2(0.40,-0.64),Vector2(0,-0.52),Vector2(-0.40,-0.64)])
	_add(parent,"AwardRibbon",_prism(ribbon,0.09),Vector3(0,0,0.05),GOLD)

static func _twin_blocks(parent: Node3D) -> void:
	var square := PackedVector2Array([Vector2(-0.33,-0.29),Vector2(0.33,-0.29),Vector2(0.33,0.29),Vector2(-0.33,0.29)])
	for i in range(2):
		var block := Node3D.new()
		block.name = "CountingBlock"+str(i+1)
		block.position = Vector3(-0.10 if i==0 else 0.10, -0.31 if i==0 else 0.31,0)
		block.rotation.z = -0.06 if i==0 else 0.06
		parent.add_child(block)
		_emblem(block,"Block",square,COLORS[5].lightened(float(i)*0.08),Color("b9632d"),0.30)
		if i==0:
			_sphere(block,"CountingPip",Vector3(0,0,-0.24),0.092,CREAM,Vector3(1,1,0.28))
		else:
			for x: float in [-0.15,0.15]:
				_sphere(block,"CountingPip",Vector3(x,0,-0.24),0.075,CREAM,Vector3(1,1,0.28))

static func _crown(parent: Node3D) -> void:
	var points := PackedVector2Array([Vector2(-0.48,-0.35),Vector2(0.48,-0.35),Vector2(0.60,0.36),Vector2(0.23,0.12),Vector2(0,0.58),Vector2(-0.23,0.12),Vector2(-0.60,0.36)])
	_emblem(parent,"TripleCrown",points,COLORS[6],Color("c58b39"),0.22)
	_rod(parent,"CrownBand",Vector3(-0.45,-0.20,-0.21),Vector3(0.45,-0.20,-0.21),0.06,CREAM)
	for i in range(3):
		var gem: MeshInstance3D = _add(parent,"CrownGem",_prism(_star(0.12,0.072,4),0.07),Vector3((float(i)-1)*0.28,-0.04,-0.22),[Color("ed6d89"),Color("5bcbbb"),Color("8b86db")][i])
		gem.rotation.z = PI/4
	for point: Vector2 in [Vector2(-0.60,0.36),Vector2(0,0.58),Vector2(0.60,0.36)]:
		_sphere(parent,"CrownPearl",Vector3(point.x,point.y,0),0.065,CREAM)

static func _shell(parent: Node3D) -> void:
	var points := PackedVector2Array([Vector2(-0.19,-0.48),Vector2(0.19,-0.48),Vector2(0.59,-0.04),Vector2(0.61,0.19),Vector2(0.48,0.38),Vector2(0.30,0.50),Vector2(0,0.56),Vector2(-0.30,0.50),Vector2(-0.48,0.38),Vector2(-0.61,0.19),Vector2(-0.59,-0.04)])
	_emblem(parent,"ScallopShell",points,COLORS[8],Color("bc637e"),0.17)
	for x: float in [-0.46,-0.25,0.0,0.25,0.46]:
		var top_y: float = 0.48-absf(x)*0.32
		_rod(parent,"ShellRidge",Vector3(x*0.16,-0.38,-0.18),Vector3(x,top_y,-0.18),0.026,Color("ffe0ce"))
	_sphere(parent,"HiddenPearl",Vector3(0,-0.37,-0.24),0.12,CREAM,Vector3(1,0.85,0.65))

static func _surfboard(parent: Node3D) -> void:
	var points := PackedVector2Array([Vector2(0,-0.66),Vector2(0.20,-0.56),Vector2(0.29,-0.27),Vector2(0.30,0.13),Vector2(0.23,0.43),Vector2(0,0.68),Vector2(-0.23,0.43),Vector2(-0.30,0.13),Vector2(-0.29,-0.27),Vector2(-0.20,-0.56)])
	var board := Node3D.new()
	board.name = "Surfboard"
	board.rotation.z = -0.17
	parent.add_child(board)
	_emblem(board,"Board",points,COLORS[9],Color("267a91"),0.15)
	var stripe := PackedVector2Array([Vector2(-0.05,-0.57),Vector2(0.05,-0.57),Vector2(0.05,0.56),Vector2(0,0.63),Vector2(-0.05,0.56)])
	_add(board,"CreamRacingStripe",_prism(stripe,0.018),Vector3(0,0,-0.13),CREAM)
	var wave := PackedVector2Array([Vector2(-0.25,-0.19),Vector2(0.26,0.06),Vector2(0.28,0.22),Vector2(-0.28,-0.04)])
	_add(board,"CoralWave",_prism(wave,0.022),Vector3(0,0,-0.15),Color("ff9474"))
	_sphere(board,"BoardLogo",Vector3(0,0.38,-0.15),0.09,GOLD,Vector3(1,1,0.3))
	# Real depth: the back fin is visible while the board spins.
	var fin := PackedVector2Array([Vector2(-0.06,-0.14),Vector2(0.06,-0.14),Vector2(0.10,0.18)])
	var fin_node: MeshInstance3D = _add(board,"Fin",_prism(fin,0.05),Vector3(0,-0.39,0.18),INK)
	fin_node.rotation.y = PI/2

static func _anchor(parent: Node3D) -> void:
	_ring(parent,Vector3(0,0.48,0),0.19,0.065,GOLD)
	_rod(parent,"AnchorShaft",Vector3(0,0.35,0),Vector3(0,-0.50,0),0.085,COLORS[10])
	_rod(parent,"AnchorStock",Vector3(-0.33,0.18,0),Vector3(0.33,0.18,0),0.065,GOLD)
	for side: float in [-1.0,1.0]:
		_rod(parent,"AnchorArm",Vector3(0,-0.48,0),Vector3(side*0.28,-0.38,0),0.085,COLORS[10])
		_rod(parent,"AnchorArm",Vector3(side*0.28,-0.38,0),Vector3(side*0.46,-0.15,0),0.085,COLORS[10])
		var fluke := PackedVector2Array([Vector2(side*0.34,-0.18),Vector2(side*0.57,-0.26),Vector2(side*0.52,0.05)])
		_add(parent,"AnchorFluke",_prism(fluke,0.18),Vector3.ZERO,GOLD,0.5)
		_sphere(parent,"StockCap",Vector3(side*0.33,0.18,0),0.08,GOLD)
	_sphere(parent,"AnchorRivet",Vector3(0,0.18,-0.095),0.05,CREAM,Vector3(1,1,0.4))

static func _compass(parent: Node3D) -> void:
	_ring(parent,Vector3.ZERO,0.47,0.042,Color("bd8046"))
	_emblem(parent,"CompassRose",_star(0.64,0.19,4),COLORS[11],Color("935c3c"),0.17)
	var north := PackedVector2Array([Vector2(0,0.57),Vector2(-0.12,0.12),Vector2(0,0)])
	_add(parent,"NorthNeedle",_prism(north,0.03),Vector3(0,0,-0.16),Color("f16a74"))
	var south := PackedVector2Array([Vector2(0,-0.57),Vector2(0.12,-0.12),Vector2(0,0)])
	_add(parent,"SouthNeedle",_prism(south,0.03),Vector3(0,0,-0.16),Color("69cfbf"))
	for x: float in [-0.29,0.29]:
		for y: float in [-0.29,0.29]:
			_sphere(parent,"DirectionPoint",Vector3(x,y,-0.01),0.038,CREAM)
	_sphere(parent,"CompassJewel",Vector3(0,0,-0.19),0.115,CREAM,Vector3(1,1,0.55))
