extends Node3D
## Runnable foundation, not the finished TestFlight game. See HANDOFF.md.
const Album = preload("res://scripts/album.gd")
const Trail = preload("res://scripts/collection_trail.gd")
const Keepsakes = preload("res://scripts/collectibles.gd")
const Lighthouse = preload("res://scripts/lighthouse.gd")
const FRIENDS = ["A", "F", "One", "Two", "Three", "Digit1"]
const WORKSHOP := Vector3(-19, 0, 23)
var album: CanvasLayer
var lighthouse: Node3D
var friends: Array = []
var lighthouse_stage := 0
var reduced_motion := false
const World = preload("res://scripts/world.gd")
const Actors = preload("res://scripts/actors.gd")
const HUD = preload("res://scripts/hud.gd")
var world: Node3D
var hud: CanvasLayer
var player: CharacterBody3D
var avatar: Node3D
var title_model: Node3D
var title_stage: Node3D
var car: CharacterBody3D
var car_visual: Node3D
var camera: Camera3D
var npcs: Array[Dictionary] = []
var pickups: Array[Node3D] = []
var collected: Array = []
var character: String = "A"
var playing: bool = false
var paused: bool = false
var driving: bool = false
var boosting: bool = false
var sound_enabled: bool = true
var yaw: float = 1.05
var pitch: float = 0.20
var car_speed: float = 0.0
var elapsed: float = 0.0
var status_timer: float = 0.0
var audio: Dictionary = {}
var save_path: String = "user://coast-save.json"
const PICKUP_POSITIONS = Trail.POSITIONS

func _ready() -> void:
	if "--smoke" in OS.get_cmdline_user_args():
		save_path = "user://smoke-%d.json" % OS.get_process_id()
	_load_save()
	_make_lighting()
	world = World.new()
	add_child(world)
	world.set_reduced_motion(reduced_motion)
	player = _body("Player", Vector3(0.8,1.8,0.8))
	player.position = world.get_spawn()
	_set_character(character)
	car = _body("BeachBuggy", Vector3(1.9,1.3,3.8))
	car.position = Vector3(7,0.1,20)
	car_visual = Actors.create_vehicle(Color("45bdba"))
	car.add_child(car_visual)
	camera = Camera3D.new()
	camera.fov = 62
	camera.far = 700
	add_child(camera)
	camera.position = Vector3(5,5.8,28)
	camera.look_at(Vector3(-18,3,-10))
	_make_title_stage()
	camera.current = true
	lighthouse = Lighthouse.new()
	lighthouse.position = WORKSHOP
	add_child(lighthouse)
	lighthouse.set_stage(lighthouse_stage)
	_spawn_npcs()
	_spawn_pickups()
	# Headless CI has no audio device; validate the generated WAVs separately.
	AudioServer.set_bus_mute(0, not sound_enabled)
	if DisplayServer.get_name() != "headless": _load_audio()
	hud = HUD.new()
	add_child(hud)
	album = Album.new()
	add_child(album)
	album.closed.connect(_close_book)
	hud.album_requested.connect(_open_book)
	hud.motion_changed.connect(_set_motion)
	hud.apply_settings(character, sound_enabled, reduced_motion)
	hud.start_requested.connect(_start)
	hud.interact_requested.connect(_interact)
	hud.jump_requested.connect(_jump)
	hud.sprint_changed.connect(func(active: bool): boosting = active)
	hud.pause_requested.connect(_pause)
	hud.resume_requested.connect(_resume)
	hud.reset_requested.connect(_reset)
	hud.character_selected.connect(_set_character)
	hud.map_requested.connect(func(): hud.toggle_map())
	hud.sound_toggled.connect(_sound_toggle)
	hud.show_title(not collected.is_empty() or not friends.is_empty())
	if "--smoke" in OS.get_cmdline_user_args():
		_smoke.call_deferred()

func _body(body_name: String, size: Vector3) -> CharacterBody3D:
	var body := CharacterBody3D.new()
	body.name = body_name
	body.collision_layer = 2
	body.collision_mask = 1
	body.floor_snap_length = 0.5
	var shape := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = size
	shape.shape = box
	shape.position.y = size.y * 0.5
	body.add_child(shape)
	add_child(body)
	return body

func _make_lighting() -> void:
	var env := Environment.new()
	env.background_mode = Environment.BG_SKY
	var sky := Sky.new()
	var sky_mat := ProceduralSkyMaterial.new()
	sky_mat.sky_top_color = Color("659fbc")
	sky_mat.sky_horizon_color = Color("c3dbe5")
	sky_mat.ground_horizon_color = Color("c3dbe5")
	sky_mat.ground_bottom_color = Color("7d9d99")
	sky.sky_material = sky_mat
	env.sky = sky
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("c8dce9")
	env.ambient_light_energy = 0.4
	env.tonemap_mode = Environment.TONE_MAPPER_LINEAR
	env.reflected_light_source = Environment.REFLECTION_SOURCE_DISABLED
	env.fog_enabled = true
	env.fog_light_color = Color("d0d8d5")
	env.fog_density = 0.00065
	var environment := WorldEnvironment.new()
	environment.environment = env
	add_child(environment)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-38,-28,0)
	sun.light_color = Color("fff2dc")
	sun.light_energy = 0.35
	sun.shadow_enabled = true
	sun.directional_shadow_max_distance = 100
	add_child(sun)

func _set_character(kind: String) -> void:
	character = kind
	if player == null: return
	if is_instance_valid(avatar):
		player.remove_child(avatar)
		avatar.queue_free()
	avatar = Actors.create_character(kind)
	player.add_child(avatar)
	_update_title_model()
	_save()

func _make_title_stage() -> void:
	title_stage = Node3D.new()
	camera.add_child(title_stage)
	title_stage.position = Vector3(1.63, -1.25, -3.9)
	var plinth := MeshInstance3D.new()
	var drum := CylinderMesh.new()
	drum.top_radius = 1.06
	drum.bottom_radius = 1.10
	drum.height = 0.16
	plinth.position.y = -0.08
	plinth.mesh = drum
	var lacquer := StandardMaterial3D.new()
	lacquer.albedo_color = Color("479b98")
	plinth.material_override = lacquer
	title_stage.add_child(plinth)
	_update_title_model()

func _update_title_model() -> void:
	if not is_instance_valid(title_stage): return
	if is_instance_valid(title_model):
		title_stage.remove_child(title_model)
		title_model.queue_free()
	title_model = Actors.create_character(character)
	title_stage.add_child(title_model)
	title_model.rotation.y = PI - 0.21
	title_model.scale = Vector3.ONE * 1.15

func _spawn_npcs() -> void:
	var kinds := FRIENDS
	var positions := [Vector3(-12,0,7),Vector3(-20,0,-18),Vector3(15,0,9),Vector3(110,0,15),Vector3(13,0,-13),Vector3(-17,0,22)]
	var lines := [
		"A for adventure! My red keepsake is here in Lore Square. Follow the diamond on your map.",
		"I hid a little F of my own. Here's a clue. It likes to sit where it can see the road!",
		"One friend, one portrait! Look in your field guide. I'll always be right here for a hello.",
		"Two ways to see the pier! Walk the boardwalk with me, or try the buggy along Ocean Drive.",
		"A crown needs three jewels! My golden crown is up Palm Walk. I've saved you a page for it.",
		"I'm building a lighthouse for the square. For each page of four keepsakes, come back and fit one piece!"
	]
	for i in range(kinds.size()):
		var actor: Node3D = Actors.create_character(kinds[i])
		actor.position = positions[i]
		actor.rotation.y = PI
		add_child(actor)
		npcs.append({"node":actor,"kind":kinds[i],"text":lines[i]})

func _spawn_pickups() -> void:
	for i in range(PICKUP_POSITIONS.size()):
		if i in collected: continue
		var token: Node3D = Keepsakes.create_token(i)
		token.position = PICKUP_POSITIONS[i]
		token.set_meta("id",i)
		add_child(token)
		pickups.append(token)

func _start() -> void:
	playing = true
	paused = false
	title_stage.hide()
	camera.position = player.position + Vector3(sin(yaw)*7.8,4.2,cos(yaw)*7.8)
	hud.start_game()
	hud.show_toast("Welcome to Lore Coast. Meet A beside the square!")
	_play("click")

func _physics_process(delta: float) -> void:
	if not playing or paused or album.is_open(): return
	var move := Vector2(Input.get_axis("ui_left","ui_right"),Input.get_axis("ui_up","ui_down"))
	move += Vector2(float(Input.is_physical_key_pressed(KEY_D))-float(Input.is_physical_key_pressed(KEY_A)),float(Input.is_physical_key_pressed(KEY_S))-float(Input.is_physical_key_pressed(KEY_W)))
	move += hud.joystick
	move = move.limit_length()
	if hud.has_modal(): return
	var boost: bool = boosting or Input.is_physical_key_pressed(KEY_SHIFT)
	if driving:
		var target: float = -move.y * (24.0 if boost else 15.0)
		car_speed = move_toward(car_speed,target,delta * (13 if absf(target)>0.1 else 9))
		car.rotation.y -= move.x * delta * 1.5 * clampf(car_speed/6.0,-1,1)
		var forward: Vector3 = -car.global_basis.z
		car.velocity = forward * car_speed + Vector3(0,car.velocity.y-20*delta,0)
		car.move_and_slide()
		if car.get_slide_collision_count()>0 and absf(car.velocity.dot(forward))<absf(car_speed)*0.6: car_speed *= 0.8
		Actors.animate_vehicle(car_visual,car_speed*delta,move.x)
		player.position = car.position
		yaw = lerp_angle(yaw,car.rotation.y,delta*2.5)
	else:
		var direction := Vector3(move.x,0,move.y).rotated(Vector3.UP,yaw)
		var speed: float = 9.0 if boost else 5.8
		player.velocity.x = move_toward(player.velocity.x,direction.x*speed,delta*24)
		player.velocity.z = move_toward(player.velocity.z,direction.z*speed,delta*24)
		if not player.is_on_floor(): player.velocity.y -= 20*delta
		player.move_and_slide()
		if direction.length()>0.1: avatar.rotation.y = lerp_angle(avatar.rotation.y,atan2(-direction.x,-direction.z),delta*12)
		Actors.animate_character(avatar,elapsed,move.length()>0.1)
	if player.position.y < -8:
		player.position = world.get_spawn()
		car.position = Vector3(7,0.2,20)
		car.velocity = Vector3.ZERO
		player.velocity = Vector3.ZERO
		car_speed = 0.0
	for token in pickups.duplicate():
		if token.position.distance_to(player.position+Vector3.UP)<(2.7 if driving else 1.6):
			var discovery := Trail.collect(collected, int(token.get_meta("id")))
			collected = discovery.collected
			pickups.erase(token)
			token.queue_free()
			if not discovery.changed: continue
			_save()
			_play("pickup" if discovery.set_completed == "" else "complete")
			hud.show_toast(discovery.reward if discovery.set_completed == "" else "%s complete! Your next lighthouse piece is ready." % discovery.set_completed)

func _open_book() -> void:
	if not playing or paused or album.is_open(): return
	hud.clear_touch()
	hud.hide()
	album.open_book(collected, friends)

func _close_book() -> void:
	hud.show()
	hud.clear_touch()

func _set_motion(reduced: bool) -> void:
	reduced_motion = reduced
	world.set_reduced_motion(reduced)
	_save()

func _at_workbench() -> bool:
	return not driving and player.position.distance_to(WORKSHOP) < 4.3

func _can_build() -> bool:
	return lighthouse_stage < Lighthouse.earned_stages(collected)

func _finish_if_ready() -> void:
	if lighthouse_stage == 3 and friends.size() == FRIENDS.size():
		paused = true
		hud.show_completion()
		_play("complete")

func _process(delta: float) -> void:
	if not playing and is_instance_valid(title_model):
		Actors.animate_character(title_model,elapsed,false)
	if not paused and not album.is_open() and not reduced_motion: elapsed += delta
	for npc in npcs: Actors.animate_character(npc.node,elapsed,false)
	for token in pickups:
		if not reduced_motion and not paused and not album.is_open(): token.rotation.y += delta * 0.7
		token.position.y = 1.6 + sin(elapsed*2+float(token.get_meta("id")))*0.16
	if not playing: return
	if not paused and not album.is_open():
		yaw -= hud.look_delta.x*0.004
		pitch = clampf(pitch+hud.look_delta.y*0.003,0.1,0.9)
		hud.look_delta = Vector2.ZERO
		var focus: Vector3 = player.position+Vector3.UP*1.3
		var distance: float = 11.5 if driving else 7.8
		var offset := Vector3(sin(yaw)*cos(pitch)*distance,sin(pitch)*distance+1.3,cos(yaw)*cos(pitch)*distance)
		var desired: Vector3 = focus+offset
		var query := PhysicsRayQueryParameters3D.create(focus,desired,1)
		var hit := get_world_3d().direct_space_state.intersect_ray(query)
		if not hit.is_empty(): desired = hit.position+hit.normal*0.45
		camera.position = camera.position.lerp(desired,1-exp(-delta*8))
		camera.look_at(focus)
	status_timer -= delta
	if status_timer<=0:
		status_timer = 0.15
		var guide := Trail.guidance(collected, player.position)
		var objective: String = guide.objective
		var hint: String = guide.hint
		var target: Vector3 = guide.position
		var has_target: bool = not guide.complete
		if _can_build():
			objective = "Fit a lighthouse piece in Lore Square"
			hint = "Visit the model table beside Digit 1."
			target = WORKSHOP
			has_target = true
		elif guide.complete:
			for npc in npcs:
				if npc.kind not in friends:
					objective = "Meet %s for a portrait" % Album.friend_name(npc.kind)
					hint = "Say hello at the diamond on your map."
					target = npc.node.position
					has_target = true
					break
		if driving: hint = "Action to hop out. Jump / Brake stops the buggy."
		elif player.position.distance_to(car.position)<5: hint = "Action • Drive the beach buggy"
		for npc in npcs:
			if not driving and player.position.distance_to(npc.node.position)<3.5:
				hint = "Action • Talk to " + Album.friend_name(npc.kind)
		if _at_workbench() and _can_build(): hint = "Action • Fit piece %d of 3" % (lighthouse_stage+1)
		hud.update_status(world.get_district(player.position),collected.size(),PICKUP_POSITIONS.size(),objective,hint,absf(car_speed),driving)
		var markers: Array = [{"position":car.position,"color":Color("49beba")}]
		for npc in npcs: markers.append({"position":npc.node.position,"color":Color("f2af81")})
		if has_target: markers.append({"position":target,"target":true})
		hud.set_minimap(player.position,yaw,markers)

func _unhandled_input(event: InputEvent) -> void:
	if not playing or album.is_open(): return
	if event is InputEventKey and event.pressed and not event.echo:
		match event.physical_keycode:
			KEY_E: _interact()
			KEY_SPACE: _jump()
			KEY_ESCAPE: _resume() if paused else _pause()
			KEY_M:
				if not paused: hud.toggle_map()
			KEY_B: _open_book()
	if event is InputEventMouseMotion and Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT) and playing and not paused:
		yaw -= event.relative.x*0.005
		pitch = clampf(pitch+event.relative.y*0.003,0.1,0.9)

func _interact() -> void:
	if not playing or paused or album.is_open(): return
	if hud.has_modal(): return
	if _at_workbench() and _can_build():
		lighthouse_stage += 1
		lighthouse.set_stage(lighthouse_stage, not reduced_motion)
		_save()
		hud.show_toast(["The foundation is in place!", "The lantern room is ready!", "Your lighthouse is shining!"][lighthouse_stage-1])
		_play("complete")
		_finish_if_ready()
		return
	if driving:
		driving = false
		avatar.visible = true
		player.position = car.position+car.global_basis.x*3
		player.velocity = Vector3.ZERO
		car_speed = 0
		_save()
		return
	for npc in npcs:
		if player.position.distance_to(npc.node.position)<3.5:
			var first_meeting: bool = npc.kind not in friends
			if first_meeting:
				friends.append(npc.kind)
				_save()
				_play("pickup")
				hud.show_toast("%s's portrait is in your field guide." % Album.friend_name(npc.kind))
			hud.show_dialogue(Album.friend_name(npc.kind),npc.text)
			if first_meeting: _finish_if_ready()
			return
	if player.position.distance_to(car.position)<5:
		driving = true
		avatar.visible = false
		yaw = car.rotation.y
		hud.show_toast("Beach buggy • Forward/back to drive • Left/right to steer")

func _jump() -> void:
	if driving and not paused and not hud.has_modal() and not album.is_open():
		car_speed = 0
		return
	if playing and not paused and not driving and player.is_on_floor() and not hud.has_modal():
		player.velocity.y = 8
		_play("jump")

func _pause() -> void:
	if not playing or album.is_open(): return
	paused = true
	hud.clear_touch()
	hud.show_pause()
	_save()

func _resume() -> void:
	paused = false
	hud.hide_pause()

func _reset() -> void:
	friends.clear()
	lighthouse_stage = 0
	lighthouse.set_stage(0)
	collected.clear()
	for token in pickups: token.queue_free()
	pickups.clear()
	_spawn_pickups()
	driving = false
	avatar.visible = true
	player.position = world.get_spawn()
	player.velocity = Vector3.ZERO
	car.position = Vector3(7,0.1,20)
	car.rotation = Vector3.ZERO
	car_speed = 0
	_save()
	_resume()

func _load_save() -> void:
	if not FileAccess.file_exists(save_path): return
	var parsed = JSON.parse_string(FileAccess.get_file_as_string(save_path))
	if parsed is Dictionary:
		character = str(parsed.get("character","A"))
		if not character in FRIENDS: character = "A"
		collected = Trail.normalize_collected(parsed)
		var saved_friends = parsed.get("friends", [])
		if saved_friends is Array:
			for kind in saved_friends:
				if kind in FRIENDS and kind not in friends: friends.append(kind)
		var stage = parsed.get("lighthouse", 0)
		if stage is int or stage is float:
			lighthouse_stage = clampi(int(stage), 0, Lighthouse.earned_stages(collected))
		reduced_motion = parsed.get("reduced_motion", false) == true
		sound_enabled = parsed.get("sound", true) == true

func _save() -> void:
	var temporary := save_path + ".tmp"
	var file := FileAccess.open(temporary, FileAccess.WRITE)
	if file == null: return
	file.store_string(JSON.stringify({"version":2,"character":character,"collected":collected,
		"friends":friends,"lighthouse":lighthouse_stage,"reduced_motion":reduced_motion,"sound":sound_enabled}))
	file.flush()
	var error := file.get_error()
	file.close()
	if error == OK: error = DirAccess.rename_absolute(temporary, save_path)
	if error != OK: push_warning("Progress could not be saved: %s" % error_string(error))

func _notification(what: int) -> void:
	if what==NOTIFICATION_APPLICATION_PAUSED or what==NOTIFICATION_WM_CLOSE_REQUEST: _save()

func _load_audio() -> void:
	for key in ["music","ambience","pickup","complete","jump","click","engine"]:
		var path: String = "res://assets/audio/"+key+".wav"
		if not ResourceLoader.exists(path): continue
		var stream = load(path)
		if key in ["music","ambience","engine"] and stream is AudioStreamWAV:
			stream.loop_mode = AudioStreamWAV.LOOP_FORWARD
			stream.loop_end = int(stream.get_length()*stream.mix_rate)
		var speaker := AudioStreamPlayer.new()
		speaker.stream = stream
		speaker.volume_db = -16 if key=="music" else -12
		add_child(speaker)
		audio[key] = speaker
		if key in ["music","ambience"]: speaker.play()

func _play(key: String) -> void:
	if sound_enabled and audio.has(key): audio[key].play()

func _sound_toggle(enabled: bool) -> void:
	sound_enabled = enabled
	AudioServer.set_bus_mute(0,not enabled)
	_save()

func _smoke() -> void:
	_start()
	await get_tree().physics_frame
	assert(player != null and camera != null and world.get_child_count()>100)
	assert(npcs.size()==6)
	assert(pickups.size()+collected.size()==PICKUP_POSITIONS.size())
	player.position = car.position+Vector3(2,0,0)
	_interact()
	assert(driving)
	_interact()
	assert(not driving)
	_pause()
	assert(paused)
	_resume()
	assert(not paused)
	_open_book()
	assert(album.is_open())
	album.close_book()
	for npc in npcs:
		player.position = npc.node.position
		_interact()
	assert(friends.size() == FRIENDS.size())
	for point in Trail.POSITIONS:
		player.position = point - Vector3.UP
		_physics_process(0.016)
	assert(collected.size() == 12 and pickups.is_empty())
	player.position = WORKSHOP
	for stage in range(1, 4):
		_interact()
		assert(lighthouse_stage == stage)
	assert(paused)
	friends.clear()
	collected = []
	lighthouse_stage = 0
	_load_save()
	assert(friends.size() == 6 and collected.size() == 12 and lighthouse_stage == 3)
	DirAccess.remove_absolute(save_path)
	print("COAST_SMOKE_OK: 12 keepsakes, 6 portraits, album, driving, lighthouse, completion and save reload")
	get_tree().quit()
