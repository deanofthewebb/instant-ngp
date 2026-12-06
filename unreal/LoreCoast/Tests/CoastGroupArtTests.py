"""Compare the actual dock imports with the complete authored character GLBs."""

from collections import Counter
from pathlib import Path
import sys

PROJECT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(PROJECT / "Content" / "Python"))
from coast_group_character import STUDIES, arrays, split_study, unpack_source  # noqa: E402


def triangles(data, lift=0.0):
    scene, binary = unpack_source(data)
    result = Counter()
    for primitive in scene["meshes"][0]["primitives"]:
        positions = arrays(scene, binary, primitive["attributes"]["POSITION"])
        normals = arrays(scene, binary, primitive["attributes"]["NORMAL"])
        indices = arrays(scene, binary, primitive["indices"])
        name = scene["materials"][primitive["material"]]["name"]
        vertices = [
            tuple(round(value, 4) for value in (p[0], p[1] + lift, p[2]))
            + tuple(round(value, 3) for value in n)
            for p, n in zip(positions, normals)
        ]
        for i in range(0, len(indices), 3):
            face = tuple(vertices[j[0]] for j in indices[i : i + 3])
            # Blender can reorder triangles. Preserve material, winding, normals and geometry.
            result[(name, min(face, face[1:] + face[:1], face[2:] + face[:2]))] += 1
    return result


for study, (_, count, _) in STUDIES.items():
    original = (
        PROJECT / "SourceArt" / "Characters" / f"SM_Coast{study}_Study01.glb"
    ).read_bytes()
    pieces = split_study(original, study)
    if study == "Five":
        hand_materials = {"Five_DeepBlueGlove", "Five_PalmStar"}
        assert pieces["RaisedGlove"][2] == hand_materials
        assert not pieces["StationaryFeatures"][2] & hand_materials
        assert pieces["RaisedGlove"][3][0] < 350 < pieces["RaisedGlove"][3][1]
    restored = Counter()
    original_materials = {m["name"]: m for m in unpack_source(original)[0]["materials"]}
    for role, (_, payload, materials, bounds) in pieces.items():
        for part_material in unpack_source(payload)[0]["materials"]:
            assert original_materials[part_material["name"]] == part_material
        if role == "Cell":
            bottom = -40 if study == "Five" else 42
            assert abs(bounds[0] - bottom) < .001 and abs(bounds[1] - bottom - 80) < .001
            for rank in range(count):
                restored.update(triangles(payload, rank * 0.8 + (.78 if study == "Five" else 0.0)))
        else:
            restored.update(triangles(payload))
    expected = triangles(original)
    assert expected == restored, (
        study,
        sum((expected - restored).values()),
        sum((restored - expected).values()),
    )
    print(
        f"{study}: {sum(expected.values())} oriented triangles reconstruct with their source materials and normals"
    )
