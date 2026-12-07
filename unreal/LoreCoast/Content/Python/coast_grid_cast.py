"""Prepare grid-shaped characters (Nine, Ten, Twelve, Fifteen, Eighteen, Twenty, Twenty-One) with one pivot per cell and one floor-pivot feature mesh."""
import hashlib
import json
from pathlib import Path
import struct

from coast_group_character import arrays, pack_mesh


def grid_parts(data, role, columns, count):
    cells = [f"{role}_Cell{i+1:02}" for i in range(count)]
    features = role+"_Features"
    magic, version, total, size, fmt = struct.unpack_from("<4sIII4s", data)
    if (magic, version, total, fmt) != (b"glTF", 2, len(data), b"JSON"):
        raise ValueError("Expected the original binary glTF")
    model = json.loads(data[20:20+size])
    binary = data[28+size:]
    nodes = {node["name"]: node for node in model["nodes"]}
    if set(nodes) != set(cells+[features]):
        raise ValueError(f"{role} must provide {count} individual cubes and a feature mesh")
    out = []
    for i, name in enumerate(cells+[features]):
        node = nodes[name]
        if any(k in node for k in ("matrix", "rotation", "scale")):
            raise ValueError(f"Unexpected pose for {name}")
        xyz = node.get("translation", (0, 0, 0))
        center = ((i % columns - (columns-1)/2)*.8, .76+(i//columns)*.8, 0.) if name != features else (0., 0., 0.)
        if max(abs(v-w) for v, w in zip(xyz, center)) > 1e-5:
            raise ValueError(f"Unexpected pivot for {name}")
        batches = []
        for p in model["meshes"][node["mesh"]]["primitives"]:
            a = p["attributes"]
            positions = arrays(model, binary, a["POSITION"])
            batches.append((model["materials"][p["material"]], positions, arrays(model, binary, a["NORMAL"]),
                            [v[0] for v in arrays(model, binary, p["indices"])]))
        if name != features and (len(batches) != 1 or any(
                abs(max(v[k] for v in batches[0][1])-.4) > 1e-5 or abs(min(v[k] for v in batches[0][1])+.4) > 1e-5
                for k in range(3))):
            raise ValueError(f"Cell {name} lost its centered 80 cm cube")
        result = pack_mesh("SM_Coast"+name, batches)
        if name == features and abs(result[3][0]) > .01:
            raise ValueError(f"{role}'s feature mesh must have feet on the floor")
        out.append(result)
    return out


def import_grid(role, source_name, columns, count):
    import unreal
    from coast_character import import_mesh

    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    imported = project/"Saved/CoastCharacterImport"
    imported.mkdir(parents=True, exist_ok=True)
    original = project/"SourceArt/Characters"/source_name
    for name, buffer, materials, bounds in grid_parts(original.read_bytes(), role, columns, count):
        source = imported/(name+".glb")
        if not source.is_file() or source.read_bytes() != buffer:
            source.write_bytes(buffer)
        import_mesh(source, hashlib.sha256(buffer).hexdigest(), materials, bounds, "/Game/Coast/Characters/"+role)


def import_grid_cast():
    import_grid("Nine", "SM_CoastNine_Bench01.glb", 3, 9)
    import_grid("Ten", "SM_CoastTen_Duet01.glb", 2, 10)
    import_grid("Twelve", "SM_CoastTwelve_Crane01.glb", 2, 12)
    import_grid("Fifteen", "SM_CoastFifteen_Harbor01.glb", 3, 15)
    import_grid("Eighteen", "SM_CoastEighteen_Bridge01.glb", 3, 18)
    import_grid("Twenty", "SM_CoastTwenty_Garden01.glb", 4, 20)
    import_grid("TwentyOne", "SM_CoastTwentyOne_Overlook01.glb", 4, 21)
    import_grid("TwentySeven", "SM_CoastTwentySeven_Model01.glb", 3, 27)
    import_grid("ThirtySix", "SM_CoastThirtySix_Floor01.glb", 6, 36)
    import_grid("Forty", "SM_CoastForty_Doors01.glb", 8, 40)
    import_grid("TwentyFive", "SM_CoastTwentyFive_Panel01.glb", 5, 25)
    import_grid("FortyTwo", "SM_CoastFortyTwo_Routes01.glb", 7, 42)
    import_grid("Thirty", "SM_CoastThirty_Canopy01.glb", 6, 30)
    import_grid("TwentyFour", "SM_CoastTwentyFour_Trolley01.glb", 4, 24)
    import_grid("FortyFive", "SM_CoastFortyFive_Forest01.glb", 5, 45)
    import_grid("ThirtyFour", "SM_CoastThirtyFour_Dishes01.glb", 6, 34)
    import_grid("Seventeen", "SM_CoastSeventeen_Dishes01.glb", 3, 17)
    import_grid("Fifty", "SM_CoastFifty_Postcard01.glb", 10, 50)
    import_grid("FortyEight", "SM_CoastFortyEight_Lift01.glb", 8, 48)
    import_grid("ThirtyFive", "SM_CoastThirtyFive_Signal01.glb", 7, 35)
