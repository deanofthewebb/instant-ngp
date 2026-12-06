"""Author Three in metres, facing -Y. Render turnarounds from a fresh GLB import."""

import argparse
from math import cos, pi, radians, sin, sqrt
from pathlib import Path
import sys

import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_one import aim, ellipsoid_front, limb, material, ring_surface
from build_two import body_cell, stroke


def orb(name, location, radii, finish):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=16, location=location)
    obj = bpy.context.object
    obj.name = name
    obj.scale = radii
    obj.data.materials.append(finish)
    for face in obj.data.polygons:
        face.use_smooth = True
    obj.select_set(False)
    return obj


def crown(crimson, gold):
    # Three peaks share a curved, shallow forehead piece. The sides fold back
    # toward the yellow cube. Keep the joins low enough to expose all three tips.
    spans = [
        ((-0.398, 2.807), (-0.421, 2.939), (-0.429, 3.017), (-0.397, 3.041)),
        ((-0.397, 3.041), (-0.335, 3.053), (-0.219, 2.945), (-0.145, 2.856)),
        ((-0.145, 2.856), (-0.112, 3.026), (-0.056, 3.135), (0.002, 3.143)),
        ((0.002, 3.143), (0.056, 3.132), (0.112, 3.016), (0.144, 2.858)),
        ((0.144, 2.858), (0.238, 2.980), (0.335, 3.055), (0.39, 3.042)),
        ((0.39, 3.042), (0.425, 3.018), (0.417, 2.909), (0.395, 2.808)),
    ]
    upper = []
    for span in spans:
        a, b, c, d = [Vector(p) for p in span]
        for idx in range(10):
            t = idx / 10.0
            upper.append(
                a * (1 - t) ** 3
                + b * 3 * t * (1 - t) ** 2
                + c * 3 * t * t * (1 - t)
                + d * t**3
            )
    upper.append(Vector(spans[-1][-1]))
    # Follow the projected outer contour of the live-action crown. Round the
    # red faces in depth using intermediate sections rather than a flat decal.
    front, rear = [], []
    for i, (x, top_z) in enumerate(upper):
        along = i / (len(upper) - 1)
        lower_x = -0.395 + 0.79 * along
        low_z = 2.665 + 0.113 * sin(pi * along) ** 0.88

        def depth(xx):
            return -0.458 + 0.040 * (abs(xx) / 0.41) ** 2

        front.append(((lower_x, depth(lower_x), low_z), (x, depth(x) + 0.015, top_z)))
        rear.append(
            (
                (lower_x, depth(lower_x) + 0.144, low_z + 0.022),
                (x, depth(x) + 0.108, top_z - 0.013),
            )
        )
    verts, faces = [], []
    for i in range(len(upper)):
        fl, ft = front[i]
        bl, bt = rear[i]
        mid = Vector(fl).lerp(Vector(ft), 0.58)
        mid.y -= 0.024
        verts.extend([fl, tuple(mid), ft, bt, bl])
        if i:
            for k in range(5):
                a = (i - 1) * 5 + k
                b = (i - 1) * 5 + (k + 1) % 5
                faces.append((a, b, b + 5, a + 5))
    faces += [(4, 3, 2, 1, 0), tuple(range(len(verts) - 5, len(verts)))]
    mesh = bpy.data.meshes.new("ThreePointCap")
    mesh.from_pydata(verts, [], [tuple(reversed(face)) for face in faces])
    obj = bpy.data.objects.new("Velvet stage cap", mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(crimson)
    for poly in mesh.polygons:
        poly.use_smooth = True
    bevel = obj.modifiers.new("Soft millinery edges", "BEVEL")
    bevel.width = 0.011
    bevel.segments = 3
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    for x, z in ((-0.397, 3.041), (0.002, 3.143), (0.390, 3.042)):
        depth = -0.458 + 0.040 * (abs(x) / 0.41) ** 2 + 0.054
        orb("Golden pom", (x, depth, z + 0.034), (0.049, 0.048, 0.050), gold)


def arm(name, anchors, finish):
    # Sample a cubic centreline and a changing radius, including the round hand.
    data = [Vector(v[:3]) for v in anchors]
    rings = []
    for i in range(len(data) - 1):
        a, b, c, d = (
            data[max(0, i - 1)],
            data[i],
            data[i + 1],
            data[min(i + 2, len(data) - 1)],
        )
        for j in range(7 + (i == len(data) - 2)):
            t = j / 7.0
            center = 0.5 * (
                (2 * b)
                + (-a + c) * t
                + (2 * a - 5 * b + 4 * c - d) * t * t
                + (-a + 3 * b - 3 * c + d) * t**3
            )
            tangent = (
                (-a + c)
                + 2 * (2 * a - 5 * b + 4 * c - d) * t
                + 3 * (-a + 3 * b - 3 * c + d) * t * t
            ).normalized()
            axis = tangent.cross(Vector((0, 1, 0))).normalized()
            other = tangent.cross(axis).normalized()
            radius = anchors[i][3] * (1 - t) + anchors[i + 1][3] * t
            rings.append(
                [
                    center
                    + (axis * cos(k * pi / 10) + other * sin(k * pi / 10)) * radius
                    for k in range(20)
                ]
            )
    return ring_surface(name, rings, finish, cap_first=True, cap_last=True)


def face(ochre, ivory, ink, red, dark):
    angles = [i * 2 * pi / 56 for i in range(56)]
    for side in (-1, 1):
        cx, cz = 0.182 * side, 2.476 + side * 0.008

        def ellipse(rx, rz, depth):
            return [(cx + rx * cos(a), depth, cz + rz * sin(a)) for a in angles]

        shell = [
            (0.160, 0.173, -0.391),
            (0.176, 0.184, -0.417),
            (0.175, 0.181, -0.448),
            (0.158, 0.165, -0.470),
            (0.142, 0.147, -0.471),
        ]
        ring_surface("Ochre eye surround", [ellipse(*r) for r in shell], ochre)
        ellipsoid_front("Round eye", cx, cz, 0.144, 0.151, -0.466, 0.031, ivory)
        ellipsoid_front(
            "Pupil", cx + 0.018, cz + 0.008, 0.069, 0.076, -0.491, 0.016, ink
        )

    def mouth_loop(rx, rz, y):
        contour = []
        for a in angles:
            x = cos(a)
            zz = sin(a)
            # Flatten the top lip and keep the lower arc deep in the middle.
            z = 2.175 + 0.044 * x * x + 0.008 * x + rz * zz * (0.58 if zz >= 0 else 1)
            contour.append((rx * x, y, z))
        return contour

    ring_surface(
        "Crimson lip",
        [
            mouth_loop(*p)
            for p in [
                (0.205, 0.082, -0.393),
                (0.221, 0.086, -0.418),
                (0.214, 0.077, -0.448),
                (0.178, 0.054, -0.457),
                (0.166, 0.045, -0.439),
            ]
        ],
        red,
    )
    ring_surface(
        "Smiling mouth",
        [mouth_loop(0.169, 0.045, -0.437), mouth_loop(0.001, 0.001, -0.433)],
        dark,
        cap_last=True,
    )
    # Each dental strip follows the interior contour and disappears into the corners.
    for lower in [False, True]:
        verts, faces = [], []
        for i in range(29):
            u = -0.82 + 1.64 * i / 28
            arc = sqrt(1 - u * u)
            center = 2.175 + 0.044 * u * u + 0.008 * u
            edge = center + (-0.044 if lower else 0.025) * arc
            width = (0.0045 if lower else 0.023) * arc * (1 - (abs(u) / 0.82) ** 5)
            x = 0.163 * u
            verts += [
                (x, -0.442, edge),
                (x, -0.442, edge + (width if lower else -width)),
            ]
            if i:
                faces.append((2 * i - 2, 2 * i, 2 * i + 1, 2 * i - 1))
        mesh = bpy.data.meshes.new("Tooth")
        mesh.from_pydata(verts, [], faces)
        obj = bpy.data.objects.new("Lower tooth" if lower else "Upper tooth", mesh)
        bpy.context.collection.objects.link(obj)
        mesh.materials.append(ivory)


def build():
    yellow = material("Three_Marigold", "F1CF12", 0.48, 0.24)
    ochre = material("Three_EyeRim", "D78A13", 0.40)
    ivory = material("Three_Ivory", "FFF8EB", 0.29)
    pupil = material("Three_Pupil", "100E11", 0.22)
    ink = material("Three_Numberling", "17131B", 0.60, 0.22)
    crimson = material("Three_Crimson", "CA2637", 0.47)
    gold = material("Three_Gold", "F5CB2C", 0.34)
    rose = material("Three_Rose", "C23D53", 0.46)
    dark = material("Three_Mouth", "391821", 0.49)
    active = body_cell(0.82, yellow)
    body_cell(1.62, yellow)
    body_cell(2.42, yellow)
    for side in (-1, 1):
        rows = [
            (0.002, 0.188, -0.051, 0.026, 0.044),
            (0.018, 0.189, -0.051, 0.080, 0.102),
            (0.051, 0.189, -0.044, 0.097, 0.115),
            (0.108, 0.189, -0.027, 0.107, 0.113),
            (0.20, 0.183, -0.003, 0.095, 0.095),
            (0.31, 0.176, 0.013, 0.080, 0.079),
            (0.438, 0.173, 0.017, 0.065, 0.065),
        ]
        limb(
            "Rose foot and leg",
            [(z, side * x, y, rx, ry) for z, x, y, rx, ry in rows],
            rose,
        )
    arm(
        "Hand on hip",
        [
            (-0.367, -0.006, 1.85, 0.046),
            (-0.502, -0.052, 1.79, 0.058),
            (-0.620, -0.085, 1.61, 0.071),
            (-0.610, -0.120, 1.51, 0.076),
            (-0.522, -0.185, 1.45, 0.088),
            (-0.468, -0.209, 1.434, 0.087),
            (-0.412, -0.222, 1.434, 0.038),
            (-0.401, -0.224, 1.436, 0.012),
        ],
        rose,
    )
    arm(
        "Raised hand",
        [
            (0.375, 0.003, 1.83, 0.048),
            (0.493, -0.013, 1.78, 0.058),
            (0.624, -0.041, 1.78, 0.069),
            (0.745, -0.073, 1.86, 0.078),
            (0.816, -0.092, 1.979, 0.086),
            (0.841, -0.097, 2.030, 0.068),
            (0.849, -0.100, 2.068, 0.040),
            (0.850, -0.100, 2.081, 0.012),
        ],
        rose,
    )
    for z in [1.38, 1.62, 1.86]:
        orb("Juggling button", (0, -0.418, z), (0.090, 0.053, 0.093), crimson)
    crown(crimson, gold)
    face(ochre, ivory, pupil, crimson, dark)
    stroke(
        "Numberling Three",
        [
            (-0.091, -0.06, 3.595),
            (-0.052, -0.06, 3.641),
            (0.014, -0.06, 3.646),
            (0.074, -0.06, 3.615),
            (0.087, -0.06, 3.561),
            (0.055, -0.06, 3.517),
            (-0.006, -0.06, 3.489),
            (0.058, -0.06, 3.482),
            (0.093, -0.06, 3.43),
            (0.082, -0.06, 3.37),
            (0.026, -0.06, 3.333),
            (-0.048, -0.06, 3.335),
            (-0.097, -0.06, 3.365),
        ],
        0.029,
        ink,
    )
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = active
    bpy.ops.object.join()
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    active.name = "SM_CoastThree_Study01"
    active.data.name = active.name
    return active


def studio(outdir):
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 32
    scene.cycles.use_denoising = True
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 4
    scene.render.resolution_x = 490
    scene.render.resolution_y = 710
    scene.render.resolution_percentage = 100
    scene.view_settings.view_transform = "Khronos PBR Neutral"
    scene.world = bpy.data.worlds.new("Three studio")
    scene.world.use_nodes = True
    world = scene.world.node_tree.nodes["Background"].inputs
    world[0].default_value = (0.60, 0.68, 0.71, 1)
    world[1].default_value = 0.42
    sweep = (
        [(-18.0, 0.0)]
        + [(3 + 3 * sin(t * pi / 48), 3 * (1 - cos(t * pi / 48))) for t in range(25)]
        + [(6, 14)]
    )
    mesh = bpy.data.meshes.new("Seamless sweep")
    mesh.from_pydata(
        [(x, y, z) for y, z in sweep for x in (-18, 18)],
        [],
        [(i, i + 1, i + 3, i + 2) for i in range(0, 2 * len(sweep) - 2, 2)],
    )
    paper = bpy.data.objects.new("Studio paper", mesh)
    bpy.context.collection.objects.link(paper)
    mesh.materials.append(material("Paper", "A5B8BA", 0.94))
    for p in mesh.polygons:
        p.use_smooth = True
    for xyz, power, size, color in [
        ((-3.8, -4.5, 6.4), 690, 4.0, (1, 0.91, 0.80)),
        ((3, -2.5, 4), 215, 3.0, (0.84, 0.93, 1)),
        ((1.4, 2.7, 5.1), 530, 3.0, (1, 0.88, 0.74)),
        ((0.2, -3.3, 3.2), 20, 0.30, (1, 1, 1)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=xyz)
        light = bpy.context.object
        light.data.energy = power
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = color
        aim(light, (0, 0, 1.77))
    bpy.ops.object.camera_add()
    cam = bpy.context.object
    scene.camera = cam
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = 4.08
    outdir.mkdir(parents=True, exist_ok=True)
    for view, angle in [("front", 0), ("three-quarter", 32), ("profile", 90)]:
        t = radians(angle)
        paper.rotation_euler.z = t
        cam.location = (15 * sin(t), -15 * cos(t), 2.21)
        aim(cam, (0.035, 0, 1.81))
        scene.render.filepath = str(outdir / (view + ".png"))
        bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("glb", type=Path)
    parser.add_argument("--render", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1 :])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    model = build()
    bpy.ops.export_scene.gltf(
        filepath=str(args.glb.resolve()),
        export_format="GLB",
        use_selection=True,
        export_texcoords=False,
        export_tangents=False,
        export_yup=True,
    )
    if args.render:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.gltf(filepath=str(args.glb.resolve()))
        models = [ob for ob in bpy.context.scene.objects if ob.type == "MESH"]
        assert len(models) == 1 and models[0].name == "SM_CoastThree_Study01"
        points = [models[0].matrix_world @ v.co for v in models[0].data.vertices]
        assert (
            abs(min(p.z for p in points)) < 0.005
            and 3.65 < max(p.z for p in points) < 3.71
        )
        print("Verified grounded reimport before creating the studio.")
        studio(args.render)
