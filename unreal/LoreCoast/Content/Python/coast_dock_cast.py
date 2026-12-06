"""Rigid, artist-authored pieces of the passengers for a vertical or seated formation."""
import hashlib
from pathlib import Path

from coast_character import import_mesh
from coast_group_character import arrays, pack_mesh, unpack_source


ROLES = {
    'One': ('SM_CoastOne_Face03', 'One_Body', 1, .38),
    'Two': ('SM_CoastTwo_Study01', 'Two_Apricot', 2, .42),
    'Three': ('SM_CoastThree_Study01', 'Three_Marigold', 3, .42),
}


def cut_dock_parts(data, role, lantern=False):
    _, body, count, base = ROLES[role]
    gltf, binary = unpack_source(data)
    pieces = {}
    for prim in gltf['meshes'][0]['primitives']:
        mat = gltf['materials'][prim['material']]
        name = mat['name']
        pos = arrays(gltf, binary, prim['attributes']['POSITION'])
        norm = arrays(gltf, binary, prim['attributes']['NORMAL'])
        indices = [i for (i,) in arrays(gltf, binary, prim['indices'])]
        batches = {}
        for off in range(0, len(indices), 3):
            tri = indices[off:off + 3]
            ys = [pos[i][1] for i in tri]
            if name == body:
                seam = base + .8
                if max(ys) > seam + .00001 or (min(ys) > seam - .00001 and norm[tri[0]][1] < 0):
                    continue
                part = 'Cell'
            elif name.startswith(('Two_Socks', 'Two_DanceShoes', 'Two_ShoeGlints')) or (
                name in ('One_Limbs', 'Two_Limbs', 'Three_Rose') and max(ys) < .45
                and max(abs(pos[i][0]) for i in tri) < .33
            ):
                part = 'Feet'
            elif name in ('One_Limbs', 'Two_Limbs', 'Three_Rose'):
                part = 'ArmNeg' if sum(pos[i][0] for i in tri) < 0 else 'ArmPos'
            elif role == 'One':
                part = 'Tier0'
            elif role == 'Two' or (name == 'Three_Crimson' and max(ys) < 2.):
                part = 'Tier1'
            else:
                part = 'Tier2'
            if lantern:
                if part != f'Tier{count - 1}':
                    continue
                if name.endswith('_Numberling'):
                    part = 'SignalNumber'
                elif name == 'Two_Pupil':
                    part = 'SignalPupils'
                else:
                    part = 'SignalFace'
            batches.setdefault(part, []).extend(tri)
        for part, chosen in batches.items():
            # Every transform is relative to the physical cell's own center,
            # except the lower legs, which hinge at the underside when seated.
            rank = int(part[-1]) if part.startswith('Tier') else int(part.startswith('Arm') and role == 'Three')
            if lantern:
                rank = count - 1
            offset = base if part == 'Feet' else base + .4 + .8 * rank
            centered = [(x, y - offset, z) for x, y, z in pos]
            pieces.setdefault(part, []).append((mat, centered, norm, chosen))
    return {part: pack_mesh('SM_Coast' + role + '_Dock_' + part, batches) for part, batches in pieces.items()}


def import_dock_cast():
    import unreal
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    generated = project / 'Saved/CoastCharacterImport'
    generated.mkdir(parents=True, exist_ok=True)
    for role, (stem, _, _, _) in ROLES.items():
        source = project / 'SourceArt/Characters' / (stem + '.glb')
        original = source.read_bytes()
        parts = cut_dock_parts(original, role)
        if role in ('One', 'Two'):
            parts.update(cut_dock_parts(original, role, lantern=True))
        for name, data, materials, bounds in parts.values():
            path = generated / (name + '.glb')
            if not path.exists() or path.read_bytes() != data:
                path.write_bytes(data)
            import_mesh(path, hashlib.sha256(data).hexdigest(), materials, bounds, '/Game/Coast/Characters/' + role)
