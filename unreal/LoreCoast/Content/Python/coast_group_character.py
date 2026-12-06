"""Prepare the authored stack cells, faces and dock greeting for Interchange."""

import hashlib
import json
import struct
from pathlib import Path

from coast_character import import_mesh

STUDIES = {
    "Two": ("Two_Apricot", 2, {"Two_Spectacles", "Two_DanceShoes", "Two_Numberling"}),
    "Three": ("Three_Marigold", 3, {"Three_Gold", "Three_EyeRim", "Three_Numberling"}),
    "Five": ("Five_Cyan", 5, {"Five_IndigoEye", "Five_DeepBlueGlove", "Five_PalmStar", "Five_Numberling"}),
}
FIVE_HAND_MATERIALS = {"Five_DeepBlueGlove", "Five_PalmStar"}


def unpack_source(data):
    magic, version, size, n, kind = struct.unpack_from("<4sIII4s", data)
    if (magic, version, size, kind) != (b"glTF", 2, len(data), b"JSON"):
        raise ValueError("Expected a complete glTF 2.0 binary")
    gltf = json.loads(data[20 : 20 + n])
    size, kind = struct.unpack_from("<I4s", data, 20 + n)
    binary = data[28 + n :]
    if (size, kind) != (len(binary), b"BIN\0") or len(gltf["meshes"]) != 1:
        raise ValueError("Expected one joined, embedded mesh")
    if (
        gltf.get("textures")
        or len(gltf["nodes"]) != 1
        or set(gltf["nodes"][0]) != {"mesh", "name"}
        or gltf["nodes"][0]["mesh"] != 0
    ):
        raise ValueError("Expected the supplied grounded, texture-free character study")
    return gltf, binary


def arrays(gltf, binary, accessor_id):
    accessor = gltf["accessors"][accessor_id]
    view = gltf["bufferViews"][accessor["bufferView"]]
    fmt = {(5126, "VEC3"): "<3f", (5123, "SCALAR"): "<H", (5125, "SCALAR"): "<I"}
    row = struct.Struct(fmt[accessor["componentType"], accessor["type"]])
    base = accessor.get("byteOffset", 0) + view.get("byteOffset", 0)
    stride = view.get("byteStride", row.size)
    return [
        row.unpack_from(binary, base + i * stride) for i in range(accessor["count"])
    ]


def split_study(data, character):
    body, height, required = STUDIES[character]
    if character == "Five" and hashlib.sha256(data).hexdigest() not in {
        "536571f006b9344d5d007a6135006bf78cca314a8222a64c3f56f382b51899d3",
        "41abc588715d27beca866e0372babb6d4138b8aa72c20fc9a3a40cd2af1f13fb",
    }:
        raise ValueError("Five must use the original studio export or the selected rounded-glove study")
    gltf, binary = unpack_source(data)
    top = 1.18 if character == "Five" else 1.22
    pieces = {"Cell": [], "Features": []}
    if character == "Five":
        # A distinct asset name lets older installs keep their complete standing pose.
        pieces = {"Cell": [], "StationaryFeatures": [], "RaisedGlove": []}
    if height == 3:
        pieces["LeverArm"] = []
        pieces["Pupils"] = []
    for prim in gltf["meshes"][0]["primitives"]:
        material = gltf["materials"][prim["material"]]
        if (
            set(prim["attributes"]) != {"POSITION", "NORMAL"}
            or prim.get("mode", 4) != 4
        ):
            raise ValueError("Unexpected character mesh attributes or topology")
        points = arrays(gltf, binary, prim["attributes"]["POSITION"])
        normals = arrays(gltf, binary, prim["attributes"]["NORMAL"])
        indices = [i[0] for i in arrays(gltf, binary, prim["indices"])]
        selected = {key: [] for key in pieces}
        cell_count = 0
        for i in range(0, len(indices), 3):
            triangle = indices[i : i + 3]
            if material["name"] == body:
                # Coplanar faces at a cell seam have opposite normals. Keep the
                # upward lid of the base cell, leave the next cell's sole behind.
                ys = [points[v][1] for v in triangle]
                if max(ys) > top + .00001 or (
                    min(ys) > top - .00001 and normals[triangle[0]][1] < 0
                ):
                    continue
                piece = "Cell"
                cell_count += 1
            elif character == "Five":
                piece = "RaisedGlove" if material["name"] in FIVE_HAND_MATERIALS else "StationaryFeatures"
            elif material["name"] == "Three_Pupil":
                piece = "Pupils"
            elif material["name"] == "Three_Rose" and all(
                points[v][0] < -0.29 and points[v][1] > 1.25 for v in triangle
            ):
                piece = "LeverArm"
            else:
                piece = "Features"
            selected[piece].extend(triangle)
        if material["name"] == body and cell_count * height != len(indices) // 3:
            raise ValueError("Base cell did not reproduce the source cell topology")
        for piece, chosen in selected.items():
            if chosen:
                # Dock passengers keep a center pivot while boarding and forming Five.
                coords = ([(x, y - .78, z) for x, y, z in points]
                          if character == "Five" and piece == "Cell" else points)
                pieces[piece].append((material, coords, normals, chosen))
    feature_mats = {item[0]["name"] for part, batches in pieces.items() if part != "Cell" for item in batches}
    if not required <= feature_mats or any(not batches for batches in pieces.values()):
        raise ValueError(f"Missing required parts from {character}")
    return {
        part: pack_mesh(gltf["nodes"][0]["name"] + "_" + part, batches)
        for part, batches in pieces.items()
    }


def pack_mesh(name, batches):
    binary = bytearray()
    views, accessors, primitives, materials = [], [], [], []

    def accessor(values, fmt, component, kind, target):
        binary.extend(b"\0" * (-len(binary) % 4))
        start = len(binary)
        pack = struct.Struct(fmt).pack
        for value in values:
            binary.extend(pack(*value))
        views.append(
            dict(
                buffer=0,
                byteOffset=start,
                byteLength=len(binary) - start,
                target=target,
            )
        )
        info = dict(
            bufferView=len(views) - 1,
            componentType=component,
            count=len(values),
            type=kind,
        )
        info["min"] = list(map(min, zip(*values)))
        info["max"] = list(map(max, zip(*values)))
        accessors.append(info)
        return len(accessors) - 1

    heights = []
    for material, positions, normals, indices in batches:
        used = list(dict.fromkeys(indices))
        remap = {index: new for new, index in enumerate(used)}
        vertices = [positions[i] for i in used]
        heights.extend(v[1] for v in vertices)
        coord = accessor(vertices, "<3f", 5126, "VEC3", 34962)
        normal = accessor([normals[i] for i in used], "<3f", 5126, "VEC3", 34962)
        idx = accessor([(remap[i],) for i in indices], "<H", 5123, "SCALAR", 34963)
        primitives.append(
            dict(
                attributes={"POSITION": coord, "NORMAL": normal},
                indices=idx,
                material=len(materials),
            )
        )
        materials.append(material)
    binary.extend(b"\0" * (-len(binary) % 4))
    gltf = dict(
        asset={"version": "2.0"},
        scene=0,
        scenes=[{"nodes": [0]}],
        nodes=[{"mesh": 0, "name": name}],
        meshes=[{"name": name, "primitives": primitives}],
        buffers=[{"byteLength": len(binary)}],
        bufferViews=views,
        accessors=accessors,
        materials=materials,
    )
    encoded = json.dumps(gltf, separators=(",", ":")).encode()
    encoded += b" " * (-len(encoded) % 4)
    header = struct.pack(
        "<4sIII4s", b"glTF", 2, 28 + len(encoded) + len(binary), len(encoded), b"JSON"
    )
    data = header + encoded + struct.pack("<I4s", len(binary), b"BIN\0") + binary
    return (
        name,
        data,
        {m["name"] for m in materials},
        (100 * min(heights), 100 * max(heights)),
    )


def study_source(project, character):
    revision = "Glove02" if character == "Five" else "Study01"
    return project / "SourceArt" / "Characters" / f"SM_Coast{character}_{revision}.glb"


def import_group_studies():
    import unreal

    project = Path(
        unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
    )
    generated = project / "Saved" / "CoastCharacterImport"
    generated.mkdir(parents=True, exist_ok=True)
    for character in STUDIES:
        source = study_source(project, character)
        for name, data, materials, bounds in split_study(
            source.read_bytes(), character
        ).values():
            target = generated / (name + ".glb")
            if not target.exists() or target.read_bytes() != data:
                target.write_bytes(data)
            import_mesh(
                target,
                hashlib.sha256(data).hexdigest(),
                materials,
                bounds,
                destination=f"/Game/Coast/Characters/{character}",
            )
