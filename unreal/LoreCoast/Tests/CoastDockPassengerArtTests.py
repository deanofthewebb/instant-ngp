"""Reconstruct the reviewed passenger GLBs from every dock pivot and material."""
from collections import defaultdict
from pathlib import Path
import sys

project = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(project / 'Content/Python'))
from coast_dock_cast import ROLES, cut_dock_parts
from coast_group_character import arrays, unpack_source


def add_triangles(result, data, lift):
    scene, binary = unpack_source(data)
    for primitive in scene['meshes'][0]['primitives']:
        pos = arrays(scene, binary, primitive['attributes']['POSITION'])
        norms = arrays(scene, binary, primitive['attributes']['NORMAL'])
        ids = arrays(scene, binary, primitive['indices'])
        material = scene['materials'][primitive['material']]['name']
        # Keep the complete oriented face. Group by lateral coordinates, depth
        # and normals, then compare every height after correcting only its pivot.
        vertices = [((round(x, 5), round(z, 5), *(round(n, 3) for n in norm)), y + lift)
                    for (x, y, z), norm in zip(pos, norms)]
        for i in range(0, len(ids), 3):
            f = tuple(vertices[k] for (k,) in ids[i:i + 3])
            face = min(f, f[1:] + f[:1], f[2:] + f[:2]); key = (material, tuple(pt for pt, _ in face))
            result[key].append(tuple(v for _, v in face))


for role, (stem, paint, count, base) in ROLES.items():
    source = (project / 'SourceArt/Characters' / (stem + '.glb')).read_bytes()
    parts = cut_dock_parts(source, role)
    reconstructed = defaultdict(list)
    for key, (_, data, slots, bounds) in parts.items():
        if key == 'Cell':
            assert slots == {paint} and abs(bounds[0] + 40) < .001 and abs(bounds[1] - 40) < .001
            for rank in range(count):
                add_triangles(reconstructed, data, base + .4 + rank * .8)
        else:
            assert paint not in slots
            if key == 'Feet':
                add_triangles(reconstructed, data, base)
            elif key.startswith('Arm'):
                assert key in ('ArmNeg', 'ArmPos')
                add_triangles(reconstructed, data, base + .4 + .8 * int(role == 'Three'))
            else:
                rank = int(key[-1]); add_triangles(reconstructed, data, base + .4 + rank * .8)
                assert (role + '_Numberling' in slots) == (rank == count - 1)
    original = defaultdict(list)
    add_triangles(original, source, 0.)
    assert original.keys() == reconstructed.keys(), role
    max_error = 0.
    for face, ys in original.items():
        other = reconstructed[face]
        assert len(ys) == len(other), (role, face)
        for a, b in zip(sorted(ys), sorted(other)):
            max_error = max(max_error, *(abs(x - y) for x, y in zip(a, b)))
    assert max_error < .000003, (role, max_error)
    print(f'{role}: {sum(map(len, original.values()))} oriented triangles; height residual {max_error:.9f} m.')

    if role in ('One', 'Two'):
        # The lantern draws each face once. Its digit can tuck away independently
        # and Two can look over his glasses without moving their frames.
        lantern = cut_dock_parts(source, role, lantern=True)
        expected = {'SignalFace', 'SignalNumber'}
        if role == 'Two':
            expected.add('SignalPupils')
            assert lantern['SignalPupils'][2] == {'Two_Pupil'}
        assert set(lantern) == expected
        assert lantern['SignalNumber'][2] == {role + '_Numberling'}
        assert role + '_Numberling' not in lantern['SignalFace'][2]
        reference, assembled = defaultdict(list), defaultdict(list)
        add_triangles(reference, parts[f'Tier{count - 1}'][1], 0.)
        for _, data, _, _ in lantern.values():
            add_triangles(assembled, data, 0.)
        assert reference.keys() == assembled.keys()
        for key, vertices in reference.items():
            assert sorted(vertices) == sorted(assembled[key]), (role, key)
