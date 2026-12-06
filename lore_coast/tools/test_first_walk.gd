extends SceneTree
## Real viewport touch regression: no teleportation and no direct gameplay calls.
## Run with fresh XDG_DATA_HOME/XDG_CONFIG_HOME/XDG_CACHE_HOME and --fixed-fps 60.
## From the repository root, after importing the Godot project:
##   lore_test_root="$(mktemp -d)"
##   XDG_DATA_HOME="$lore_test_root/data" XDG_CONFIG_HOME="$lore_test_root/config" \
##   XDG_CACHE_HOME="$lore_test_root/cache" godot --headless --fixed-fps 60 \
##     --path lore_coast --script res://tools/test_first_walk.gd
## The existing --smoke bypasses buttons and movement. This catches broken touch
## hit testing, obstructed walking, held virtual fingers and modal/save regressions.

const GAME = preload("res://scenes/main.tscn")
var game: Node3D
var signals_seen := {"start": 0, "album": 0, "close": 0, "action": 0}
var _frames: int = 0
var _finger_position := Vector2.ZERO
var _failed: bool = false

func _initialize() -> void:
	root.size = Vector2i(1366, 1024)
	_run.call_deferred()

func _process(_delta: float) -> bool:
	_frames += 1
	if _frames > 3600:
		push_error("FIRST_WALK timeout: input did not finish the journey")
		quit(1)
	return false

func _check(condition: bool, message: String) -> void:
	if not condition:
		_failed = true
		push_error("FIRST_WALK: " + message)
		quit(1)
		assert(condition, message)

func _frames_pass(count: int) -> void:
	for unused: int in range(count):
		await physics_frame

func _touch(at: Vector2, pressed: bool, finger: int = 0) -> void:
	var event := InputEventScreenTouch.new()
	event.position = at
	event.index = finger
	event.pressed = pressed
	root.push_input(event, true)

func _tap(button: Control) -> void:
	_check(button.is_visible_in_tree(), "Cannot tap hidden control")
	var at: Vector2 = button.get_global_transform_with_canvas() * (button.size * 0.5)
	_touch(at, true)
	await _frames_pass(2)
	_touch(at, false)
	await _frames_pass(3)

func _connect_signals() -> void:
	game.hud.start_requested.connect(func(): signals_seen.start += 1)
	game.hud.album_requested.connect(func(): signals_seen.album += 1)
	game.album.closed.connect(func(): signals_seen.close += 1)
	game.hud.interact_requested.connect(func(): signals_seen.action += 1)

func _stick_start() -> void:
	var stick: Control = game.hud._stick
	_finger_position = stick.get_global_transform_with_canvas() * (stick.size * 0.5)
	_touch(_finger_position, true, 1)

func _steer_toward(target: Vector3) -> void:
	var offset: Vector3 = target - game.player.position
	offset.y = 0.0
	var local_direction: Vector3 = offset.normalized().rotated(Vector3.UP, -game.yaw)
	var stick: Control = game.hud._stick
	var at: Vector2 = stick.get_global_transform_with_canvas() * (stick.size * 0.5 + Vector2(local_direction.x, local_direction.z) * 56.0)
	var event := InputEventScreenDrag.new()
	event.index = 1
	event.position = at
	event.relative = at - _finger_position
	root.push_input(event, true)
	_finger_position = at

func _stick_stop() -> void:
	_touch(_finger_position, false, 1)
	await _frames_pass(20)
	_check(game.hud.joystick.is_zero_approx(), "Thumbstick release left movement held")

func _run() -> void:
	# Return before instantiating the scene: its _ready writes character settings.
	if OS.get_environment("XDG_DATA_HOME").is_empty() or FileAccess.file_exists("user://coast-save.json"):
		push_error("FIRST_WALK requires a fresh XDG_DATA_HOME and refuses an existing save")
		quit(1)
		return
	game = GAME.instantiate()
	root.add_child(game)
	await _frames_pass(5)
	_connect_signals()
	_check(game.collected.is_empty() and game.friends.is_empty(), "Fresh game already has progress")
	await _tap(game.hud._start_button)
	_check(game.playing and signals_seen.start == 1, "Start touch did not begin gameplay")
	print("FIRST_WALK start_requested -> playing at ", game.player.position)
	var origin: Vector3 = game.player.position
	_stick_start()
	for step: int in range(80):
		_steer_toward(Vector3(-10, 0, 18))
		await _frames_pass(6)
		if 0 in game.collected:
			break
	await _stick_stop()
	_check(game.player.position.distance_to(origin) > 7.0, "Virtual stick did not traverse the square")
	_check(game.collected == [0], "Scarlet A was not collected through ordinary walking")
	_check(game.pickups.size() == 11, "Collected treasure remains in the world")
	print("FIRST_WALK thumbstick -> Scarlet A collected at ", game.player.position)
	await _tap(game.hud._album_button)
	_check(game.album.is_open() and signals_seen.album == 1, "Album touch failed")
	_check(not game.hud.visible and game.album._found == [0], "Album does not reflect first find")
	var album_position: Vector3 = game.player.position
	await _frames_pass(20)
	_check(game.player.position.is_equal_approx(album_position), "World moved under the album")
	await _tap(game.album._cards[0])
	_check(game.album._detail.visible and game.album._detail_name.text == "Scarlet A", "Owned Scarlet A detail is not accessible")
	await _tap(game.album._detail_close)
	await _tap(game.album._close)
	_check(not game.album.is_open() and game.hud.visible and signals_seen.close == 1, "Back to Coast did not restore play")
	_check(game.hud.joystick.is_zero_approx(), "Album close retained a virtual finger")
	print("FIRST_WALK album_requested -> Scarlet A detail -> closed -> gameplay")
	_stick_start()
	for step: int in range(100):
		_steer_toward(Vector3(-12, 0, 7))
		await _frames_pass(6)
		if game.player.position.distance_to(Vector3(-12, 0, 7)) < 2.5:
			break
	await _stick_stop()
	_check(game.player.position.distance_to(Vector3(-12, 0, 7)) < 3.5, "Normal movement could not reach A")
	await _tap(game.hud._action)
	_check(signals_seen.action == 1 and game.friends == ["A"], "Action touch did not add A's portrait")
	_check(game.hud._dialogue.visible and game.hud._dialogue_speaker.text == "A", "A's dialogue was not shown")
	print("FIRST_WALK action_requested -> A dialogue + portrait at ", game.player.position)
	var saved: Variant = JSON.parse_string(FileAccess.get_file_as_string(game.save_path))
	_check(saved is Dictionary and saved.collected.size() == 1 and float(saved.collected[0]) == 0.0 and saved.friends == ["A"], "Automatic save lost first keepsake or friendship")
	game.queue_free()
	await _frames_pass(3)
	game = GAME.instantiate()
	root.add_child(game)
	await _frames_pass(5)
	_connect_signals()
	_check(game.collected == [0] and game.friends == ["A"] and game.pickups.size() == 11, "New scene did not restore progress")
	_check(game.hud._start_button.text.begins_with("CONTINUE"), "Saved game did not offer Continue")
	await _tap(game.hud._start_button)
	await _tap(game.hud._album_button)
	await _tap(game.album._set_buttons[4])
	_check(game.album._selected_set == 3 and game.album._friends == ["A"], "Restored A portrait is absent from Friends page")
	await _tap(game.album._cards[0])
	_check(game.album._detail_name.text == "A" and game.album._detail_status.text == "A FRIENDSHIP TO KEEP", "Restored A portrait does not open as owned")
	await _tap(game.album._detail_close)
	await _tap(game.album._close)
	_check(signals_seen == {"start": 2, "album": 2, "close": 2, "action": 1}, "Unexpected repeated or missing UI signals")
	if _failed:
		return
	print("FIRST_WALK_OK: real touch Start, stick walk, Scarlet A, Album/detail/back, walk/talk A, automatic save, scene reload, owned Friends page; signals=", signals_seen)
	quit(0)
