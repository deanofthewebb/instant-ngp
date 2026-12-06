"""Six studio study. Blender metres, +Z up, -Y towards the viewer."""

import argparse
from math import cos, pi, radians, sin, sqrt
from pathlib import Path
import sys

import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_one import aim, ellipsoid_front, limb, material, ring_surface
from build_two import body_cell, stroke
from build_three import arm

ANGLES = tuple(2 * pi * i / 64 for i in range(64))
CELLS = tuple((x, 0.76 + 0.8 * row) for row in range(3) for x in (-0.4, 0.4))
BODY = "SM_CoastSix_Study01"
ARM = "Six_CastingArm"


def oval(x, z, rx, rz, y):
    return [(x + rx * cos(a), y, z + rz * sin(a)) for a in ANGLES]


def make_lash(x, z, tilt, red):
    # A broad, softly squared tip and a narrower root, as in the publisher portrait.
    loops = []
    for height, width, thick in [
        (0, 0.024, 0.023),
        (0.05, 0.029, 0.026),
        (0.14, 0.035, 0.030),
        (0.197, 0.039, 0.027),
        (0.205, 0.034, 0.022),
    ]:
        section = []
        for i in range(20):
            a = 2 * pi * i / 20
            lateral = width * (1 if cos(a) >= 0 else -1) * abs(cos(a)) ** 0.62
            depth = thick * (1 if sin(a) >= 0 else -1) * abs(sin(a)) ** 0.62
            section.append(
                (
                    x + height * sin(tilt) + lateral * cos(tilt),
                    -0.425 - 0.034 * height / 0.205 + depth,
                    z + height * cos(tilt) - lateral * sin(tilt),
                )
            )
        loops.append(section)
    ring_surface("Flat tipped lash", loops, red, cap_first=True, cap_last=True)


def eye(side, red, lid, ivory, ink):
    x, z = side * 0.735, 1.950
    for dx, lean in [(-0.104, -19), (0, 0), (0.104, 19)]:
        make_lash(x + dx, z + 0.147 - 0.20 * abs(dx), radians(lean + 8 * side), red)
    # The backing stays solid where the eye overhangs the outer edge of its cell.
    rings = [
        oval(x, z, rx, rz, y)
        for rx, rz, y in [
            (0.172, 0.188, -0.343),
            (0.201, 0.220, -0.382),
            (0.211, 0.229, -0.431),
            (0.209, 0.223, -0.464),
            (0.194, 0.210, -0.493),
            (0.178, 0.190, -0.500),
        ]
    ]
    ring_surface("Crimson eye shell", rings, red, cap_first=True)
    ellipsoid_front("Sclera", x, z, 0.179, 0.191, -0.497, 0.039, ivory)
    ellipsoid_front("Pupil", x + 0.008, z - 0.008, 0.077, 0.083, -0.531, 0.013, ink)
    # Bring the upper edge of the lower lid over the pupil and taper it into
    # the convex shell. The thin top face is visible from above and in profile.
    rings = []
    for i in range(7):
        points = []
        for a in ANGLES:
            dx = 0.201 * cos(a)
            edge = z - 0.021 + side * 0.007 * cos(a)
            if sin(a) >= 0:
                zz = edge + 0.0025 * sin(a)
            else:
                zz = edge + 0.195 * sin(a)
            nx, nz = dx / 0.217, (zz - z) / 0.235
            convex = sqrt(max(0, 1 - nx * nx - nz * nz))
            y = -0.489 - 0.074 * convex
            # A small bevel wraps the top edge and silhouettes the lower perimeter.
            scale = (0.985, 1.0, 0.998, 0.950, 0.72, 0.38, 0.001)[i]
            bx = dx * scale
            bz = (zz - (z - 0.110)) * scale
            if i >= 3:
                nx2, nz2 = bx / 0.217, (bz - 0.110) / 0.235
                y = -0.489 - 0.074 * sqrt(max(0, 1 - nx2 * nx2 - nz2 * nz2))
            y += (0.060, 0.009, 0.001, 0, 0, 0, 0)[i]
            points.append((x + bx, y, z - 0.110 + bz))
        rings.append(points)
    ring_surface("Sculpted lower lid", rings, lid, cap_last=True)


def mouth(pink, inside, tooth):
    # Round lips taper into two lifted corners. The smile straddles the centre seam.
    def loop(width, upper, lower, depth):
        result = []
        for a in ANGLES:
            v, w = cos(a), sin(a)
            z = 1.251 + 0.092 * v * v + (upper if w > 0 else lower) * w
            y = depth + 0.025 * v * v
            result.append((width * v, y, z))
        return result

    ring_surface(
        "Pink curled lip",
        [
            loop(0.323, 0.039, 0.105, -0.396),
            loop(0.356, 0.055, 0.129, -0.414),
            loop(0.359, 0.056, 0.130, -0.439),
            loop(0.332, 0.041, 0.114, -0.465),
            loop(0.294, 0.017, 0.087, -0.474),
            loop(0.279, 0.008, 0.075, -0.459),
        ],
        pink,
    )
    ring_surface(
        "Dark opening",
        [loop(0.282, 0.011, 0.078, -0.459), loop(0.001, 0.001, 0.001, -0.435)],
        inside,
        cap_last=True,
    )
    # Lower tooth line tucked behind the lip; end the ivory strip before both corners.
    verts, faces = [], []
    for i in range(37):
        t = -1 + 2 * i / 36
        x = 0.213 * t
        q = x / 0.280
        base = 1.251 + 0.092 * q * q - 0.077 * sqrt(max(0, 1 - q * q))
        width = 0.019 * (1 - t**4)
        verts.extend(
            [
                (x, -0.464 + 0.016 * q * q, base),
                (x, -0.464 + 0.016 * q * q, base + width),
            ]
        )
        if i:
            faces.append((2 * i - 2, 2 * i, 2 * i + 1, 2 * i - 1))
    mesh = bpy.data.meshes.new("Tooth enamel")
    mesh.from_pydata(verts, [], faces)
    obj = bpy.data.objects.new("Lower tooth line", mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(tooth)


def arm_path(side, offered=False):
    if offered:
        points = [
            (0.76, 0.0, 1.74, 0.043),
            (0.843, -0.050, 1.646, 0.060),
            (0.914, -0.102, 1.56, 0.068),
            (1.013, -0.179, 1.536, 0.078),
            (1.107, -0.263, 1.549, 0.088),
            (1.187, -0.321, 1.604, 0.105),
            (1.242, -0.341, 1.648, 0.100),
            (1.295, -0.350, 1.663, 0.073),
            (1.329, -0.350, 1.665, 0.008),
        ]
    else:
        points = [
            (0.760, -0.005, 1.74, 0.043),
            (0.838, -0.02, 1.714, 0.059),
            (0.924, -0.043, 1.633, 0.062),
            (0.976, -0.076, 1.509, 0.071),
            (0.982, -0.115, 1.392, 0.083),
            (0.955, -0.15, 1.306, 0.103),
            (0.897, -0.186, 1.262, 0.115),
            (0.823, -0.206, 1.260, 0.088),
            (0.779, -0.214, 1.278, 0.012),
        ]
    return [(x * side, y, z, r) for x, y, z, r in points]


def build():
    indigo = material("Six_Indigo", "50319E", 0.47, 0.22)
    periwinkle = material("Six_Periwinkle", "8296EF", 0.47, 0.23)
    red = material("Six_Scarlet", "DE1025", 0.43, 0.30)
    lid = material("Six_LowerLids", "BD1021", 0.42, 0.27)
    burgundy = material("Six_Limbs", "852442", 0.46, 0.29)
    pink = material("Six_PinkLips", "E34F86", 0.43)
    ivory = material("Six_Sclera", "FFF9F5", 0.26)
    ink = material("Six_Pupils", "101018", 0.37, 0.22)
    dark = material("Six_Mouth", "391226", 0.53)
    number = material("Six_Numberling", "13101B", 0.50, 0.18)
    cells = []
    for x, z in CELLS:
        cube = body_cell(z, indigo)
        cube.location.x = x
        cells.append(cube)
        # Almost flush circular enamel; the spots are pigment, not spare balls.
        ring_surface(
            "Cell pip",
            [
                oval(x, z, 0.145, 0.145, -0.4002),
                oval(x, z, 0.152, 0.152, -0.4011),
                oval(x, z, 0.148, 0.148, -0.4024),
                oval(x, z, 0.001, 0.001, -0.4025),
            ],
            periwinkle,
            cap_last=True,
        )
    for side in (-1, 1):
        limb(
            "Grounded foot",
            [
                (z, side * x, y, rx, ry)
                for z, x, y, rx, ry in [
                    (0.001, 0.416, -0.050, 0.043, 0.060),
                    (0.012, 0.420, -0.055, 0.072, 0.092),
                    (0.058, 0.428, -0.053, 0.082, 0.100),
                    (0.114, 0.432, -0.041, 0.084, 0.091),
                    (0.197, 0.430, -0.020, 0.078, 0.083),
                    (0.280, 0.418, -0.002, 0.068, 0.073),
                    (0.380, 0.414, 0.008, 0.051, 0.058),
                ]
            ],
            burgundy,
        )
        eye(side, red, lid, ivory, ink)
    mouth(pink, dark, ivory)
    arm("Hand on hip", arm_path(-1), burgundy)
    # Handwritten numeral with a round bowl and rising, open neck.
    stroke(
        "Numberling Six",
        [
            (x, -0.036, z + 0.103)
            for x, z in [
                (0.078, 3.165),
                (0.026, 3.158),
                (-0.051, 3.106),
                (-0.110, 3.014),
                (-0.124, 2.908),
                (-0.104, 2.822),
                (-0.036, 2.783),
                (0.041, 2.791),
                (0.096, 2.848),
                (0.084, 2.910),
                (0.039, 2.954),
                (-0.032, 2.950),
                (-0.103, 2.906),
            ]
        ],
        0.033,
        number,
    )
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = cells[0]
    bpy.ops.object.join()
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    hero = cells[0]
    hero.name = hero.data.name = BODY
    hero.shape_key_add(name="Basis")
    gaze = hero.shape_key_add(name="FollowDie")
    pupil_slots = {i for i, m in enumerate(hero.data.materials) if m == ink}
    pupils = {
        i
        for poly in hero.data.polygons
        if poly.material_index in pupil_slots
        for i in poly.vertices
    }
    for i in pupils:
        gaze.data[i].co += Vector((0.049, 0.002, 0.050))
    casting = arm(ARM, arm_path(1), burgundy)
    offered = arm("target", arm_path(1, True), burgundy)
    casting.shape_key_add(name="Basis")
    key = casting.shape_key_add(name="Offer")
    for v, o in zip(key.data, offered.data.vertices, strict=True):
        v.co = o.co
    # The added wrist flex is relative to the base shape and rotates only the
    # presented forearm. The elbow stays planted at every stage of the throw.
    wrist = casting.shape_key_add(name="WristLift", from_mix=False)
    for i, (v, o) in enumerate(zip(wrist.data, offered.data.vertices, strict=True)):
        weight = min(1.0, max(0.0, (o.co.x - 0.94) / 0.33))
        v.co = casting.data.shape_keys.reference_key.data[i].co + Vector(
            (-0.021 * weight, -0.012 * weight, 0.109 * weight)
        )
    bpy.data.objects.remove(offered, do_unlink=True)
    casting.data.name = ARM
    bpy.ops.object.select_all(action="SELECT")


def make_die():
    # The six coloured faces belong to a distinct 26 cm studio prop.
    colors = ["CC2339", "F38629", "F3B631", "49AC5A", "24A7C9", "6546B6"]
    finishes = [material(f"Die_{i + 1}", color, 0.40) for i, color in enumerate(colors)]
    paint = material("Die_Spots", "36254C", 0.48)
    # Opposites sum to seven. Each pattern is a conventional die face.
    normals = [(0, -1, 0), (1, 0, 0), (0, 0, 1), (0, 0, -1), (-1, 0, 0), (0, 1, 0)]
    patterns = [
        [(0, 0)],
        [(-1, 1), (1, -1)],
        [(-1, 1), (0, 0), (1, -1)],
        [(-1, 1), (1, 1), (-1, -1), (1, -1)],
        [(-1, 1), (1, 1), (0, 0), (-1, -1), (1, -1)],
        [(x, z) for x in (-1, 1) for z in (-1, 0, 1)],
    ]
    bpy.ops.mesh.primitive_cube_add(size=0.260)
    die = bpy.context.object
    die.name = "Studio die"
    for finish in finishes:
        die.data.materials.append(finish)
    for face in die.data.polygons:
        face.material_index = normals.index(tuple(round(v) for v in face.normal))
    bevel = die.modifiers.new("Rounded edges", "BEVEL")
    bevel.width = 0.018
    bevel.segments = 4
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    for side, (normal, spots) in enumerate(zip(normals, patterns)):
        n = Vector(normal)
        top = Vector((0, 0, 1) if abs(n.z) < 0.5 else (0, 1, 0))
        right = top.cross(n)
        for sx, sz in spots:
            center = n * 0.1302 + right * (sx * 0.062) + top * (sz * 0.062)
            ring = [
                [
                    center + right * (r * cos(a)) + top * (r * sin(a)) + n * h
                    for a in ANGLES[::4]
                ]
                for r, h in [(0.019, 0), (0.018, 0.0005), (0.001, 0.0005)]
            ]
            obj = ring_surface(f"Painted pip {side + 1}", ring, paint, cap_last=True)
            obj.parent = die
    return die


def set_gesture(frame, casting, die):
    # Tuck the casting arm in for the turnaround, open the palm, then throw and catch.
    amount = min(1.0, max(0.0, (frame - 1) / 13))
    casting.data.shape_keys.key_blocks["Offer"].value = (
        amount * amount * (3 - 2 * amount)
    )

    def eased_stages(stages):
        for (left, a), (right, b) in zip(stages, stages[1:]):
            if frame <= right:
                t = max(0.0, (frame - left) / (right - left))
                return a + (b - a) * t * t * (3 - 2 * t)
        return stages[-1][1]

    wrist = eased_stages(
        [
            (1, 0.0),
            (14, 0.03),
            (17, 0.48),
            (20, 1.0),
            (24, 0.90),
            (31, 0.43),
            (33, 0.02),
            (37, 0.38),
            (40, 0.34),
        ]
    )
    casting.data.shape_keys.key_blocks["WristLift"].value = wrist
    gaze = eased_stages(
        [(1, 0.0), (14, 0.40), (17, 0.54), (22, 1.0), (26, 1.0), (32, 0.43), (40, 0.36)]
    )
    bpy.data.objects[BODY].data.shape_keys.key_blocks["FollowDie"].value = gaze
    flight = max(0.0, min(1.0, (frame - 17) / 14.0))
    # 14 frames at 24 Hz under Earth's gravity; return to the palm at frame 31.
    height = 4 * 0.417 * flight * (1 - flight)
    # On release and catch match the palm height. During flight the die
    # follows its ballistic path independently of the wrist.
    launch = 0.48 + (0.43 - 0.48) * flight if 17 <= frame <= 31 else wrist
    die.location = (
        1.224 - 0.018 * launch + 0.072 * sin(pi * flight),
        -0.340,
        1.860 + 0.093 * launch + height,
    )
    die.rotation_euler = (
        radians(5) + 2 * pi * flight,
        radians(5) * sin(pi * flight),
        radians(-21) + 0.23 * sin(2 * pi * flight),
    )


def studio(folder, casting, motion_frames):
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 22
    scene.cycles.use_denoising = True
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 2
    scene.view_settings.view_transform = "Khronos PBR Neutral"
    scene.world = bpy.data.worlds.new("Studio daylight")
    scene.world.use_nodes = True
    bg = scene.world.node_tree.nodes["Background"].inputs
    bg[0].default_value = (0.63, 0.72, 0.77, 1)
    bg[1].default_value = 0.29
    paper = material("Storm blue cyclorama", "889BA4", 0.94)
    path = (
        [(-15, 0)]
        + [(2.8 + 3 * sin(i * pi / 48), 3 * (1 - cos(i * pi / 48))) for i in range(25)]
        + [(5.8, 15)]
    )
    mesh = bpy.data.meshes.new("Studio sweep")
    mesh.from_pydata(
        [(x, y, z) for y, z in path for x in (-16, 16)],
        [],
        [(i, i + 1, i + 3, i + 2) for i in range(0, 2 * len(path) - 2, 2)],
    )
    sweep = bpy.data.objects.new("Storm blue", mesh)
    bpy.context.collection.objects.link(sweep)
    mesh.materials.append(paper)
    for f in mesh.polygons:
        f.use_smooth = True
    for pos, power, width, color in [
        ((-3.5, -4.5, 5.1), 560, 3.8, (1, 0.93, 0.85)),
        ((3, -3.5, 3.5), 160, 3.5, (0.79, 0.88, 1)),
        ((2.3, 2.7, 4.8), 440, 2.8, (0.96, 0.90, 0.84)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=pos)
        light = bpy.context.object
        light.data.energy = power
        light.data.shape = "DISK"
        light.data.size = width
        light.data.color = color
        aim(light, (0, 0, 1.7))
    bpy.ops.object.camera_add()
    cam = bpy.context.object
    cam.data.type = "ORTHO"
    scene.camera = cam
    die = make_die()
    samples = [
        ("front", 0, 1),
        ("three-quarter", 30, 1),
        ("profile", 90, 1),
        ("cup", 12, 17),
        ("apex", 12, 24),
        ("catch", 12, 33),
    ]
    folder.mkdir(parents=True, exist_ok=True)
    for name, angle, frame in samples:
        gesture = frame > 1
        for obj in [die, *die.children]:
            obj.hide_render = not gesture
        set_gesture(frame, casting, die)
        x = 0.18 if gesture else 0
        z = 1.65
        t = radians(angle)
        cam.location = (x + 12 * sin(t), -12 * cos(t), z + 0.66)
        aim(cam, (x, 0, z))
        sweep.rotation_euler.z = t
        cam.data.ortho_scale = 3.79
        scene.render.resolution_percentage = 100
        scene.render.resolution_x = 530
        scene.render.resolution_y = 640
        scene.render.filepath = str(folder / (name + ".png"))
        bpy.ops.render.render(write_still=True)
    if motion_frames:
        scene.cycles.samples = 12
        scene.render.resolution_percentage = 70
        motion = folder / "motion"
        motion.mkdir(exist_ok=True)
        for frame in range(13, 41):
            set_gesture(frame, casting, die)
            scene.render.filepath = str(motion / f"{frame:03}.png")
            bpy.ops.render.render(write_still=True)


def verify():
    meshes = {o.name: o for o in bpy.context.scene.objects if o.type == "MESH"}
    assert set(meshes) == {BODY, ARM}, set(meshes)
    ob = meshes[BODY]
    triangles = 0
    for item in meshes.values():
        item.data.calc_loop_triangles()
        triangles += len(item.data.loop_triangles)
    # Test each connected pip and disjoint bevelled body by its material and
    # geometric centre; all six unit shells must retain their actual 80 cm bounds.
    for mat, extent in [("Six_Indigo", 0.800), ("Six_Periwinkle", 0.304)]:
        slot = next(i for i, m in enumerate(ob.data.materials) if m.name == mat)
        rows = {c: [] for c in CELLS}
        for face in ob.data.polygons:
            if face.material_index != slot:
                continue
            pos = ob.matrix_world @ face.center
            cx, cz = min(CELLS, key=lambda c: (c[0] - pos.x) ** 2 + (c[1] - pos.z) ** 2)
            # Faces exactly on adjoining cube edges are equidistant; their
            # oriented outward normals identify the unit that owns that face.
            if mat == "Six_Indigo":
                pos -= ob.matrix_world.to_3x3() @ face.normal * 0.0001
                cx, cz = min(
                    CELLS, key=lambda c: (c[0] - pos.x) ** 2 + (c[1] - pos.z) ** 2
                )
            rows[(cx, cz)].extend(
                ob.matrix_world @ ob.data.vertices[j].co for j in face.vertices
            )
        for (cx, cz), verts in rows.items():
            for i, center in ((0, cx), (2, cz)):
                vals = [p[i] for p in verts]
                assert abs(max(vals) - min(vals) - extent) < 0.001
                assert abs((max(vals) + min(vals)) * 0.5 - center) < 0.001
    floor = min((ob.matrix_world @ v.co).z for v in ob.data.vertices)
    assert 0 <= floor < 0.002
    assert all(
        meshes[ARM].data.shape_keys.key_blocks.get(name)
        for name in ("Offer", "WristLift")
    )
    wrist = meshes[ARM].data.shape_keys
    delta = [
        a.co - b.co
        for a, b in zip(
            wrist.key_blocks["WristLift"].data, wrist.reference_key.data, strict=True
        )
    ]
    assert 0.110 < max(d.length for d in delta) < 0.113
    assert ob.data.shape_keys.key_blocks.get("FollowDie")
    print(
        f"Fresh GLB: six 80 cm units, six 30.4 cm pips, three morphs, floor {floor:.4f} m, {triangles} triangles",
        flush=True,
    )
    return meshes[ARM]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("glb", type=Path)
    parser.add_argument("--render", type=Path)
    parser.add_argument("--motion-frames", action="store_true")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1 :])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    build()
    bpy.ops.export_scene.gltf(
        filepath=str(args.glb.resolve()),
        export_format="GLB",
        use_selection=True,
        export_yup=True,
        export_texcoords=False,
        export_tangents=False,
        export_animations=False,
        export_morph=True,
    )
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(args.glb.resolve()))
    casting = verify()
    if args.render:
        studio(args.render, casting, args.motion_frames)


if __name__ == "__main__":
    main()
