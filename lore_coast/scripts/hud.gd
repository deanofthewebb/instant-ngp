class_name CoastHUD
extends CanvasLayer
## iPad-first interface. All coordinates are scaled from a 1280-point canvas.
## Touch movement is joystick (x right, y backwards); consume/reset look_delta each frame.

signal start_requested
signal interact_requested
signal jump_requested
signal sprint_changed(active: bool)
signal pause_requested
signal resume_requested
signal reset_requested
signal character_selected(kind: String)
signal album_requested
signal motion_changed(reduced: bool)
signal map_requested
signal sound_toggled(enabled: bool)

const INK := Color("172c40")
const PAPER := Color("fff6e7")
const CORAL := Color("f58666")
const MINT := Color("90dfca")
const MUTED := Color("b7c6cd")

var joystick := Vector2.ZERO
var look_delta := Vector2.ZERO
var touch_active := false
var _canvas: Control
var _game: Control
var _title: Control
var _title_panel: Panel
var _start_button: Button
var _title_location: Label
var _brand: Label
var _district: Label
var _mission: Label
var _hint: Label
var _speed: Label
var _mission_panel: Panel
var _stick: Thumbstick
var _action: Button
var _jump: Button
var _boost: Button
var _map_button: Button
var _album_button: Button
var _motion: Button
var _pause_button: Button
var _minimap: CoastMap
var _map_frame: Panel
var _map_overlay: Control
var _large_map: CoastMap
var _map_panel: Panel
var _pause: Control
var _pause_panel: Panel
var _reset: Button
var _sound: Button
var _dialogue: Panel
var _dialogue_speaker: Label
var _dialogue_text: Label
var _toast: Panel
var _toast_label: Label
var _completion: Control
var _completion_panel: Panel
var _character_buttons: Dictionary = {}
var _selected_character := "A"
var _dialogue_time := 0.0
var _toast_time := 0.0
var _game_active := false
var _reset_armed := false
var _look_finger := -1
var _canvas_height := 800.0
var _exclusions: Array[Control] = []

class Thumbstick extends Control:
	signal changed(value: Vector2)
	var value := Vector2.ZERO
	var finger := -1
	var mouse_drag := false
	var active := false
	func _ready() -> void:
		mouse_filter = Control.MOUSE_FILTER_IGNORE
		set_process_input(true)
	func _draw() -> void:
		var center := size * 0.5
		draw_circle(center, 76.0, Color(0.08, 0.17, 0.23, 0.24))
		draw_arc(center, 75.0, 0.0, TAU, 80, Color(1, 0.97, 0.9, 0.32), 1.5, true)
		draw_circle(center, 53.0, Color(1, 1, 1, 0.04))
		for offset: Vector2 in [Vector2(0, -59), Vector2(59, 0), Vector2(0, 59), Vector2(-59, 0)]:
			draw_circle(center + offset, 2.0, Color(1, 0.97, 0.9, 0.38))
		draw_circle(center + value * 46.0 + Vector2(0, 3), 29.0, Color(0.04, 0.09, 0.14, 0.22))
		draw_circle(center + value * 46.0, 29.0, Color(0.98, 0.96, 0.89, 0.86 if active else 0.68))
		draw_circle(center + value * 46.0, 5.0, Color(0.12, 0.26, 0.31, 0.2))
	func _local_point(point: Vector2) -> Vector2:
		return get_global_transform_with_canvas().affine_inverse() * point
	func _set_value(point: Vector2) -> void:
		value = ((_local_point(point) - size * 0.5) / 56.0).limit_length(1.0)
		if value.length() < 0.08:
			value = Vector2.ZERO
		changed.emit(value)
		queue_redraw()
	func clear() -> void:
		finger = -1
		mouse_drag = false
		active = false
		value = Vector2.ZERO
		changed.emit(value)
		queue_redraw()
	func _input(event: InputEvent) -> void:
		if not is_visible_in_tree():
			return
		if event is InputEventScreenTouch:
			if event.pressed and finger == -1 and _local_point(event.position).distance_to(size * 0.5) < 90.0:
				finger = event.index
				active = true
				_set_value(event.position)
				get_viewport().set_input_as_handled()
			elif not event.pressed and finger == event.index:
				clear()
				get_viewport().set_input_as_handled()
		elif event is InputEventScreenDrag and event.index == finger:
			_set_value(event.position)
			get_viewport().set_input_as_handled()
		elif event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT:
			if event.pressed and _local_point(event.position).distance_to(size * 0.5) < 90.0:
				mouse_drag = true
				active = true
				_set_value(event.position)
				get_viewport().set_input_as_handled()
			elif not event.pressed and mouse_drag:
				clear()
				get_viewport().set_input_as_handled()
		elif event is InputEventMouseMotion and mouse_drag:
			_set_value(event.position)
			get_viewport().set_input_as_handled()

class CoastMap extends Control:
	var player_pos := Vector3.ZERO
	var heading := 0.0
	var markers: Array = []
	var expanded := false
	func _ready() -> void:
		mouse_filter = Control.MOUSE_FILTER_IGNORE
	func _point(pos: Vector3) -> Vector2:
		return Vector2((pos.x + 160.0) / 320.0, (pos.z + 175.0) / 350.0) * size
	func _draw() -> void:
		var k := size.x / 180.0
		draw_style_box(_box(Color("237786"), 12), Rect2(Vector2.ZERO, size))
		var land := Rect2(_point(Vector3(-149, 0, -159)), _point(Vector3(149, 0, 159)) - _point(Vector3(-149, 0, -159)))
		draw_rect(land, Color("a4c5ad"))
		draw_rect(Rect2(_point(Vector3(121, 0, -159)), Vector2(14.0 * k, land.size.y)), Color("e3d3a7"))
		for x: float in [-140.0, -88.0, 8.0]:
			for z: float in [-147.0, -85.0, 9.0, 105.0]:
				var bpos := _point(Vector3(x, 0, z))
				var bsize := Vector2(33.0 / 320.0, 32.0 / 350.0) * size
				draw_style_box(_box(Color("86a9a1"), int(maxf(k, 1.0))), Rect2(bpos, bsize))
		for x: float in [-96.0, 0.0, 96.0]:
			draw_line(_point(Vector3(x, 0, -157)), _point(Vector3(x, 0, 157)), Color("f4e4ba"), maxf(3.8 * k, 2.0), true)
		for z: float in [-96.0, 0.0, 96.0]:
			draw_line(_point(Vector3(-149, 0, z)), _point(Vector3(147, 0, z)), Color("f4e4ba"), maxf(3.8 * k, 2.0), true)
		draw_rect(Rect2(_point(Vector3(-32, 0, -32)), Vector2(64.0 / 320.0, 64.0 / 350.0) * size), Color("ded8ad"))
		for marker: Dictionary in markers:
			var mpos: Vector3 = marker.get("position", Vector3.ZERO)
			var col: Color = marker.get("color", Color("ffbb69"))
			if marker.get("target", false):
				var point := _point(mpos)
				var radius := maxf(4 * k, 3)
				draw_colored_polygon(PackedVector2Array([point+Vector2.UP*radius, point+Vector2.RIGHT*radius, point+Vector2.DOWN*radius, point+Vector2.LEFT*radius]), Color("ab4e28"))
				continue
			draw_circle(_point(mpos), maxf(2.8 * k, 2.0), Color("233c4b"))
			draw_circle(_point(mpos), maxf(1.8 * k, 1.5), col)
		var player := _point(player_pos)
		draw_circle(player, 7.0 * k, Color(0.1, 0.2, 0.25, 0.23))
		var forward := Vector2(-sin(heading), -cos(heading))
		var side := forward.orthogonal()
		var arrow := PackedVector2Array([player + forward * 6.5 * k, player - forward * 4.0 * k + side * 4.0 * k, player - forward * 2.0 * k, player - forward * 4.0 * k - side * 4.0 * k])
		draw_colored_polygon(arrow, Color("fff8e8"))
		draw_polyline(PackedVector2Array([arrow[0], arrow[1], arrow[2], arrow[3], arrow[0]]), Color("163b4c"), maxf(1.0, k), true)
		if expanded:
			var font := ThemeDB.fallback_font
			draw_string(font, _point(Vector3(-85, 0, -125)), "PALM HEIGHTS", HORIZONTAL_ALIGNMENT_LEFT, -1, 13, Color("2d555f"))
			draw_string(font, _point(Vector3(-29, 0, 44)), "LORE SQUARE", HORIZONTAL_ALIGNMENT_LEFT, -1, 13, Color("2d555f"))
			draw_string(font, _point(Vector3(90, 0, 135)), "THE BEACH", HORIZONTAL_ALIGNMENT_LEFT, -1, 13, Color("2d555f"))
	static func _box(color: Color, radius: int) -> StyleBoxFlat:
		var box := StyleBoxFlat.new()
		box.bg_color = color
		box.set_corner_radius_all(radius)
		return box

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	layer = 10
	_canvas = Control.new()
	_canvas.name = "CoastInterface"
	_canvas.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(_canvas)
	_build_game()
	_build_title()
	_build_map()
	_build_pause()
	_build_dialogue()
	_build_toast()
	_build_completion()
	get_viewport().size_changed.connect(_layout)
	_layout()
	show_title()

func _base_control(parent: Node) -> Control:
	var node := Control.new()
	node.mouse_filter = Control.MOUSE_FILTER_IGNORE
	parent.add_child(node)
	return node

func _panel(parent: Node, color: Color, radius: int = 20) -> Panel:
	var panel := Panel.new()
	panel.mouse_filter = Control.MOUSE_FILTER_IGNORE
	panel.add_theme_stylebox_override("panel", _style(color, radius))
	parent.add_child(panel)
	return panel

func _style(color: Color, radius: int = 16, border: Color = Color.TRANSPARENT) -> StyleBoxFlat:
	var style := StyleBoxFlat.new()
	style.bg_color = color
	style.set_corner_radius_all(radius)
	if border.a > 0.0:
		style.border_color = border
		style.set_border_width_all(1)
	return style

func _label(parent: Node, text: String, font_size: int, color: Color = PAPER) -> Label:
	var label := Label.new()
	label.text = text
	label.add_theme_color_override("font_color", color)
	label.add_theme_font_size_override("font_size", font_size)
	label.mouse_filter = Control.MOUSE_FILTER_IGNORE
	parent.add_child(label)
	return label

func _button(parent: Node, text: String, color: Color = PAPER, text_color: Color = INK, font_size: int = 18, radius: int = 16) -> Button:
	var button := Button.new()
	button.text = text
	button.mouse_filter = Control.MOUSE_FILTER_STOP
	button.focus_mode = Control.FOCUS_NONE
	button.add_theme_font_size_override("font_size", font_size)
	button.add_theme_color_override("font_color", text_color)
	button.add_theme_color_override("font_hover_color", text_color)
	button.add_theme_color_override("font_pressed_color", text_color)
	button.add_theme_color_override("font_focus_color", text_color)
	button.add_theme_stylebox_override("normal", _style(color, radius))
	button.add_theme_stylebox_override("hover", _style(color.lightened(0.10), radius))
	button.add_theme_stylebox_override("pressed", _style(color.darkened(0.13), radius))
	button.add_theme_stylebox_override("focus", _style(color, radius, MINT))
	parent.add_child(button)
	return button

func _place(control: Control, x: float, y: float, w: float, h: float) -> void:
	control.position = Vector2(x, y)
	control.size = Vector2(w, h)

func _build_game() -> void:
	_game = _base_control(_canvas)
	_brand = _label(_game, "LORE COAST", 24)
	_brand.add_theme_color_override("font_shadow_color", Color(0.04, 0.1, 0.15, 0.45))
	_brand.add_theme_constant_override("shadow_offset_y", 2)
	_district = _label(_game, "LORE SQUARE", 13, Color("e7efdc"))
	_album_button = _button(_game, "ALBUM   0 / 12", MINT, INK, 16, 22)
	_place(_album_button, 896, 26, 169, 46)
	_album_button.pressed.connect(func() -> void: album_requested.emit())
	_map_button = _button(_game, "MAP", Color(0.08, 0.17, 0.24, 0.85), PAPER, 15, 22)
	_map_button.pressed.connect(func() -> void: map_requested.emit())
	_place(_map_button, 1080, 26, 76, 46)
	_pause_button = _button(_game, "Ⅱ", Color(0.08, 0.17, 0.24, 0.85), PAPER, 22, 22)
	_pause_button.pressed.connect(func() -> void: pause_requested.emit())
	_place(_pause_button, 1170, 26, 62, 46)
	_map_frame = _panel(_game, Color(0.08, 0.17, 0.24, 0.84), 18)
	_place(_map_frame, 1050, 88, 182, 200)
	_minimap = CoastMap.new()
	_map_frame.add_child(_minimap)
	_place(_minimap, 8, 8, 166, 171)
	var north := _label(_map_frame, "N  ↑                 LORE COAST", 9, Color("e5e7cb"))
	_place(north, 12, 179, 165, 18)
	_stick = Thumbstick.new()
	_game.add_child(_stick)
	_stick.changed.connect(func(value: Vector2) -> void: joystick = value)
	var move_hint := _label(_stick, "MOVE  ·  WASD", 11, Color(1, 0.97, 0.9, 0.72))
	_place(move_hint, 29, 157, 140, 20)
	_action = _button(_game, "ACTION\nE", CORAL, INK, 19, 54)
	_action.pressed.connect(func() -> void: interact_requested.emit())
	_jump = _button(_game, "JUMP\nSPACE", Color(0.98, 0.97, 0.91, 0.86), INK, 14, 43)
	_jump.pressed.connect(func() -> void: jump_requested.emit())
	_boost = _button(_game, "BOOST\nSHIFT", Color(0.08, 0.17, 0.24, 0.73), PAPER, 14, 43)
	_boost.button_down.connect(func() -> void: sprint_changed.emit(true))
	_boost.button_up.connect(func() -> void: sprint_changed.emit(false))
	_mission_panel = _panel(_game, Color(0.08, 0.17, 0.24, 0.88), 18)
	var eyebrow := _label(_mission_panel, "FIELD GUIDE", 10, MINT)
	_place(eyebrow, 20, 10, 450, 18)
	_mission = _label(_mission_panel, "Meet your friends in Sunshine Square", 17)
	_place(_mission, 20, 31, 440, 28)
	_mission.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	_hint = _label(_game, "Explore the city. Say hello to someone new.", 13)
	_hint.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_hint.add_theme_color_override("font_shadow_color", Color(0, 0.08, 0.12, 0.7))
	_hint.add_theme_constant_override("shadow_offset_y", 2)
	_speed = _label(_game, "", 25)
	_speed.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	_exclusions = [_action, _jump, _boost, _album_button, _map_button, _pause_button, _map_frame, _stick, _mission_panel]

func _build_title() -> void:
	_title = _base_control(_canvas)
	_title.mouse_filter = Control.MOUSE_FILTER_STOP
	_title_panel = _panel(_title, Color(0.055, 0.12, 0.18, 0.93), 28)
	var title := _label(_title_panel, "Lore\nCoast", 78, PAPER)
	title.add_theme_font_override("font", preload("res://assets/fonts/CharacterBold.ttf"))
	title.add_theme_constant_override("line_spacing", -14)
	_place(title, 32, 30, 450, 220)
	var subtitle := _label(_title_panel, "The Coastal Collection", 25, MINT)
	_place(subtitle, 36, 251, 470, 44)
	var description := _label(_title_panel, "Meet six friends and fill your field guide\nwith keepsakes from the square to the pier.", 18, MUTED)
	_place(description, 36, 301, 468, 70)
	var choose := _label(_title_panel, "WHO'S EXPLORING TODAY?", 11, PAPER)
	_place(choose, 36, 387, 460, 24)
	var kinds: Array[String] = ["A", "F", "One", "Two", "Three", "Digit1"]
	var titles: Array[String] = ["A", "F", "One", "Two", "Three", "1"]
	for i in range(kinds.size()):
		var kind: String = kinds[i]
		var b := _button(_title_panel, titles[i], Color("294452"), PAPER, 17, 14)
		_place(b, 36 + i * 74, 421, 68, 57)
		b.pressed.connect(func() -> void: _select_character(kind))
		_character_buttons[kind] = b
	_start_button = _button(_title_panel, "LET'S EXPLORE     →", CORAL, INK, 20, 16)
	_place(_start_button, 36, 502, 434, 62)
	_start_button.pressed.connect(func() -> void: start_requested.emit())
	var note := _label(_title_panel, "YOUR ADVENTURE SAVES AUTOMATICALLY", 10, MUTED)
	_place(note, 36, 576, 460, 20)
	_title_location = _label(_title, "Lore Square   ·   Ocean Drive", 17, PAPER)
	_title_location.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	_title_location.add_theme_color_override("font_shadow_color", Color(0.04, 0.1, 0.15, 0.6))
	_title_location.add_theme_constant_override("shadow_offset_y", 2)
	_select_character("A", false)

func _select_character(kind: String, notify: bool = true) -> void:
	_selected_character = kind
	for key: String in _character_buttons:
		var b: Button = _character_buttons[key]
		var col: Color = CORAL if key == kind else Color("294452")
		b.add_theme_stylebox_override("normal", _style(col, 14))
		b.add_theme_color_override("font_color", INK if key == kind else PAPER)
	if notify:
		character_selected.emit(kind)

func _build_map() -> void:
	_map_overlay = _base_control(_canvas)
	_map_overlay.mouse_filter = Control.MOUSE_FILTER_STOP
	var backdrop := ColorRect.new()
	backdrop.color = Color(0.03, 0.09, 0.14, 0.75)
	_map_overlay.add_child(backdrop)
	backdrop.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_map_panel = _panel(_map_overlay, INK, 26)
	var title := _label(_map_panel, "City map", 30)
	_place(title, 36, 25, 850, 48)
	var subtitle := _label(_map_panel, "North is up.", 15, MUTED)
	_place(subtitle, 36, 77, 850, 28)
	var close := _button(_map_panel, "CLOSE  ×", Color("294452"), PAPER, 15, 16)
	_place(close, 939, 28, 138, 48)
	close.pressed.connect(func() -> void: map_requested.emit())
	_large_map = CoastMap.new()
	_large_map.expanded = true
	_map_panel.add_child(_large_map)
	var legend := _label(_map_panel, "MAP KEY", 12, MINT)
	_place(legend, 763, 146, 315, 28)
	var description := _label(_map_panel, "◆  Next keepsake\n●  Friends\n●  Beach buggy\n▲  You\n\nEast leads to Ocean Drive\nand Sunshine Pier.", 17, PAPER)
	_place(description, 763, 191, 315, 340)
	_map_overlay.hide()

func _build_pause() -> void:
	_pause = _base_control(_canvas)
	_pause.mouse_filter = Control.MOUSE_FILTER_STOP
	var backdrop := ColorRect.new()
	backdrop.color = Color(0.025, 0.07, 0.12, 0.67)
	_pause.add_child(backdrop)
	backdrop.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_pause_panel = _panel(_pause, INK, 28)
	var eyebrow := _label(_pause_panel, "TAKE A BREATHER", 12, MINT)
	_place(eyebrow, 38, 30, 414, 25)
	var title := _label(_pause_panel, "Coast mode.", 42)
	_place(title, 34, 62, 420, 64)
	var subtitle := _label(_pause_panel, "Your city will be right here.", 17, MUTED)
	_place(subtitle, 38, 137, 414, 34)
	var resume := _button(_pause_panel, "BACK TO THE ADVENTURE   →", CORAL, INK, 17)
	_place(resume, 38, 196, 414, 60)
	resume.pressed.connect(func() -> void: resume_requested.emit())
	_sound = _button(_pause_panel, "SOUND  ·  ON", Color("294452"), PAPER, 16)
	_sound.toggle_mode = true
	_sound.button_pressed = true
	_sound.toggled.connect(func(enabled: bool) -> void:
		_sound.text = "SOUND  ·  ON" if enabled else "SOUND  ·  OFF"
		sound_toggled.emit(enabled)
	)
	_place(_sound, 38, 271, 200, 53)
	_motion = _button(_pause_panel, "MOTION  ·  FULL", Color("294452"), PAPER, 16)
	_motion.toggle_mode = true
	_motion.toggled.connect(func(reduced: bool) -> void:
		_motion.text = "MOTION  ·  REDUCED" if reduced else "MOTION  ·  FULL"
		motion_changed.emit(reduced)
	)
	_place(_motion, 252, 271, 200, 53)
	_reset = _button(_pause_panel, "Start a fresh adventure", Color("294452"), MUTED, 14)
	_place(_reset, 38, 339, 414, 53)
	_reset.pressed.connect(func() -> void:
		if _reset_armed:
			reset_requested.emit()
		else:
			_reset_armed = true
			_reset.text = "Tap again to erase progress and restart"
			_reset.add_theme_color_override("font_color", CORAL)
	)
	var controls := _label(_pause_panel, "MOVE  WASD / ARROWS     LOOK  DRAG\nACTION  E     JUMP  SPACE     BOOST  SHIFT\nMAP  M     FIELD GUIDE  B     PAUSE  ESC", 12, MUTED)
	_place(controls, 38, 419, 414, 75)
	var credit := _label(_pause_panel, "A personal fan project. Not affiliated with the creators\nof Alphabet Lore, Number Lore, or Numberblocks.", 10, MUTED)
	_place(credit, 38, 520, 414, 48)
	_pause.hide()

func _build_dialogue() -> void:
	_dialogue = _panel(_canvas, PAPER, 20)
	_dialogue.mouse_filter = Control.MOUSE_FILTER_STOP
	_dialogue_speaker = _label(_dialogue, "A NEW FRIEND", 12, Color("bd644b"))
	_place(_dialogue_speaker, 24, 15, 464, 23)
	_dialogue_text = _label(_dialogue, "", 18, INK)
	_dialogue_text.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_place(_dialogue_text, 24, 43, 474, 95)
	var close := _button(_dialogue, "×", Color("f0e6d7"), INK, 22, 16)
	_place(close, 506, 12, 32, 32)
	close.pressed.connect(func() -> void: _dialogue.hide())
	_dialogue.hide()

func _build_toast() -> void:
	_toast = _panel(_canvas, PAPER, 22)
	_toast_label = _label(_toast, "", 17, INK)
	_toast_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_place(_toast_label, 20, 7, 460, 38)
	_toast.hide()

func _build_completion() -> void:
	_completion = _base_control(_canvas)
	_completion.mouse_filter = Control.MOUSE_FILTER_STOP
	var backdrop := ColorRect.new()
	backdrop.color = Color(0.03, 0.08, 0.13, 0.64)
	_completion.add_child(backdrop)
	backdrop.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_completion_panel = _panel(_completion, INK, 28)
	var star := _label(_completion_panel, "✦  ✦  ✦", 48, Color("ffdb92"))
	star.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_place(star, 40, 27, 460, 70)
	var title := _label(_completion_panel, "Collection complete!", 30, PAPER)
	title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_place(title, 26, 116, 488, 48)
	var copy := _label(_completion_panel, "Twelve keepsakes, six friends, one field guide.\nEvery page is yours to visit again.", 17, MUTED)
	copy.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_place(copy, 30, 187, 480, 145)
	var keep_going := _button(_completion_panel, "KEEP EXPLORING   →", CORAL, INK, 18)
	_place(keep_going, 48, 363, 444, 60)
	keep_going.pressed.connect(func() -> void:
		_completion.hide()
		resume_requested.emit()
	)
	_completion.hide()

func _layout() -> void:
	var viewport_size := get_viewport().get_visible_rect().size
	var ui_scale := viewport_size.x / 1280.0
	_canvas.scale = Vector2(ui_scale, ui_scale)
	_canvas.size = Vector2(1280.0, viewport_size.y / ui_scale)
	_canvas_height = _canvas.size.y
	for control: Control in [_game, _title, _map_overlay, _pause, _completion]:
		control.size = _canvas.size
	_place(_brand, 42, 26, 360, 34)
	_place(_district, 43, 61, 400, 28)
	_place(_stick, 37, _canvas_height - 212, 170, 170)
	_place(_action, 1115, _canvas_height - 163, 108, 108)
	_place(_jump, 1009, _canvas_height - 136, 86, 86)
	_place(_boost, 1136, _canvas_height - 267, 86, 86)
	_place(_mission_panel, 400, _canvas_height - 105, 480, 74)
	_place(_hint, 290, _canvas_height - 139, 700, 27)
	_place(_speed, 1016, _canvas_height - 322, 205, 40)
	_place(_title_panel, 56, maxf(32, (_canvas_height - 632) * 0.5), 508, 620)
	_place(_title_location, 752, _canvas_height - 112, 470, 70)
	_place(_pause_panel, 395, maxf(20, (_canvas_height - 594) * 0.5), 490, 594)
	_place(_dialogue, 365, _canvas_height - 292, 550, 150)
	_place(_toast, 390, 110, 500, 52)
	_place(_map_panel, 64, 45, 1152, _canvas_height - 90)
	_place(_large_map, 36, 128, minf(690, (_canvas_height - 253) * 0.96), _canvas_height - 253)
	_place(_completion_panel, 370, maxf(20, (_canvas_height - 466) * 0.5), 540, 466)

func apply_settings(kind: String, sound: bool, reduced: bool) -> void:
	_select_character(kind, false)
	_sound.set_pressed_no_signal(sound)
	_sound.text = "SOUND  ·  ON" if sound else "SOUND  ·  OFF"
	_motion.set_pressed_no_signal(reduced)
	_motion.text = "MOTION  ·  REDUCED" if reduced else "MOTION  ·  FULL"

func show_title(has_save: bool = false) -> void:
	_game_active = false
	_title.show()
	_game.hide()
	_pause.hide()
	_map_overlay.hide()
	_completion.hide()
	_dialogue.hide()
	_start_button.text = "CONTINUE ADVENTURE   →" if has_save else "LET'S EXPLORE     →"
	clear_touch()

func start_game() -> void:
	_game_active = true
	_title.hide()
	_game.show()
	_pause.hide()
	_map_overlay.hide()
	_completion.hide()
	clear_touch()

func update_status(district: String, stars: int, total: int, mission: String, hint: String, speed: float, driving: bool) -> void:
	_district.text = district.to_upper()
	_album_button.text = "ALBUM   %d / %d" % [stars, total]
	_mission.text = mission
	_hint.text = hint
	_speed.text = "%02d  km/h" % roundi(absf(speed) * 3.6) if driving else ""
	_action.text = "HOP OUT\nE" if driving else "ACTION\nE"
	_jump.text = "BRAKE\nSPACE" if driving else "JUMP\nSPACE"

func show_dialogue(speaker: String, text: String) -> void:
	_dialogue_speaker.text = speaker.to_upper()
	_dialogue_text.text = text
	_dialogue.show()
	_dialogue_time = maxf(7.0, float(text.length()) * 0.065)

func show_toast(text: String) -> void:
	_toast_label.text = text
	_toast.show()
	_toast_time = 3.8

func show_pause() -> void:
	_pause.show()
	_map_overlay.hide()
	_dialogue.hide()
	_reset_armed = false
	_reset.text = "Start a fresh adventure"
	_reset.add_theme_color_override("font_color", MUTED)
	clear_touch()

func hide_pause() -> void:
	_pause.hide()
	_completion.hide()
	clear_touch()

func show_completion() -> void:
	_completion.show()
	clear_touch()

func toggle_map() -> void:
	_map_overlay.visible = not _map_overlay.visible
	clear_touch()

func set_minimap(player_pos: Vector3, heading: float, markers: Array) -> void:
	for map_control: CoastMap in [_minimap, _large_map]:
		map_control.player_pos = player_pos
		map_control.heading = heading
		map_control.markers = markers
		if map_control.is_visible_in_tree():
			map_control.queue_redraw()

func clear_touch() -> void:
	joystick = Vector2.ZERO
	look_delta = Vector2.ZERO
	_look_finger = -1
	_stick.clear()
	sprint_changed.emit(false)

func has_modal() -> bool:
	return not visible or _title.visible or _pause.visible or _map_overlay.visible or _completion.visible

func _process(delta: float) -> void:
	if _toast_time > 0.0:
		_toast_time -= delta
		if _toast_time <= 0.0:
			_toast.hide()
	if _dialogue_time > 0.0:
		_dialogue_time -= delta
		if _dialogue_time <= 0.0:
			_dialogue.hide()

func _input(event: InputEvent) -> void:
	if event is InputEventScreenTouch:
		touch_active = true
	if not _game_active or has_modal():
		return
	if event is InputEventScreenTouch:
		if event.pressed and _look_finger < 0 and event.position.x > get_viewport().get_visible_rect().size.x * 0.43:
			for control: Control in _exclusions:
				if control.is_visible_in_tree() and control.get_global_rect().has_point(event.position):
					return
			if _dialogue.visible and _dialogue.get_global_rect().has_point(event.position):
				return
			_look_finger = event.index
			get_viewport().set_input_as_handled()
		elif not event.pressed and _look_finger == event.index:
			_look_finger = -1
			get_viewport().set_input_as_handled()
	elif event is InputEventScreenDrag and event.index == _look_finger:
		look_delta += event.relative
		get_viewport().set_input_as_handled()
