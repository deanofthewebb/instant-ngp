"""Prepare Eight and Four canopy characters at floor and individual-cell pivots."""
import hashlib
import json
from pathlib import Path
import struct

from coast_group_character import arrays, pack_mesh


def opposite_grip(batches):
    mirrored=[]
    mirrored_triangles=0
    for mat, positions, normals, indices in batches:
        if mat["name"]!="Four limbs":
            mirrored.append((mat,positions,normals,indices))
            continue
        # The two disjoint sleeve surfaces sit above the soles. Mirror only
        # their lateral geometry. Reflect the winding as well as each normal.
        arms=[point[1]>.55 for point in positions]
        if not any(arms):
            mirrored.append((mat,positions,normals,indices))
            continue
        vertices=[(-x,y,z) if arm else (x,y,z) for (x,y,z),arm in zip(positions,arms)]
        shading=[(-x,y,z) if arm else (x,y,z) for (x,y,z),arm in zip(normals,arms)]
        triangles=[]
        for k in range(0,len(indices),3):
            a,b,c=indices[k:k+3]
            if not arms[a]==arms[b]==arms[c]:
                raise ValueError("Four’s arm mesh unexpectedly crosses into his planted feet")
            triangles.extend((a,c,b) if arms[a] else (a,b,c))
            mirrored_triangles+=int(arms[a])
        mirrored.append((mat,vertices,shading,triangles))
    if not mirrored_triangles:
        raise ValueError("Missing green grip surfaces")
    return mirrored


def canopy_parts(data, role):
    if role not in ("Eight", "Four"):
        raise ValueError("The canopy uses Eight and Four")
    magic, version, total, size, fmt = struct.unpack_from("<4sIII4s", data)
    if (magic, version, total, fmt) != (b"glTF", 2, len(data), b"JSON"):
        raise ValueError("Expected the original binary glTF")
    model = json.loads(data[20:20+size])
    binary = data[28+size:]
    nodes = {node["name"]: node for node in model["nodes"]}
    count = 8 if role == "Eight" else 4
    cells = [f"{role}_Cell{i+1:02}" for i in range(count)]
    features = role+"_Features"
    if set(nodes) != set(cells+[features]):
        raise ValueError(f"{role} must provide {count} individual cubes and a feature mesh")
    out = []
    for i, name in enumerate(cells+[features]):
        node = nodes[name]
        if any(k in node for k in ("matrix", "rotation", "scale")):
            raise ValueError(f"Unexpected pose for {name}")
        xyz = node.get("translation", (0, 0, 0))
        center = ((i%2-.5)*.8, .76+(i//2)*.8, 0.) if name != features else (0., 0., 0.)
        if max(abs(v-w) for v,w in zip(xyz, center)) > 1e-5:
            raise ValueError(f"Unexpected pivot for {name}")
        mesh = model["meshes"][node["mesh"]]
        batches = []
        for p in mesh["primitives"]:
            a = p["attributes"]
            mat = model["materials"][p["material"]]
            positions = arrays(model, binary, a["POSITION"])
            normals = arrays(model, binary, a["NORMAL"])
            indices = [v[0] for v in arrays(model, binary, p["indices"])]
            batches.append((mat, positions, normals, indices))
        if name != features and (len(batches) != 1 or any(abs(max(v[k] for v in positions)-.4)>1e-5 or
                abs(min(v[k] for v in positions)+.4)>1e-5 for k in range(3))):
            raise ValueError(f"Cell {name} lost its centered 80 cm cube")
        if role=="Four" and 0<i<count:
            continue
        suffix = name if role=="Eight" else ("Four_CanopyFeatures" if name==features else "Four_CanopyCell")
        result = pack_mesh("SM_Coast"+suffix, batches)
        if name==features and abs(result[3][0])>.01:
            raise ValueError(f"{role}'s feature mesh must have feet on the floor")
        out.append(result)
        if role=="Four" and name==features:
            other=pack_mesh("SM_CoastFour_CanopyFeaturesLeft",opposite_grip(batches))
            if other[3]!=result[3]:
                raise ValueError("Both handed poses must preserve the floor pivot")
            out.append(other)
    return out


def import_canopy_cast():
    import unreal
    from coast_character import import_mesh

    project=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    imported=project/"Saved/CoastCharacterImport"
    imported.mkdir(parents=True,exist_ok=True)
    for role in ("Eight", "Four"):
        original=project/"SourceArt/Characters"/f"SM_Coast{role}_Canopy01.glb"
        for name,buffer,materials,bounds in canopy_parts(original.read_bytes(),role):
            source=imported/(name+".glb")
            if not source.is_file() or source.read_bytes()!=buffer:
                source.write_bytes(buffer)
            import_mesh(source,hashlib.sha256(buffer).hexdigest(),materials,bounds,"/Game/Coast/Characters/"+role)

