extends Node3D
## Runnable foundation, not the finished TestFlight game. See HANDOFF.md.
const World = preload("res://scripts/world.gd")
const Actors = preload("res://scripts/actors.gd")
const HUD = preload("res://scripts/hud.gd")
var world: Node3D
var hud: CanvasLayer
var player: CharacterBody3D
var avatar: Node3D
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
var yaw: float = 0.0
var pitch: float = 0.42
var car_speed: float = 0.0
var elapsed: float = 0.0
var status_timer: float = 0.0
var audio: Dictionary = {}
var save_path: String = "user://coast-save.json"
const PICKUP_POSITIONS = [Vector3(-10,1.6,18),Vector3(-18,1.6,12),Vector3(15,1.6,18),Vector3(22,1.6,8),Vector3(18,1.6,-20),Vector3(0,1.6,-45),Vector3(0,1.6,-70),Vector3(48,1.6,0),Vector3(72,1.6,0),Vector3(96,1.6,30),Vector3(96,1.6,65),Vector3(116,1.6,96)]

func _ready() -> void:
	_load_save()
	_make_lighting()
	world = World.new()
	add_child(world)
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
	camera.position = Vector3(48,36,65)
	camera.look_at(Vector3(0,3,0))
	camera.current = true
	_spawn_npcs()
	_spawn_pickups()
	# Headless CI has no audio device; validate the generated WAVs separately.
	if DisplayServer.get_name() != "headless": _load_audio()
	hud = HUD.new()
	add_child(hud)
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
	hud.show_title(not collected.is_empty())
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
	sky_mat.sky_horizon_color = Color("f2cbb1")
	sky_mat.ground_horizon_color = Color("f2cbb1")
	sky_mat.ground_bottom_color = Color("7d9d99")
	sky.sky_material = sky_mat
	env.sky = sky
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("c8dce9")
	env.ambient_light_energy = 0.75
	env.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	env.fog_enabled = true
	env.fog_light_color = Color("e6cbb4")
	env.fog_density = 0.0012
	var environment := WorldEnvironment.new()
	environment.environment = env
	add_child(environment)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-38,-28,0)
	sun.light_color = Color("ffe0b3")
	sun.light_energy = 1.35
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
	_save()

func _spawn_npcs() -> void:
	var kinds := ["A","F","One","Two","Three"]
	var positions := [Vector3(-12,0,7),Vector3(-20,0,-18),Vector3(15,0,9),Vector3(110,0,15),Vector3(13,0,-13)]
	var lines := ["A is for adventure! Follow the golden sparks through Lore Square, then borrow the turquoise buggy.","F here. I found a shortcut... but exploring is half the fun. The Color Quarter is west of here!","One little step can start a big adventure. Can you find every golden spark?","Two is better with a friend! The boardwalk and beach are just east of Ocean Drive.","One, two, three... welcome to Lore Coast! More missions and building challenges are coming next."]
	for i in range(kinds.size()):
		var actor: Node3D = Actors.create_character(kinds[i])
		actor.position = positions[i]
		actor.rotation.y = PI
		add_child(actor)
		npcs.append({"node":actor,"kind":kinds[i],"text":lines[i]})

func _spawn_pickups() -> void:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color("ffcf58")
	mat.metallic = 0.55
	mat.roughness = 0.25
	mat.emission_enabled = true
	mat.emission = Color("ce8529")
	mat.emission_energy_multiplier = 0.3
	for i in range(PICKUP_POSITIONS.size()):
		if i in collected: continue
		var token := MeshInstance3D.new()
		var mesh := TorusMesh.new()
		mesh.inner_radius = 0.28
		mesh.outer_radius = 0.52
		mesh.rings = 16
		mesh.ring_segments = 8
		token.mesh = mesh
		token.material_override = mat
		token.position = PICKUP_POSITIONS[i]
		token.rotation.x = PI/2
		token.set_meta("id",i)
		add_child(token)
		pickups.append(token)

func _start() -> void:
	playing = true
	paused = false
	hud.start_game()
	hud.show_toast("Welcome to Lore Coast. Meet A beside the square!")
	_play("click")

func _physics_process(delta: float) -> void:
	if not playing or paused: return
	var move := Vector2(Input.get_axis("ui_left","ui_right"),Input.get_axis("ui_up","ui_down"))
	move += Vector2(float(Input.is_physical_key_pressed(KEY_D))-float(Input.is_physical_key_pressed(KEY_A)),float(Input.is_physical_key_pressed(KEY_S))-float(Input.is_physical_key_pressed(KEY_W)))
	move += hud.joystick
	move = move.limit_length()
	if hud.has_modal(): move = Vector2.ZERO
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
	if player.position.y < -8: player.position = world.get_spawn(); car.position = Vector3(7,0.2,20)
	for token in pickups.duplicate():
		if token.position.distance_to(player.position+Vector3.UP)<(2.7 if driving else 1.6):
			collected.append(token.get_meta("id"))
			pickups.erase(token)
			token.queue_free()
			_play("pickup")
			_save()
			if collected.size()==PICKUP_POSITIONS.size(): hud.show_toast("All sparks found! The coast is yours to explore."); _play("complete")

func _process(delta: float) -> void:
	elapsed += delta
	for npc in npcs: Actors.animate_character(npc.node,elapsed,false)
	for token in pickups:
		token.rotation.z += delta
		token.position.y = 1.6 + sin(elapsed*2+float(token.get_meta("id")))*0.16
	if not playing: return
	if not paused:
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
		var hint := "Explore the coast • E to talk or drive"
		if driving: hint = "E / ACTION to hop out • BOOST to accelerate"
		elif player.position.distance_to(car.position)<5: hint = "E / ACTION • Drive the beach buggy"
		for npc in npcs:
			if player.position.distance_to(npc.node.position)<3.5: hint = "E / ACTION • Talk to "+npc.kind
		hud.update_status(world.get_district(player.position),collected.size(),PICKUP_POSITIONS.size(),"Find the golden sparks • Explore every neighborhood",hint,absf(car_speed)*3.6 if driving else 0.0,driving)
		var markers: Array = [{"position":car.position,"color":Color("49beba")}]
		for npc in npcs: markers.append({"position":npc.node.position,"color":Color("f2af81")})
		hud.set_minimap(player.position,yaw,markers)

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo:
		match event.physical_keycode:
			KEY_E: _interact()
			KEY_SPACE: _jump()
			KEY_ESCAPE: _resume() if paused else _pause()
			KEY_M: hud.toggle_map()
	if event is InputEventMouseMotion and Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT) and playing and not paused:
		yaw -= event.relative.x*0.005
		pitch = clampf(pitch+event.relative.y*0.003,0.1,0.9)

func _interact() -> void:
	if not playing or paused: return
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
			hud.show_dialogue(npc.kind,npc.text)
			return
	if player.position.distance_to(car.position)<5:
		driving = true
		avatar.visible = false
		yaw = car.rotation.y
		hud.show_toast("Beach buggy • Forward/back to drive • Left/right to steer")

func _jump() -> void:
	if playing and not paused and not driving and player.is_on_floor() and not hud.has_modal():
		player.velocity.y = 8
		_play("jump")

func _pause() -> void:
	if not playing: return
	paused = true
	hud.clear_touch()
	hud.show_pause()
	_save()

func _resume() -> void:
	paused = false
	hud.hide_pause()

func _reset() -> void:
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
		if not character in ["A","F","One","Two","Three"]: character = "A"
		var saved = parsed.get("collected",[])
		if saved is Array:
			for value in saved:
				if value is float or value is int:
					var index: int = int(value)
					if index>=0 and index<PICKUP_POSITIONS.size() and not index in collected: collected.append(index)

func _save() -> void:
	var file := FileAccess.open(save_path,FileAccess.WRITE)
	if file: file.store_string(JSON.stringify({"version":1,"character":character,"collected":collected}))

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

func _smoke() -> void:
	_start()
	await get_tree().physics_frame
	assert(player != null and camera != null and world.get_child_count()>100)
	assert(npcs.size()==5)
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
	print("COAST_SMOKE_OK: world, actors, HUD, driving entry/exit, pause, pickups")
	get_tree().quit()
