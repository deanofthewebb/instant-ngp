"""Prepare Nine for the listening bench: nine cell pivots and one floor-pivot feature mesh."""
import hashlib
import json
from pathlib import Path
import struct

from coast_group_character import arrays, pack_mesh

CELLS = [f"Nine_Cell{i+1:02}" for i in range(9)]
FEATURES = "Nine_Features"


def nine_parts(data):
    magic, version, total, size, fmt = struct.unpack_from("<4sIII4s", data)
    if (magic, version, total, fmt) != (b"glTF", 2, len(data), b"JSON"):
        raise ValueError("Expected the original binary glTF")
    model = json.loads(data[20:20+size])
    binary = data[28+size:]
    nodes = {node["name"]: node for node in model["nodes"]}
    if set(nodes) != set(CELLS+[FEATURES]):
        raise ValueError("Nine must provide nine individual cubes and a feature mesh")
    out = []
    for i, name in enumerate(CELLS+[FEATURES]):
        node = nodes[name]
        if any(k in node for k in ("matrix", "rotation", "scale")):
            raise ValueError(f"Unexpected pose for {name}")
        xyz = node.get("translation", (0, 0, 0))
        center = ((i % 3 - 1)*.8, .76+(i//3)*.8, 0.) if name != FEATURES else (0., 0., 0.)
        if max(abs(v-w) for v, w in zip(xyz, center)) > 1e-5:
            raise ValueError(f"Unexpected pivot for {name}")
        batches = []
        for p in model["meshes"][node["mesh"]]["primitives"]:
            a = p["attributes"]
            positions = arrays(model, binary, a["POSITION"])
            batches.append((model["materials"][p["material"]], positions, arrays(model, binary, a["NORMAL"]),
                            [v[0] for v in arrays(model, binary, p["indices"])]))
        if name != FEATURES and (len(batches) != 1 or any(
                abs(max(v[k] for v in batches[0][1])-.4) > 1e-5 or abs(min(v[k] for v in batches[0][1])+.4) > 1e-5
                for k in range(3))):
            raise ValueError(f"Cell {name} lost its centered 80 cm cube")
        result = pack_mesh("SM_Coast"+name, batches)
        if name == FEATURES and abs(result[3][0]) > .01:
            raise ValueError("Nine's feature mesh must have feet on the floor")
        out.append(result)
    return out


def import_nine():
    import unreal
    from coast_character import import_mesh

    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    imported = project/"Saved/CoastCharacterImport"
    imported.mkdir(parents=True, exist_ok=True)
    original = project/"SourceArt/Characters/SM_CoastNine_Bench01.glb"
    for name, buffer, materials, bounds in nine_parts(original.read_bytes()):
        source = imported/(name+".glb")
        if not source.is_file() or source.read_bytes() != buffer:
            source.write_bytes(buffer)
        import_mesh(source, hashlib.sha256(buffer).hexdigest(), materials, bounds, "/Game/Coast/Characters/Nine")
