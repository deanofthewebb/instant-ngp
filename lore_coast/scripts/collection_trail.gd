class_name CoastTrail
extends RefCounted

## Canonical collectible locations and a calm, resumable first exploration trail.
## This module is pure state/data: no scene nodes, save-file writes, or timers.
## Indices are stable save IDs. Never reorder existing positions or album entries.
const Album = preload("res://scripts/album.gd")
const POSITIONS: Array[Vector3] = [
	Vector3(-10, 1.6, 18), Vector3(-18, 1.6, 12),
	Vector3(15, 1.6, 18), Vector3(22, 1.6, 8),
	Vector3(18, 1.6, -20), Vector3(0, 1.6, -45),
	Vector3(0, 1.6, -70), Vector3(48, 1.6, 0),
	Vector3(72, 1.6, 0), Vector3(96, 1.6, 30),
	Vector3(96, 1.6, 65), Vector3(116, 1.6, 96),
]
const BEARINGS: Array[String] = ["North", "North-east", "East", "South-east", "South", "South-west", "West", "North-west"]
## Short place labels for the single-line HUD. The album retains fuller clues.
const LANDMARKS: Array[String] = [
	"West side of Lore Square", "West garden in Lore Square",
	"East garden in Lore Square", "East side of Lore Square",
	"Beside the red A monument", "Alphabet Avenue, north of the square",
	"Peach car on Alphabet Avenue", "Road east of Lore Square",
	"Approaching Ocean Drive", "South along Ocean Drive",
	"Ocean Drive, by the surf shop", "Boardwalk beside the beach pier",
]


static func normalize_collected(saved: Variant) -> Array[int]:
	## JSON saves decode numeric IDs as floats. Only whole, finite, in-range IDs
	## count; a corrupted fractional ID must not silently collect another item.
	var result: Array[int] = []
	var values: Variant = saved.get("collected", []) if saved is Dictionary else saved
	if not values is Array:
		return result
	for value: Variant in values:
		if not (value is int or value is float):
			continue
		var numeric: float = float(value)
		if not is_finite(numeric) or numeric != floor(numeric):
			continue
		if numeric < 0.0 or numeric >= float(POSITIONS.size()):
			continue
		var index := int(numeric)
		if not index in result:
			result.append(index)
	result.sort()
	return result


static func entry(index: int) -> Dictionary:
	if index < 0 or index >= POSITIONS.size():
		return {}
	var result: Dictionary = Album.get_entry(index).duplicate(true)
	result["id"] = index
	result["position"] = POSITIONS[index]
	result["landmark"] = LANDMARKS[index]
	return result


static func entries() -> Array[Dictionary]:
	var result: Array[Dictionary] = []
	for index: int in range(POSITIONS.size()):
		result.append(entry(index))
	return result


static func next_id(collected: Variant) -> int:
	var found := normalize_collected(collected)
	for index: int in range(POSITIONS.size()):
		if not index in found:
			return index
	return -1


static func guidance(collected: Variant, player_position: Vector3) -> Dictionary:
	## Direction is a world compass bearing, not a camera-relative arrow.
	## Use position for the waypoint; do not infer a collision-free straight route.
	var found := normalize_collected(collected)
	var index := next_id(found)
	if index < 0:
		return {
			"complete": true, "next_id": -1, "entry": {},
			"objective": "Album complete • All 12 treasures found",
			"hint": "The coast is yours. Revisit your favorite places or take a sunset drive.",
			"bearing": "", "heading_degrees": 0.0, "distance": 0,
			"position": player_position, "nearby": false,
		}
	var item := entry(index)
	var offset: Vector3 = POSITIONS[index] - player_position
	var horizontal := Vector2(offset.x, offset.z)
	var distance := roundi(horizontal.length())
	var heading := fposmod(rad_to_deg(atan2(offset.x, -offset.z)), 360.0)
	var compass_index := roundi(heading / 45.0) % BEARINGS.size()
	var bearing: String = BEARINGS[compass_index]
	var name: String = str(item.get("name", "Treasure"))
	var clue: String = str(item.get("clue", "Explore the marked spot"))
	var hint := "%s • %s, %d m" % [LANDMARKS[index], bearing, distance]
	if horizontal.length() <= 4.0:
		hint = "You're close! Walk into %s to add it to your album." % name
	return {
		"complete": false, "next_id": index, "entry": item,
		"objective": "Find %s • %d / %d collected" % [name, found.size(), POSITIONS.size()],
		"hint": hint, "clue": clue, "bearing": bearing, "heading_degrees": heading,
		"distance": distance, "position": POSITIONS[index],
		"nearby": horizontal.length() <= 4.0,
	}


static func set_progress(collected: Variant) -> Array[Dictionary]:
	var found := normalize_collected(collected)
	var result: Array[Dictionary] = []
	for item: Dictionary in entries():
		var set_name: String = str(item.get("set", "Coast Treasures"))
		var progress: Dictionary = {}
		for candidate: Dictionary in result:
			if candidate["name"] == set_name:
				progress = candidate
				break
		if progress.is_empty():
			progress = {"name": set_name, "found": 0, "total": 0, "complete": false, "ids": []}
			result.append(progress)
		progress["total"] = int(progress["total"]) + 1
		progress["ids"].append(item["id"])
		if int(item["id"]) in found:
			progress["found"] = int(progress["found"]) + 1
		progress["complete"] = progress["found"] == progress["total"]
	return result


static func collect(collected: Variant, index: int) -> Dictionary:
	## Apply one collection exactly once, even if the pickup signal repeats.
	## Persist result.collected, and show result.reward only when changed is true.
	var found := normalize_collected(collected)
	var result := {
		"changed": false, "collected": found, "entry": entry(index),
		"set_completed": "", "album_completed": false, "reward": "",
	}
	if index < 0 or index >= POSITIONS.size() or index in found:
		return result
	found.append(index)
	found.sort()
	result["changed"] = true
	result["collected"] = found
	result["album_completed"] = found.size() == POSITIONS.size()
	for progress: Dictionary in set_progress(found):
		if index in progress["ids"] and progress["complete"]:
			result["set_completed"] = progress["name"]
			break
	result["reward"] = completion_reward(found, index)
	return result


static func completion_reward(collected: Variant, newly_collected_id: int) -> String:
	## Convenience text for callers that already guarantee a new pickup.
	## Prefer collect() when that guarantee is not available (e.g. save replay).
	var found := normalize_collected(collected)
	if not newly_collected_id in found:
		return ""
	if found.size() == POSITIONS.size():
		return "Coast Explorer! All 12 treasures are in your album. Keep exploring at your own pace."
	for progress: Dictionary in set_progress(found):
		if newly_collected_id in progress["ids"] and progress["complete"]:
			return "%s complete! A whole page of memories, collected by you." % str(progress["name"])
	return "%s added to your album." % str(entry(newly_collected_id).get("name", "Treasure"))
