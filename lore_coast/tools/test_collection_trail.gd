extends SceneTree

const Trail = preload("res://scripts/collection_trail.gd")
var failures: int = 0


func _initialize() -> void:
	_check(Trail.POSITIONS.size() == 12, "All twelve save IDs retain their canonical positions")
	_check(Trail.POSITIONS[0] == Vector3(-10, 1.6, 18), "First pickup stays beside the square spawn")
	_check(Trail.POSITIONS[11] == Vector3(116, 1.6, 96), "Last pickup stays at the south boardwalk")
	_check(Trail.entry(-1).is_empty() and Trail.entry(12).is_empty(), "Invalid entries cannot index the album")
	var legacy: Variant = JSON.parse_string('{"collected":[0,1,1,3,11],"version":1}')
	_check(Trail.normalize_collected(legacy) == [0, 1, 3, 11], "Legacy JSON floats migrate to unique integer IDs")
	var damaged: Array = [-1, 0, 0.0, 1.0, 1.8, 12, INF, NAN, "2", true, null]
	_check(Trail.normalize_collected(damaged) == [0, 1], "Malformed and fractional IDs do not award collectibles")
	_check(Trail.normalize_collected({"collected": "invalid"}).is_empty(), "Invalid save structure is recoverable")
	_check(Trail.next_id([0, 2, 3]) == 1, "Next target is deterministic even after collecting out of order")
	var start := Trail.guidance([], Vector3(0, 0, 18))
	_check(start["next_id"] == 0 and start["bearing"] == "West" and start["distance"] == 10, "Spawn guidance uses actual world bearing/distance")
	_check(str(start["objective"]).contains(str(Trail.entry(0)["name"])), "Objective names the specific missing collectible")
	var north := Trail.guidance([], Trail.POSITIONS[0] + Vector3(0, 0, 10))
	_check(north["bearing"] == "North" and north["distance"] == 10, "Negative Z is north")
	var nearby := Trail.guidance([], Trail.POSITIONS[0] + Vector3(0, -1, 1))
	_check(nearby["nearby"] and str(nearby["hint"]).contains("Walk into"), "Nearby hint explains how to collect")
	var empty: Array[int] = []
	_check(not Trail.collect(empty, -1)["changed"] and empty.is_empty(), "Invalid pickup cannot mutate progress")
	var found: Array[int] = []
	var set_events: Array[String] = []
	var completion_events: int = 0
	for index: int in [11, 7, 3, 10, 6, 2, 9, 5, 1, 8, 4, 0]:
		var before := found.duplicate()
		var result := Trail.collect(found, index)
		_check(result["changed"], "New out-of-order pickup %d is accepted" % index)
		_check(found == before, "Pure collection function preserves caller input")
		found = result["collected"]
		if not str(result["set_completed"]).is_empty():
			set_events.append(str(result["set_completed"]))
		if result["album_completed"]:
			completion_events += 1
		var replay := Trail.collect(found, index)
		_check(not replay["changed"] and replay["reward"] == "", "Duplicate pickup cannot replay reward")
	_check(found.size() == 12 and Trail.next_id(found) == -1, "All twelve collected in arbitrary order finish the trail")
	_check(set_events.size() == 3 and completion_events == 1, "Each distinct set and the album complete exactly once")
	var final_guidance := Trail.guidance(found, Vector3.ZERO)
	_check(final_guidance["complete"] and final_guidance["next_id"] == -1, "Completed save has no stale waypoint")
	_check(str(final_guidance["hint"]).contains("Revisit"), "Completion allows calm continued exploration")
	var reloaded: Variant = JSON.parse_string(JSON.stringify({"version": 1, "collected": found}))
	_check(Trail.normalize_collected(reloaded) == found and Trail.next_id(Trail.normalize_collected(reloaded)) == -1, "Completed progress survives JSON save/load")
	_check(not Trail.collect(Trail.normalize_collected(reloaded), 11)["changed"], "Reload cannot replay completion")
	var progress := Trail.set_progress(found)
	for page: Dictionary in progress:
		_check(page["total"] == 4 and page["found"] == 4 and page["complete"], "Every album set contains four distinct finds")
	if failures == 0:
		print("COAST_TRAIL_TEST_OK: legacy save migration, world guidance, out-of-order collection, set rewards, completion replay")
	quit(1 if failures > 0 else 0)


func _check(condition: bool, message: String) -> void:
	if not condition:
		failures += 1
		push_error(message)
