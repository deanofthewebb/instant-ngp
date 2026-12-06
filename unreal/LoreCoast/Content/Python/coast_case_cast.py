"""Reuse Six's actual studio cell, markings, casting arm and face in the case puzzle."""
import hashlib
import json
from pathlib import Path
import struct

from coast_character import import_mesh
from coast_group_character import arrays, pack_mesh


def case_parts(data):
    length = struct.unpack_from("<I", data, 12)[0]
    model = json.loads(data[20:20 + length])
    binary = data[28 + length:]
    if {node.get("name") for node in model["nodes"]} != {"SM_CoastSix_Study01", "Six_CastingArm"}:
        raise ValueError("Expected Six and her casting arm in their shared rest frame")
    groups = {"Cell": {}, "Features": {}}
    for mesh in model["meshes"]:
        for prim in mesh["primitives"]:
            mat = model["materials"][prim["material"]]
            points = arrays(model, binary, prim["attributes"]["POSITION"])
            normals = arrays(model, binary, prim["attributes"]["NORMAL"])
            indices = [v[0] for v in arrays(model, binary, prim["indices"])]
            on_cell = mat["name"] in {"Six_Indigo", "Six_Periwinkle"}
            if on_cell:
                # Take the lower-left body and pip. At shared coplanar seams
                # the neighboring cube contributes the opposite normal.
                chosen = []
                for i in range(0, len(indices), 3):
                    a, b, c = indices[i:i+3]
                    xx = [points[n][0] for n in (a,b,c)]
                    yy = [points[n][1] for n in (a,b,c)]
                    if (max(xx) <= .00001 and max(yy) <= 1.16001 and
                            not (min(xx) > -.00001 and normals[a][0] < 0) and
                            not (min(yy) > 1.15999 and normals[a][1] < 0)):
                        chosen.extend((a,b,c))
                if not chosen:
                    raise ValueError(f"Missing authored base cell geometry in {mat['name']}")
                indices = chosen
                points = [(x + .4, y - .76, z) for x,y,z in points]
            group = groups["Cell" if on_cell else "Features"]
            batch = group.setdefault(mat["name"], (mat, [], [], []))
            offset = len(batch[1])
            batch[1].extend(points)
            batch[2].extend(normals)
            batch[3].extend(i+offset for i in indices)
    return [pack_mesh("SM_CoastSix_Case_" + name, batches.values()) for name, batches in groups.items()]


def import_case_cast():
    import unreal
    from coast_cab_case_art import import_case_props
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    generated = project / "Saved/CoastCharacterImport"
    generated.mkdir(parents=True, exist_ok=True)
    source = project / "SourceArt/Characters/SM_CoastSix_Study01.glb"
    for name, data, materials, bounds in case_parts(source.read_bytes()):
        target = generated / (name + ".glb")
        if not target.exists() or target.read_bytes() != data:
            target.write_bytes(data)
        import_mesh(target, hashlib.sha256(data).hexdigest(), materials, bounds, "/Game/Coast/Characters/Six")
    import_case_props()
