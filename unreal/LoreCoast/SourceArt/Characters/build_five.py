"""Author Five's five-cube high-five pose, in metres, facing -Y. Render the exported GLB."""

import argparse
from math import atan2, cos, exp, pi, radians, sin, sqrt
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.geometry import delaunay_2d_cdt

sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_one import aim, ellipsoid_front, limb, material, ring_surface
from build_two import body_cell
from build_three import arm


def star_outline(outer_x, outer_z, inner, tip_roundness):
    """Ten alternating corners with quadratic easing through each point and hollow."""
    corners = []
    for i in range(10):
        a = pi / 2 + pi * i / 5
        r = 1 if i % 2 == 0 else inner
        corners.append(Vector((outer_x * r * cos(a), outer_z * r * sin(a))))
    contour = []
    for i, p in enumerate(corners):
        handle = tip_roundness if i % 2 == 0 else 0.16
        a = p.lerp(corners[i - 1], handle)
        b = p.lerp(corners[(i + 1) % len(corners)], handle)
        # The same sampling near the inner/outer boundaries carries a flat tip into a round rim.
        for j in range(7):
            t = j / 6
            contour.append((1 - t) ** 2 * a + 2 * t * (1 - t) * p + t * t * b)
    return contour


def padded_glove(contour, finish):
    """Close two padded surfaces along one continuous five-finger outline."""
    pairs = list(zip(contour, contour[1:] + contour[:1]))

    def distance(p):
        best = 1e6
        for a, b in pairs:
            d = b - a
            t = max(0.0, min(1.0, (p - a).dot(d) / d.length_squared))
            best = min(best, (p - (a + t * d)).length)
        return best

    def depth(p, dist):
        # The back and palm round into every tip. Pull the fingertip line forward
        # slightly, rather than extruding a flat hand at constant thickness.
        centre = -0.266 - 0.035 * (p.x - 0.9) - 0.018 * (p.y - 3.6)
        puff = 0.104 * sqrt(max(0.0, 1.0 - exp(-dist / 0.056)))
        return centre - puff, centre + 0.74 * puff

    def inside(p):
        return (
            sum(
                1
                for a, b in pairs
                if (a.y > p.y) != (b.y > p.y)
                and p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x
            )
            % 2
            == 1
        )

    samples = list(contour)
    for j in range(50):
        for i in range(53):
            p = Vector((0.57 + 0.019 * (i + (j % 2) * 0.5), 3.25 + 0.0175 * j))
            if inside(p) and distance(p) > 0.003:
                samples.append(p)
    points, edges, triangles, original, _, _ = delaunay_2d_cdt(
        samples, [], [tuple(range(len(contour)))], 1, 0.000001, True
    )
    verts = []
    front = []
    back = []
    for i, p in enumerate(points):
        boundary = any(src < len(contour) for src in original[i])
        yf, yb = depth(p, 0.0 if boundary else distance(p))
        front.append(len(verts))
        verts.append((p.x, yf, p.y))
        if boundary:
            back.append(front[-1])
        else:
            back.append(len(verts))
            verts.append((p.x, yb, p.y))
    faces = []
    for tri in triangles:
        f = tuple(front[i] for i in tri)
        b = tuple(back[i] for i in reversed(tri))
        faces.extend([f, b])
    mesh = bpy.data.meshes.new("Padded glove")
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    obj = bpy.data.objects.new("Left glove • five splayed digits", mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(finish)
    for poly in mesh.polygons:
        poly.use_smooth = True
    return lambda p: depth(p, distance(p))[0]


def curved_polygon(corners):
    """Round each corner of the oversized glove without merging the webs between fingers."""
    points = [Vector((x, z)) for x, z, amount in corners]
    result = []
    for i, b in enumerate(points):
        radius = corners[i][2]
        a = b + (points[i - 1] - b).normalized() * min(
            radius, (points[i - 1] - b).length * 0.38
        )
        c = b + (points[(i + 1) % len(points)] - b).normalized() * min(
            radius, (points[(i + 1) % len(points)] - b).length * 0.38
        )
        for j in range(6):
            t = j / 5
            result.append((1 - t) ** 2 * a + 2 * (1 - t) * t * b + t * t * c)
    return result


def rounded_glove_outline():
    # Trace the outside edge from the cuff to the little finger and back around
    # the thumb. Each rounded fingertip returns into its own U-shaped web.
    current = Vector((0.60, 3.50))
    outline = []
    def curve(control_a, control_b, end):
        nonlocal current
        a, b, tip = Vector(control_a), Vector(control_b), Vector(end)
        for i in range(8):
            t = i / 8
            u = 1.0 - t
            outline.append(u**3 * current + 3*u*u*t * a + 3*u*t*t * b + t**3 * tip)
        current = tip

    curve((.65,3.40),(.75,3.35),(.83,3.33))
    curve((.94,3.31),(1.00,3.39),(1.10,3.41))
    curve((1.19,3.43),(1.29,3.38),(1.35,3.385))
    curve((1.43,3.39),(1.45,3.46),(1.38,3.49))
    curve((1.30,3.52),(1.20,3.54),(1.17,3.565))
    curve((1.14,3.60),(1.22,3.60),(1.28,3.61))
    curve((1.36,3.62),(1.45,3.635),(1.49,3.66))
    curve((1.56,3.71),(1.52,3.78),(1.45,3.765))
    curve((1.34,3.75),(1.19,3.68),(1.155,3.705))
    curve((1.13,3.73),(1.22,3.80),(1.29,3.86))
    curve((1.36,3.92),(1.43,3.98),(1.425,4.025))
    curve((1.42,4.10),(1.35,4.105),(1.30,4.055))
    curve((1.23,3.99),(1.10,3.82),(1.055,3.82))
    curve((1.015,3.82),(1.03,3.89),(1.055,3.94))
    curve((1.09,4.02),(1.12,4.085),(1.095,4.12))
    curve((1.055,4.18),(.99,4.155),(.965,4.095))
    curve((.925,4.00),(.895,3.90),(.835,3.865))
    curve((.80,3.84),(.78,3.82),(.746,3.84))
    curve((.716,3.855),(.70,3.89),(.68,3.913))
    curve((.635,3.964),(.585,3.928),(.607,3.866))
    curve((.631,3.797),(.654,3.715),(.638,3.66))
    curve((.625,3.595),(.57,3.565),(.60,3.50))
    return outline


def glove(navy, palm_blue, rounded=False):
    # Raised left palm. Thumb sits nearest the face, the remaining four fingers fan out.
    # Pinching the cuff and keeping the webs open lets all five tips read at play distance.
    contour = curved_polygon(
        [
            (0.59, 3.51, 0.020),
            (0.72, 3.36, 0.035),
            (0.87, 3.27, 0.022),
            (1.04, 3.40, 0.052),
            (1.12, 3.43, 0.048),
            (1.46, 3.37, 0.037),
            (1.49, 3.48, 0.034),
            (1.19, 3.57, 0.025),
            (1.52, 3.60, 0.035),
            (1.50, 3.73, 0.040),
            (1.16, 3.68, 0.022),
            (1.48, 3.87, 0.035),
            (1.41, 3.98, 0.040),
            (1.06, 3.76, 0.022),
            (1.23, 4.04, 0.036),
            (1.13, 4.11, 0.043),
            (0.92, 3.83, 0.033),
            (0.79, 3.76, 0.026),
            (0.83, 4.01, 0.028),
            (0.70, 4.03, 0.033),
            (0.64, 3.77, 0.048),
            (0.63, 3.66, 0.026),
            (0.57, 3.60, 0.016),
        ]
    )
    front_depth = padded_glove(rounded_glove_outline() if rounded else contour, navy)
    center = Vector((0.91, 3.59))
    motif = star_outline(0.13, 0.13, 0.53, 0.10)
    loops = []
    for scale, raise_by in [
        (1.0, 0.001),
        (0.985, 0.004),
        (0.93, 0.007),
        (0.65, 0.0075),
        (0.32, 0.008),
        (0.002, 0.008),
    ]:
        loop = []
        for v in motif:
            p = center + scale * v
            loop.append((p.x, front_depth(p) - raise_by, p.y))
        loops.append(loop)
    ring_surface("Pale five-point palm star", loops, palm_blue, cap_last=True)


def eyes(navy, ivory, ink):
    for sx, star in [(-0.252, True), (0.244, False)]:
        z = 4.005
        if star:
            exterior = star_outline(0.35, 0.34, 0.57, 0.20)
            count = len(exterior)

            def curve(scale, depth):
                return [(sx + p.x * scale, depth, z + p.y * scale) for p in exterior]

            def oval(rad, depth):
                return [
                    (sx + rad * cos(a), depth, z + rad * 1.05 * sin(a))
                    for p in exterior
                    for a in [atan2(p.y, p.x)]
                ]

            ring_surface(
                "Five-point right eye",
                [
                    curve(0.96, -0.391),
                    curve(1.0, -0.414),
                    curve(0.965, -0.446),
                    oval(0.166, -0.463),
                    oval(0.145, -0.476),
                ],
                navy,
            )
        else:
            count = 64

            def oval(rad, depth):
                return [
                    (
                        sx + rad * cos(2 * pi * i / count),
                        depth,
                        z + rad * 1.066 * sin(2 * pi * i / count),
                    )
                    for i in range(count)
                ]

            ring_surface(
                "Round left eye",
                [
                    oval(0.187, -0.389),
                    oval(0.203, -0.411),
                    oval(0.204, -0.438),
                    oval(0.186, -0.465),
                    oval(0.146, -0.476),
                ],
                navy,
            )
        ellipsoid_front("Bright eye", sx, z, 0.147, 0.155, -0.474, 0.030, ivory)
        ellipsoid_front(
            "Pupil", sx + 0.012, z + 0.009, 0.083, 0.092, -0.497, 0.018, ink
        )
        # The credited front pose has one small, high catchlight in each pupil.
        ellipsoid_front(
            "Eye sparkle",
            sx + 0.034,
            z + 0.036,
            0.011,
            0.012,
            -0.514,
            0.002,
            ivory,
            segments=20,
        )


def smile(pink, dark, ivory):
    # Upper contour dips towards the centre; the lower edge drops into a warm open smile.
    samples = 64

    def contour(rx, hy, y):
        points = []
        for k in range(samples):
            a = 2 * pi * k / samples
            x, s = cos(a), sin(a)
            zz = 3.532 + 0.043 * x * x + 0.008 * x + hy * s * (0.33 if s > 0 else 1)
            points.append((-0.060 + rx * x, y, zz))
        return points

    ring_surface(
        "Coral lip",
        [
            contour(0.168, 0.119, -0.391),
            contour(0.182, 0.135, -0.410),
            contour(0.179, 0.134, -0.440),
            contour(0.155, 0.110, -0.466),
            contour(0.133, 0.093, -0.461),
            contour(0.126, 0.085, -0.445),
        ],
        pink,
    )
    ring_surface(
        "Open smile",
        [contour(0.129, 0.086, -0.447), contour(0.001, 0.001, -0.441)],
        dark,
        cap_last=True,
    )
    verts = []
    faces = []
    for i in range(25):
        x = -0.9 + 1.8 * i / 24
        z = 3.532 + 0.043 * x * x + 0.008 * x + 0.084 * sqrt(1 - x * x) * 0.33
        width = 0.030 * (1 - (abs(x) / 0.9) ** 4)
        verts.extend(
            [(-0.060 + 0.125 * x, -0.452, z), (-0.060 + 0.125 * x, -0.451, z - width)]
        )
        if i:
            faces.append((2 * i - 2, 2 * i, 2 * i + 1, 2 * i - 1))
    mesh = bpy.data.meshes.new("Tooth band")
    mesh.from_pydata(verts, [], faces)
    obj = bpy.data.objects.new("Upper tooth", mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(ivory)


def build(rounded_glove=False):
    cyan = material("Five_Cyan", "28ACCA", 0.50, 0.18)
    navy = material("Five_IndigoEye", "213E75", 0.43)
    limbs = material("Five_IndigoLimbs", "263858", 0.45)
    palm = material("Five_DeepBlueGlove", "235273", 0.52)
    motif = material("Five_PalmStar", "59A3C9", 0.53)
    ivory = material("Five_Ivory", "FFF9F0", 0.24)
    ink = material("Five_Ink", "0E1016", 0.19, 0.36)
    pink = material("Five_Coral", "E65472", 0.42)
    dark = material("Five_Mouth", "311624", 0.56)
    cells = [body_cell(0.78 + i * 0.8, cyan) for i in range(5)]
    assert (
        len(cells) == 5
        and max(abs(cells[i].location.z - (0.78 + i * 0.8)) for i in range(5)) < 1e-6
    )
    for side in (-1, 1):
        levels = [
            (0.001, 0.184, -0.04, 0.035, 0.044),
            (0.016, 0.185, -0.044, 0.083, 0.089),
            (0.06, 0.187, -0.041, 0.106, 0.109),
            (0.13, 0.186, -0.03, 0.108, 0.111),
            (0.22, 0.180, -0.012, 0.093, 0.096),
            (0.31, 0.175, 0.001, 0.074, 0.078),
            (0.408, 0.170, 0.011, 0.062, 0.066),
        ]
        limb(
            "Indigo leg",
            [(z, side * x, y, rx, ry) for z, x, y, rx, ry in levels],
            limbs,
        )
    arm(
        "Relaxed right arm",
        [
            (-0.365, 0.010, 3.17, 0.048),
            (-0.433, 0.002, 3.08, 0.070),
            (-0.482, -0.025, 2.94, 0.081),
            (-0.523, -0.060, 2.79, 0.093),
            (-0.558, -0.096, 2.66, 0.105),
            (-0.562, -0.105, 2.61, 0.100),
            (-0.559, -0.106, 2.56, 0.068),
            (-0.554, -0.108, 2.545, 0.012),
        ],
        limbs,
    )
    arm(
        "Raised left arm",
        [
            (0.363, 0.018, 3.13, 0.060),
            (0.443, -0.013, 3.18, 0.077),
            (0.524, -0.065, 3.27, 0.092),
            (0.62, -0.14, 3.37, 0.095),
            (0.730, -0.22, 3.46, 0.087),
            (0.78, -0.26, 3.50, 0.079),
        ],
        limbs,
    )
    glove(palm, motif, rounded_glove)
    eyes(navy, ivory, ink)
    smile(pink, dark, ivory)
    numeral = material("Five_Numberling", "11121A", 0.51, 0.16)
    bpy.ops.object.text_add(
        location=(-0.006, -0.04, 4.535), rotation=(radians(90), 0, 0)
    )
    letter = bpy.context.object
    letter.name = "Numberling Five"
    letter.data.body = "5"
    letter.data.align_x = "CENTER"
    letter.data.size = 0.593
    letter.data.extrude = 0.011
    letter.data.bevel_depth = 0.004
    letter.data.bevel_resolution = 3
    letter.data.materials.append(numeral)
    bpy.ops.object.convert(target="MESH")
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = cells[0]
    bpy.ops.object.join()
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    cells[0].name = "SM_CoastFive_Study01"
    cells[0].data.name = cells[0].name


def studio(folder):
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 26
    scene.cycles.use_denoising = True
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 3
    scene.view_settings.view_transform = "Khronos PBR Neutral"
    scene.world = bpy.data.worlds.new("Five studio")
    scene.world.use_nodes = True
    world = scene.world.node_tree.nodes["Background"].inputs
    world[0].default_value = (0.60, 0.71, 0.76, 1)
    world[1].default_value = 0.30
    sweep = (
        [(-20.0, 0.0)]
        + [
            (3.0 + 3 * sin(i * pi / 48), 3.0 * (1 - cos(i * pi / 48)))
            for i in range(25)
        ]
        + [(6.0, 16.0)]
    )
    mesh = bpy.data.meshes.new("Seamless cyclorama")
    mesh.from_pydata(
        [(x, y, z) for y, z in sweep for x in (-20.0, 20.0)],
        [],
        [(i, i + 1, i + 3, i + 2) for i in range(0, 2 * len(sweep) - 2, 2)],
    )
    paper = bpy.data.objects.new("Storm-blue paper", mesh)
    bpy.context.collection.objects.link(paper)
    mesh.materials.append(material("Cyclorama", "869AA3", 0.95))
    for f in mesh.polygons:
        f.use_smooth = True
    for xyz, power, width, color in [
        ((-4.0, -5.3, 7.1), 860, 4.4, (1.0, 0.92, 0.80)),
        ((3.2, -3.5, 5.0), 230, 3.6, (0.72, 0.86, 1.0)),
        ((2.6, 3.4, 6.5), 930, 3.1, (1.0, 0.86, 0.70)),
        ((0.3, -4.0, 4.7), 20, 0.32, (1, 1, 1)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=xyz)
        light = bpy.context.object
        light.data.energy = power
        light.data.shape = "DISK"
        light.data.size = width
        light.data.color = color
        aim(light, (0.13, 0, 2.9))
    bpy.ops.object.camera_add()
    cam = bpy.context.object
    scene.camera = cam
    cam.data.type = "ORTHO"
    folder.mkdir(parents=True, exist_ok=True)
    views = [
        ("front", 0, 0.37, 2.47, 5.48, 465, 750),
        ("three-quarter", 24, 0.32, 2.47, 5.48, 465, 750),
        ("profile", 90, 0, 2.47, 5.48, 465, 750),
        ("high-five", 13, 0.46, 3.63, 2.47, 930, 620),
    ]
    for name, angle, centrex, centrez, size, width, height in views:
        t = radians(angle)
        paper.rotation_euler.z = t
        cam.location = (16 * sin(t) + centrex, -16 * cos(t), centrez + 0.24)
        aim(cam, (centrex, 0, centrez))
        cam.data.ortho_scale = size
        scene.render.resolution_x = width
        scene.render.resolution_y = height
        scene.render.resolution_percentage = 100
        scene.render.filepath = str(folder / (name + ".png"))
        bpy.ops.render.render(write_still=True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("glb", type=Path)
    parser.add_argument("--render", type=Path)
    parser.add_argument("--rounded-glove", action="store_true")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1 :])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    build(args.rounded_glove)
    bpy.ops.export_scene.gltf(
        filepath=str(args.glb.resolve()),
        export_format="GLB",
        use_selection=True,
        export_texcoords=False,
        export_tangents=False,
        export_yup=True,
    )
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(args.glb.resolve()))
    meshes = [ob for ob in bpy.context.scene.objects if ob.type == "MESH"]
    assert len(meshes) == 1 and meshes[0].name == "SM_CoastFive_Study01"
    ob = meshes[0]
    ob.data.calc_loop_triangles()
    pos = [ob.matrix_world @ v.co for v in ob.data.vertices]
    assert abs(min(p.z for p in pos)) < 0.004 and 4.89 < max(p.z for p in pos) < 4.99
    # Verify five separately bounded cyan solids survived glTF primitive grouping.
    body_index = next(
        i for i, m in enumerate(ob.data.materials) if m.name == "Five_Cyan"
    )
    body_faces = [f for f in ob.data.polygons if f.material_index == body_index]
    for i in range(5):
        z = 0.78 + 0.8 * i
        surf = [
            (ob.matrix_world @ (ob.data.vertices[j].co)).z
            for f in body_faces
            if abs((ob.matrix_world @ f.center).z - z) < 0.39999
            for j in f.vertices
        ]
        assert surf and max(surf) - min(surf) > 0.79
    print(
        f"Confirmed fresh GLB import: five 0.80 m cyan cells; {len(ob.data.loop_triangles)} triangles; "
        f"{len(ob.data.materials)} materials; bounds {tuple(round(max(p[k] for p in pos) - min(p[k] for p in pos), 3) for k in range(3))}"
    )
    if args.render:
        studio(args.render)


if __name__ == "__main__":
    main()
