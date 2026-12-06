class_name CoastAlbum
extends CanvasLayer
## A permanent collection display. Ownership comes only from the saved pickup IDs.
## open_book(found) accepts the existing Array of collected indices; it never mutates it.
signal closed

const PAPER := Color("f8f4e9")
const INK := Color("24404a")
const MUTED := Color("75867f")
const CORAL := Color("dd775b")
const SETS: Array[String] = ["City Letters", "Number Parade", "Seaside Finds"]
const NAMES: Array[String] = ["Scarlet A", "Friendly F", "Golden Z", "Letter Star", "Number One", "Twin Blocks", "Triple Crown", "Lucky Seven", "Ocean Shell", "Boardwalk Board", "Harbor Anchor", "Sunset Compass"]
const COLORS: Array[Color] = [Color("e35f4f"),Color("6872a9"),Color("e4b642"),Color("69b8a2"),Color("d95752"),Color("e9934d"),Color("e7bd42"),Color("a17ab8"),Color("e5a19b"),Color("63b8ba"),Color("436777"),Color("d6a458")]
const SYMBOLS: Array[String] = ["A", "F", "Z", "star", "1", "blocks", "crown", "7", "shell", "board", "anchor", "compass"]
const CLUES: Array[String] = [
	"Look on the southwest side of Lore Square, just west of the central avenue.",
	"Explore the west side of Lore Square, a little farther west than Scarlet A.",
	"Search the southeast side of Lore Square, across the avenue from Scarlet A.",
	"Visit the east side of Lore Square, just north of Golden Z.",
	"Visit the northeast corner of Lore Square, near the bright red A monument.",
	"Follow the central avenue north out of Lore Square. Your next find is on the road.",
	"Keep heading north along Alphabet Avenue. Look near the peach-colored parked car, before the northern crossroads.",
	"From the center of Lore Square, follow the main avenue east. Stop halfway to Ocean Drive.",
	"Continue east along the main avenue, just before it meets Ocean Drive.",
	"Turn south onto Ocean Drive. Look on the road just south of the main crossroads.",
	"Continue south along Ocean Drive. Search the road beside the SURF SHOP, before the southern crossroads.",
	"From the southern Ocean Drive crossroads, head east to the boardwalk beside the Sunshine Beach pier."
]
const DESCRIPTIONS: Array[String] = [
	"A brave little letter with a bright red finish. Every adventure begins with a first step.",
	"A curious F with a softer side. Even a little mischief can lead to a good friendship.",
	"A zigzag of sunshine, saved for your collection. A small reminder to take the scenic route.",
	"A mint-green star for a city full of letters. It has a tiny L at its heart: L is for Lore.",
	"One red number. One wonderful discovery. Big collections start with one little find.",
	"Two orange blocks, stacked and smiling. Some things are simply better together.",
	"Three bright jewels in a sunny crown. Count them slowly: one, two, three!",
	"A violet seven with a lucky little lean. The best luck is noticing something new.",
	"A rose-colored shell with a fan of delicate ridges. A little piece of the coast to keep.",
	"A turquoise board with a cream racing stripe. It looks ready for one perfect wave.",
	"A sturdy little anchor in harbor blue. A treasure for explorers who always find their way home.",
	"A golden compass with a coral pointer. Where will your next little adventure take you?"
]

const FRIENDS: Array[String] = ["A", "F", "One", "Two", "Three", "Digit1"]
const FRIEND_NAMES: Array[String] = ["A", "F", "One", "Two", "Three", "Digit 1"]
const FRIEND_COLORS: Array[Color] = [Color("e35f4f"),Color("464556"),Color("d95752"),Color("e9934d"),Color("e7bd42"),Color("4d9ac2")]
const FRIEND_CLUES: Array[String] = [
	"Say hello to A on the west side of Lore Square, just beside the central avenue.",
	"Find F in the northwest garden of Lore Square.",
	"Meet One on the east side of Lore Square, near the central avenue.",
	"Look for Two near the Sunshine Beach boardwalk, just east of Ocean Drive.",
	"Meet Three in the northeast garden of Lore Square.",
	"Visit Digit 1 beside the model lighthouse workshop in the southwest garden of Lore Square."
]
const FRIEND_STORIES: Array[String] = [
	"Brave and full of ideas. A believes every great day begins with an adventure — and a friend to share it with.",
	"A mischievous friend with a curious streak. F loves finding new paths through the city.",
	"One small Numberblock with a big sense of wonder. One is always ready to try something new.",
	"Two orange blocks, one friendly pair. Two knows that exploring is even better with company.",
	"Three bright blocks with a cheerful crown. Three brings a little celebration wherever they go.",
	"A curious blue number explorer with bright goggles. Digit 1 loves inventing things and building by the coast."
]

var _canvas: Control
var _book: Panel
var _grid: GridContainer
var _progress: Label
var _progress_bar: ProgressBar
var _set_buttons: Array[Button] = []
var _cards: Array[Button] = []
var _found: Array[int] = []
var _friends: Array[String] = []
var _selected_set := -1
var _detail: Control
var _detail_panel: Panel
var _detail_icon: KeepsakeIcon
var _friend_icon: FriendPortrait
var _detail_name: Label
var _detail_set: Label
var _detail_description: Label
var _detail_clue: Label
var _detail_status: Label
var _detail_close: Button
var _close: Button
var _footer: Label
var _height := 960.0
var _detail_index := -1
var _heading_font: Font

static func get_entry(index: int) -> Dictionary:
	if index < 0 or index >= NAMES.size():
		return {}
	return {"name": NAMES[index], "set": SETS[index / 4], "clue": CLUES[index], "description": DESCRIPTIONS[index], "color": COLORS[index], "symbol": SYMBOLS[index]}

static func friend_name(kind: String) -> String:
	var index := FRIENDS.find(kind)
	return FRIEND_NAMES[index] if index>=0 else kind

static func get_friend_entry(kind: String) -> Dictionary:
	var index := FRIENDS.find(kind)
	if index<0: return {}
	return {"name": FRIEND_NAMES[index], "set": "Friends", "clue": FRIEND_CLUES[index], "description": FRIEND_STORIES[index], "color": FRIEND_COLORS[index], "symbol": kind}

class FriendPortrait extends Control:
	var kind := "A"
	var known := false
	var bold: Font
	func _ready() -> void:
		mouse_filter = Control.MOUSE_FILTER_IGNORE
	func _draw() -> void:
		var s := minf(size.x,size.y)/170.0
		draw_set_transform(size*0.5,0,Vector2.ONE*s)
		var index := CoastAlbum.FRIENDS.find(kind)
		var color: Color = CoastAlbum.FRIEND_COLORS[maxi(index,0)] if known else Color("b8c6c0")
		var dark: Color = Color("30434a") if known else Color("a6b7af")
		var light: Color = Color("fff9eb") if known else Color("dae1d8")
		draw_circle(Vector2.ZERO,75,Color(0.28,0.45,0.37,0.035))
		var font: Font = bold if bold!=null else ThemeDB.fallback_font
		if kind in ["A","F","Digit1"]:
			var text := "1" if kind=="Digit1" else kind
			var text_size := font.get_string_size(text,HORIZONTAL_ALIGNMENT_LEFT,-1,113)
			draw_string(font,Vector2(-text_size.x*0.5,42),text,HORIZONTAL_ALIGNMENT_LEFT,-1,113,color)
			for x: float in [-15.0,15.0]:
				if kind=="Digit1": draw_circle(Vector2(x,-11),14,Color("71d5d6") if known else dark)
				draw_circle(Vector2(x,-11),10,light)
				draw_circle(Vector2(x+1,-10),4,dark)
			draw_arc(Vector2(0,15),10,0,PI,18,dark,3,true)
			draw_line(Vector2(-26,14),Vector2(-43,25),color,8,true)
			draw_line(Vector2(29,14),Vector2(44,6),color,8,true)
		else:
			var blocks := 1 if kind=="One" else (2 if kind=="Two" else 3)
			var block_width := 76.0 if blocks==1 else 49.0
			var block_height := 76.0 if blocks==1 else 39.0
			var top := -block_height*blocks*0.5
			for i in range(blocks):
				var box := StyleBoxFlat.new()
				box.bg_color = color
				box.set_corner_radius_all(6)
				draw_style_box(box,Rect2(-block_width*0.5,top+i*block_height,block_width,block_height-2))
			if blocks==1:
				draw_circle(Vector2(0,-5),24,light)
				draw_circle(Vector2(2,-3),11,dark)
			else:
				for x: float in [-11.0,11.0]:
					draw_circle(Vector2(x,top+16),9,light)
					draw_circle(Vector2(x+1,top+17),4,dark)
			draw_arc(Vector2(0,16 if blocks==1 else top+29),8,0,PI,16,dark,2.5,true)
			draw_line(Vector2(-block_width*0.5,0),Vector2(-block_width*0.5-17,11),color,7,true)
			draw_line(Vector2(block_width*0.5,0),Vector2(block_width*0.5+17,-10),color,7,true)
			if blocks==3:
				draw_colored_polygon(PackedVector2Array([Vector2(-24,top),Vector2(-29,top-18),Vector2(-10,top-10),Vector2(0,top-28),Vector2(10,top-10),Vector2(29,top-18),Vector2(24,top)]),Color("efb647") if known else dark)
		draw_circle(Vector2(-17,57),8,color.darkened(0.12))
		draw_circle(Vector2(17,57),8,color.darkened(0.12))

class KeepsakeIcon extends Control:
	var index := 0
	var owned := false
	var bold: Font
	func _ready() -> void:
		mouse_filter = Control.MOUSE_FILTER_IGNORE
	func _draw() -> void:
		var scale_value := minf(size.x, size.y) / 155.0
		draw_set_transform(size * 0.5, 0.0, Vector2.ONE * scale_value)
		var color: Color = CoastAlbum.COLORS[clampi(index,0,11)] if owned else Color("bbc7c2")
		var dark := color.darkened(0.2) if owned else Color("a9b8b2")
		var light := Color("fff8e8") if owned else Color("dde4dc")
		draw_circle(Vector2(0, 5), 66, Color(0.22,0.38,0.34,0.035))
		if owned:
			draw_circle(Vector2(-49,-41), 2.5, color.lightened(0.3))
			draw_circle(Vector2(50,34), 3, color.lightened(0.3))
			draw_line(Vector2(40,-44),Vector2(48,-44),color.lightened(0.3),2,true)
			draw_line(Vector2(44,-48),Vector2(44,-40),color.lightened(0.3),2,true)
		var font: Font = bold if bold != null else ThemeDB.fallback_font
		match index:
			0,1,2,7:
				var letter: String = CoastAlbum.SYMBOLS[index]
				var letter_size := font.get_string_size(letter,HORIZONTAL_ALIGNMENT_LEFT,-1,95)
				var pos := Vector2(-letter_size.x*0.5,34)
				draw_string(font,pos+Vector2(3,5),letter,HORIZONTAL_ALIGNMENT_LEFT,-1,95,dark)
				draw_string(font,pos,letter,HORIZONTAL_ALIGNMENT_LEFT,-1,95,color)
			3:
				var points := PackedVector2Array()
				for i in range(10):
					var angle := -PI*0.5 + i*PI/5.0
					points.append(Vector2(cos(angle),sin(angle))*(57.0 if i%2==0 else 28.0))
				draw_colored_polygon(points,color)
				draw_circle(Vector2.ZERO,19,dark)
				draw_string(font,Vector2(-11,12),"L",HORIZONTAL_ALIGNMENT_LEFT,-1,32,light)
			4:
				draw_colored_polygon(PackedVector2Array([Vector2(-24,-30),Vector2(-31,-62),Vector2(0,-49),Vector2(31,-62),Vector2(24,-30)]),dark)
				draw_circle(Vector2(0,8),45,color)
				draw_arc(Vector2(0,8),38,0,TAU,48,light,2,true)
				draw_string(font,Vector2(-20,32),"1",HORIZONTAL_ALIGNMENT_LEFT,-1,62,light)
			5:
				for y: float in [-51.0,3.0]:
					var style := StyleBoxFlat.new()
					style.bg_color = color
					style.set_corner_radius_all(7)
					draw_style_box(style,Rect2(-27,y,54,50))
					draw_line(Vector2(-21,y+45),Vector2(21,y+45),dark,3,true)
				for x: float in [-10.0,10.0]:
					draw_circle(Vector2(x,-32),7,light)
					draw_circle(Vector2(x,-31),3,dark)
				draw_arc(Vector2(0,-19),8,0,PI,16,dark,2,true)
			6:
				var points := PackedVector2Array([Vector2(-43,20),Vector2(-51,-35),Vector2(-21,-17),Vector2(0,-53),Vector2(21,-17),Vector2(51,-35),Vector2(43,20)])
				draw_colored_polygon(points,color)
				draw_rect(Rect2(-43,19,86,16),dark)
				for x: float in [-26.0,0.0,26.0]:
					draw_circle(Vector2(x,7),6,Color("d87862") if owned else light)
				for p: Vector2 in [Vector2(-51,-35),Vector2(0,-53),Vector2(51,-35)]:
					draw_circle(p,5,light)
			8:
				var shell := PackedVector2Array([Vector2(0,47)])
				for i in range(25):
					var angle := PI+float(i)*PI/24.0
					shell.append(Vector2(cos(angle)*56,sin(angle)*57+10))
				shell.append(Vector2(0,47))
				draw_colored_polygon(shell,color)
				for i in range(1,8):
					var angle := PI+float(i)*PI/8.0
					draw_line(Vector2(0,39),Vector2(cos(angle)*51,sin(angle)*52+10),color.lightened(0.28) if owned else light,2.5,true)
				draw_circle(Vector2(0,41),9,dark)
			9:
				var board := PackedVector2Array()
				for i in range(48):
					var angle := float(i)*TAU/48.0
					board.append(Vector2(cos(angle)*24,sin(angle)*63).rotated(0.25))
				draw_colored_polygon(board,color)
				draw_line(Vector2(0,-57).rotated(0.25),Vector2(0,56).rotated(0.25),light,7,true)
				draw_line(Vector2(-14,18).rotated(0.25),Vector2(14,18).rotated(0.25),dark,4,true)
				draw_line(Vector2(-13,27).rotated(0.25),Vector2(13,27).rotated(0.25),dark,3,true)
			10:
				draw_arc(Vector2(0,-39),13,0,TAU,30,color,7,true)
				draw_line(Vector2(0,-25),Vector2(0,47),color,9,true)
				draw_line(Vector2(-23,-13),Vector2(23,-13),color,8,true)
				draw_arc(Vector2(0,8),39,0,PI,32,color,8,true)
				draw_colored_polygon(PackedVector2Array([Vector2(-48,10),Vector2(-28,13),Vector2(-39,-8)]),color)
				draw_colored_polygon(PackedVector2Array([Vector2(48,10),Vector2(28,13),Vector2(39,-8)]),color)
				draw_line(Vector2(-9,1),Vector2(9,12),light,3,true)
			11:
				draw_circle(Vector2.ZERO,55,color)
				draw_circle(Vector2.ZERO,47,light)
				draw_arc(Vector2.ZERO,40,0,TAU,48,dark,1.5,true)
				for i in range(8):
					var angle := float(i)*TAU/8.0
					draw_line(Vector2(sin(angle),cos(angle))*35,Vector2(sin(angle),cos(angle))*40,dark,2,true)
				draw_colored_polygon(PackedVector2Array([Vector2(0,-33),Vector2(12,0),Vector2(0,7),Vector2(-12,0)]),Color("d87862") if owned else color)
				draw_colored_polygon(PackedVector2Array([Vector2(0,33),Vector2(12,0),Vector2(0,-7),Vector2(-12,0)]),Color("528b8c") if owned else dark)
				draw_circle(Vector2.ZERO,4,color)

func _ready() -> void:
	layer = 30
	process_mode = Node.PROCESS_MODE_ALWAYS
	if ResourceLoader.exists("res://assets/fonts/CharacterBold.ttf"):
		_heading_font = load("res://assets/fonts/CharacterBold.ttf")
	_canvas = Control.new()
	_canvas.mouse_filter = Control.MOUSE_FILTER_STOP
	add_child(_canvas)
	var dim := ColorRect.new()
	dim.color = Color(0.05,0.13,0.17,0.78)
	_canvas.add_child(dim)
	dim.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_book = Panel.new()
	_book.add_theme_stylebox_override("panel",_style(PAPER,22))
	_canvas.add_child(_book)
	var spine := ColorRect.new()
	spine.color = Color("e4e6d7")
	_book.add_child(spine)
	_place(spine,20,0,4,100)
	spine.set_meta("spine",true)
	var eyebrow := _label(_book,"SUNSHINE KEYS  /  FIELD GUIDE No. 01",12,MUTED)
	_place(eyebrow,46,27,700,24)
	var title := _label(_book,"THE COAST COLLECTION",32,INK)
	_place(title,44,59,760,48)
	if _heading_font: title.add_theme_font_override("font",_heading_font)
	var tagline := _label(_book,"Small treasures. Big friendships. Yours to keep.",15,MUTED)
	_place(tagline,46,113,700,29)
	_progress = _label(_book,"0 / 12 FINDS  ·  0 / 6 FRIENDS",13,INK)
	_progress.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	_place(_progress,819,30,316,32)
	_progress_bar = ProgressBar.new()
	_progress_bar.max_value = 12
	_progress_bar.show_percentage = false
	_progress_bar.add_theme_stylebox_override("background",_style(Color("e1e5d9"),4))
	_progress_bar.add_theme_stylebox_override("fill",_style(Color("7eb6a0"),4))
	_book.add_child(_progress_bar)
	_place(_progress_bar,937,73,198,8)
	_close = _button(_book,"BACK TO THE COAST  ×",INK,PAPER,13)
	_place(_close,909,99,226,48)
	_close.pressed.connect(close_book)
	var tab_names: Array[String] = ["ALL TREASURES", "CITY LETTERS", "NUMBER PARADE", "SEASIDE FINDS", "FRIENDS"]
	for i in range(5):
		var tab := _button(_book,tab_names[i],Color("e8ecdf"),INK,12)
		_place(tab,46+i*223,163,211,44)
		tab.pressed.connect(_select_set.bind(i-1))
		_set_buttons.append(tab)
	_grid = GridContainer.new()
	_grid.columns = 4
	_grid.add_theme_constant_override("h_separation",14)
	_grid.add_theme_constant_override("v_separation",14)
	_book.add_child(_grid)
	_footer = _label(_book,"Tap a treasure for its story and a clue.  •  Your finds stay with you.",13,MUTED)
	_build_detail()
	get_viewport().size_changed.connect(_layout)
	_layout()
	_canvas.hide()

func _style(color: Color, radius: int, border: Color = Color.TRANSPARENT) -> StyleBoxFlat:
	var style := StyleBoxFlat.new()
	style.bg_color = color
	style.set_corner_radius_all(radius)
	if border.a > 0:
		style.set_border_width_all(1)
		style.border_color = border
	return style

func _label(parent: Node, text: String, font_size: int, color: Color = INK) -> Label:
	var label := Label.new()
	label.text = text
	label.mouse_filter = Control.MOUSE_FILTER_IGNORE
	label.add_theme_font_size_override("font_size",font_size)
	label.add_theme_color_override("font_color",color)
	parent.add_child(label)
	return label

func _button(parent: Node,text: String,color: Color,text_color: Color,font_size: int) -> Button:
	var button := Button.new()
	button.text = text
	button.focus_mode = Control.FOCUS_ALL
	button.add_theme_stylebox_override("normal",_style(color,12))
	button.add_theme_stylebox_override("hover",_style(color.lightened(0.04),12,CORAL))
	button.add_theme_stylebox_override("pressed",_style(color.darkened(0.07),12))
	button.add_theme_stylebox_override("focus",_style(Color.TRANSPARENT,12,CORAL))
	button.add_theme_color_override("font_color",text_color)
	button.add_theme_color_override("font_hover_color",text_color)
	button.add_theme_color_override("font_pressed_color",text_color)
	button.add_theme_font_size_override("font_size",font_size)
	parent.add_child(button)
	return button

func _place(control: Control,x: float,y: float,w: float,h: float) -> void:
	control.position = Vector2(x,y)
	control.size = Vector2(w,h)

func _rebuild_cards() -> void:
	for child in _grid.get_children():
		_grid.remove_child(child)
		child.queue_free()
	_cards.clear()
	if _selected_set == 3:
		_make_friend_cards()
	for i in range(12):
		if _selected_set >= 0 and i/4 != _selected_set:
			continue
		var owned: bool = i in _found
		var entry: Dictionary = get_entry(i)
		var card := _button(_grid,"",Color("fffdf6") if owned else Color("edf0e5"),INK,14)
		card.pressed.connect(_show_details.bind(i))
		card.tooltip_text = "%s — %s" % [entry.name if owned else "Undiscovered treasure",entry.set]
		var status := _label(card,"FOUND" if owned else "STILL TO DISCOVER",9,Color("4d967c") if owned else MUTED)
		_place(status,14,9,205,19)
		var number := _label(card,"%02d" % (i+1),10,MUTED)
		number.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
		_place(number,226,9,26,19)
		var icon := KeepsakeIcon.new()
		icon.index = i
		icon.owned = owned
		icon.bold = _heading_font
		card.add_child(icon)
		icon.name = "Art"
		var name_label := _label(card,entry.name if owned else "A little mystery",16,INK if owned else MUTED)
		name_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		name_label.name = "Title"
		var set_label := _label(card,entry.set.to_upper(),9,MUTED)
		set_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		set_label.name = "Set"
		_cards.append(card)
	for i in range(_set_buttons.size()):
		var count := 0
		for found_index: int in _found:
			if i == 0 or found_index/4 == i-1: count += 1
		var title: String = "ALL TREASURES" if i==0 else ("FRIENDS" if i==4 else SETS[i-1].to_upper())
		if i==4: count = _friends.size()
		_set_buttons[i].text = "%s  %d/%d" % [title,count,12 if i==0 else (6 if i==4 else 4)]
		_set_buttons[i].add_theme_stylebox_override("normal",_style(INK if i-1==_selected_set else Color("e8ecdf"),12))
		_set_buttons[i].add_theme_color_override("font_color",PAPER if i-1==_selected_set else INK)
	_progress.text = "%d / 12 FINDS  ·  %d / 6 FRIENDS" % [_found.size(),_friends.size()]
	_progress_bar.value = _found.size()
	if _selected_set==3:
		_footer.text = "All six friends met!  •  Say hello again any time." if _friends.size()==6 else "Say hello to a character to keep their portrait.  •  Friendships stay with you."
	else:
		_footer.text = "All twelve treasures found!  •  Keep exploring — the coast is yours." if _found.size()==12 else "Tap a treasure for its story and a clue.  •  Your finds stay with you."
	_layout()

func _make_friend_cards() -> void:
	for i in range(FRIENDS.size()):
		var kind: String = FRIENDS[i]
		var known: bool = kind in _friends
		var card := _button(_grid,"",Color("fffdf6") if known else Color("edf0e5"),INK,14)
		card.pressed.connect(_show_details.bind(i+12))
		var status := _label(card,"FRIENDSHIP FOUND" if known else "SOMEONE NEW TO MEET",9,Color("4d967c") if known else MUTED)
		_place(status,14,9,280,19)
		var art := FriendPortrait.new()
		art.kind = kind
		art.known = known
		art.bold = _heading_font
		art.name = "Art"
		card.add_child(art)
		var title := _label(card,friend_name(kind) if known else "A new friend",19,INK if known else MUTED)
		title.name = "Title"
		title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		var subtitle := _label(card,"YOU'VE SAID HELLO" if known else "SAY HELLO TO ADD THIS FRIEND",10,MUTED)
		subtitle.name = "Set"
		subtitle.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		_cards.append(card)

func _select_set(index: int) -> void:
	_selected_set = index
	_rebuild_cards()
	_set_buttons[index+1].grab_focus()

func _build_detail() -> void:
	_detail = Control.new()
	_detail.mouse_filter = Control.MOUSE_FILTER_STOP
	_canvas.add_child(_detail)
	var dim := ColorRect.new()
	dim.color = Color(0.07,0.16,0.18,0.68)
	_detail.add_child(dim)
	dim.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_detail_panel = Panel.new()
	_detail_panel.add_theme_stylebox_override("panel",_style(PAPER,24))
	_detail.add_child(_detail_panel)
	_detail_set = _label(_detail_panel,"",12,MUTED)
	_detail_set.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_place(_detail_set,32,28,496,26)
	_detail_icon = KeepsakeIcon.new()
	_detail_icon.bold = _heading_font
	_detail_panel.add_child(_detail_icon)
	_place(_detail_icon,185,68,190,177)
	_friend_icon = FriendPortrait.new()
	_friend_icon.bold = _heading_font
	_detail_panel.add_child(_friend_icon)
	_place(_friend_icon,185,68,190,177)
	_friend_icon.hide()
	_detail_status = _label(_detail_panel,"",11,CORAL)
	_detail_status.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_place(_detail_status,32,254,496,23)
	_detail_name = _label(_detail_panel,"",28,INK)
	_detail_name.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	if _heading_font: _detail_name.add_theme_font_override("font",_heading_font)
	_place(_detail_name,25,284,510,45)
	_detail_description = _label(_detail_panel,"",17,INK)
	_detail_description.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_detail_description.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_place(_detail_description,46,346,468,80)
	var clue_box := Panel.new()
	clue_box.add_theme_stylebox_override("panel",_style(Color("e8ecdf"),13))
	_detail_panel.add_child(clue_box)
	_place(clue_box,40,442,480,112)
	var clue_title := _label(clue_box,"A LITTLE CLUE",10,Color("548b76"))
	_place(clue_title,18,11,440,22)
	_detail_clue = _label(clue_box,"",15,INK)
	_detail_clue.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_place(_detail_clue,18,38,442,63)
	_detail_close = _button(_detail_panel,"BACK TO MY COLLECTION",INK,PAPER,15)
	_place(_detail_close,40,574,480,54)
	_detail_close.pressed.connect(_hide_details)
	_detail.hide()

func _show_details(index: int) -> void:
	_detail_index = index
	var is_friend := index>=12
	var friend_index := index-12
	var entry: Dictionary = get_friend_entry(FRIENDS[friend_index]) if is_friend else get_entry(index)
	var owned: bool = FRIENDS[friend_index] in _friends if is_friend else index in _found
	_detail_icon.visible = not is_friend
	_friend_icon.visible = is_friend
	if is_friend:
		_friend_icon.kind = FRIENDS[friend_index]
		_friend_icon.known = owned
		_friend_icon.queue_redraw()
	_detail_icon.index = index
	_detail_icon.owned = owned
	_detail_icon.queue_redraw()
	_detail_set.text = "FRIENDS  /  SOMEONE TO EXPLORE WITH" if is_friend else "%s  /  TREASURE %02d" % [String(entry.set).to_upper(),index+1]
	_detail_status.text = ("A FRIENDSHIP TO KEEP" if owned else "A NEW FRIEND IS WAITING") if is_friend else ("FOUND. FOREVER YOURS." if owned else "WAITING TO BE DISCOVERED")
	_detail_status.add_theme_color_override("font_color",Color("4d967c") if owned else CORAL)
	_detail_name.text = entry.name if owned else ("Someone new to meet" if is_friend else "A little mystery")
	_detail_description.text = entry.description if owned else ("A friendly face is waiting around the corner. Walk up and say hello to add their portrait to your collection." if is_friend else "Somewhere in the city, this little treasure is waiting for you. Find its golden sparkle and give it a home in your collection.")
	_detail_clue.text = entry.clue
	_detail.show()
	for card: Button in _cards: card.focus_mode = Control.FOCUS_NONE
	for tab: Button in _set_buttons: tab.focus_mode = Control.FOCUS_NONE
	_close.focus_mode = Control.FOCUS_NONE
	_detail_close.grab_focus()

func _hide_details() -> void:
	_detail.hide()
	for card: Button in _cards: card.focus_mode = Control.FOCUS_ALL
	for tab: Button in _set_buttons: tab.focus_mode = Control.FOCUS_ALL
	_close.focus_mode = Control.FOCUS_ALL
	for card: Button in _cards:
		if card.get_index() == _detail_index and _selected_set < 0:
			card.grab_focus()
			return
	_close.grab_focus()

func _layout() -> void:
	if _canvas == null: return
	var viewport_size := get_viewport().get_visible_rect().size
	var factor := viewport_size.x/1280.0
	_canvas.scale = Vector2.ONE*factor
	_height = viewport_size.y/factor
	_canvas.size = Vector2(1280,_height)
	_place(_book,40,32,1200,_height-64)
	for child in _book.get_children():
		if child.has_meta("spine"): child.size.y = _book.size.y
	var rows := 3 if _selected_set!=3 else 2
	var grid_height := _book.size.y-225.0-64.0
	var card_height := (grid_height-14.0*(rows-1))/float(rows)
	var card_width := 266.5 if _selected_set!=3 else 360.0
	_grid.columns = 4 if _selected_set!=3 else 3
	_grid.position = Vector2(46,225)
	_grid.size = Vector2(1108,grid_height)
	for card: Button in _cards:
		card.custom_minimum_size = Vector2(card_width,card_height)
		var art: Control = card.get_node("Art")
		_place(art,(card_width-170)*0.5,28,170,maxf(58,card_height-77))
		_place(card.get_node("Title"),10,card_height-48,card_width-20,25)
		_place(card.get_node("Set"),10,card_height-24,card_width-20,18)
	_place(_footer,46,_book.size.y-47,1110,27)
	_detail.size = _canvas.size
	_place(_detail_panel,360,maxf(12,(_height-650)*0.5),560,650)

func open_book(found: Array, friends: Array = []) -> void:
	_friends.clear()
	for kind in friends:
		if typeof(kind)==TYPE_STRING and kind in FRIENDS and not kind in _friends: _friends.append(kind)
	_found.clear()
	for value in found:
		if typeof(value) != TYPE_INT and typeof(value) != TYPE_FLOAT: continue
		var index := int(value)
		if float(value)==float(index) and index>=0 and index<12 and not index in _found:
			_found.append(index)
	_selected_set = -1
	_rebuild_cards()
	_hide_details()
	_canvas.show()
	_close.focus_mode = Control.FOCUS_ALL
	_close.grab_focus()

func close_book() -> void:
	if not is_open(): return
	_canvas.hide()
	_detail.hide()
	closed.emit()

func is_open() -> bool:
	return _canvas != null and _canvas.visible

func _input(event: InputEvent) -> void:
	if not is_open(): return
	if event is InputEventKey and event.pressed and not event.echo and event.keycode==KEY_ESCAPE:
		if _detail.visible: _hide_details()
		else: close_book()
		get_viewport().set_input_as_handled()
	elif event is InputEventJoypadButton and event.pressed and event.button_index==JOY_BUTTON_B:
		if _detail.visible: _hide_details()
		else: close_book()
		get_viewport().set_input_as_handled()
