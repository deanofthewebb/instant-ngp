"""Build Two's front-pose likeness study. Units are metres and the face looks toward -Y.

Run in Blender with -- followed by an output GLB and optional studio directory.
The review views always use a fresh import of the exported mesh.
"""

import argparse
from math import cos, pi, radians, sin
from pathlib import Path
import random
import sys

import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_one import aim, ellipsoid_front, limb, material, ring_surface


def stroke(name, points, radius, mat):
    curve = bpy.data.curves.new(name, "CURVE")
    curve.dimensions = "3D"
    curve.resolution_u = 10
    curve.bevel_depth = radius
    curve.bevel_resolution = 5
    curve.use_fill_caps = True
    spline = curve.splines.new("BEZIER")
    spline.bezier_points.add(len(points) - 1)
    for bp, xyz in zip(spline.bezier_points, points):
        bp.co = xyz
        bp.handle_left_type = bp.handle_right_type = "AUTO"
    obj = bpy.data.objects.new(name, curve)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(mat)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.convert(target="MESH")
    obj.select_set(False)
    for xyz in (points[0], points[-1]):
        bpy.ops.mesh.primitive_uv_sphere_add(
            segments=16, ring_count=8, radius=radius, location=xyz
        )
        tip = bpy.context.object
        tip.data.materials.append(mat)
        bpy.ops.object.shade_smooth()
        tip.select_set(False)


def body_cell(z, orange):
    bpy.ops.mesh.primitive_cube_add(size=0.8, location=(0, 0, z))
    obj = bpy.context.object
    obj.name = "Cell"
    obj.data.materials.append(orange)
    bevel = obj.modifiers.new("Cast edge", "BEVEL")
    bevel.width = 0.018
    bevel.segments = 4
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    for face in obj.data.polygons:
        face.use_smooth = True
    normals = obj.modifiers.new("Planar faces", "WEIGHTED_NORMAL")
    bpy.ops.object.modifier_apply(modifier=normals.name)
    obj.select_set(False)
    return obj


def build():
    orange = material("Two_Apricot", "FD9826", 0.42, 0.21)
    frame = material("Two_Spectacles", "64365F", 0.33)
    purple = material("Two_Limbs", "713953", 0.46)
    white = material("Two_EyeWhite", "FFF9F1", 0.32)
    pupil = material("Two_Pupil", "0D0B0F", 0.16)
    pink = material("Two_Smile", "EB616C", 0.37)
    cuff = material("Two_Socks", "F3C496", 0.63)
    shoe = material("Two_DanceShoes", "F38A18", 0.34)
    glint = material("Two_ShoeGlints", "FFCB70", 0.25)
    black = material("Two_Numberling", "101016", 0.53)
    active = body_cell(0.82, orange)
    body_cell(1.62, orange)
    for side in (-1, 1):

        def mirror(rows):
            return [(z, side * x, y, rx, ry) for z, x, y, rx, ry in rows]

        limb(
            "SleevelessArm",
            mirror(
                [
                    (0.402, 0.484, -0.040, 0.012, 0.016),
                    (0.415, 0.482, -0.041, 0.049, 0.047),
                    (0.449, 0.480, -0.038, 0.074, 0.068),
                    (0.500, 0.479, -0.036, 0.082, 0.075),
                    (0.610, 0.467, -0.025, 0.075, 0.067),
                    (0.805, 0.432, -0.015, 0.062, 0.057),
                    (0.980, 0.393, -0.003, 0.049, 0.046),
                    (1.035, 0.380, 0.002, 0.039, 0.038),
                ]
            ),
            purple,
        )
        limb(
            "Leg",
            mirror(
                [
                    (0.145, 0.205, -0.005, 0.062, 0.059),
                    (0.20, 0.198, 0.010, 0.073, 0.062),
                    (0.300, 0.184, 0.011, 0.072, 0.062),
                    (0.438, 0.176, 0.013, 0.064, 0.060),
                ]
            ),
            purple,
        )
        limb(
            "CreamSock",
            mirror(
                [
                    (0.142, 0.205, -0.004, 0.065, 0.069),
                    (0.176, 0.202, 0.002, 0.077, 0.071),
                    (0.219, 0.196, 0.007, 0.075, 0.069),
                    (0.236, 0.195, 0.009, 0.070, 0.067),
                ]
            ),
            cuff,
        )
        # Low dance shoe with a splayed toe, flat sole and flecks built into the leather.
        shoe_obj = limb(
            "DanceShoe",
            mirror(
                [
                    (0.003, 0.231, -0.059, 0.116, 0.163),
                    (0.015, 0.234, -0.060, 0.138, 0.182),
                    (0.045, 0.237, -0.064, 0.145, 0.184),
                    (0.080, 0.230, -0.056, 0.140, 0.173),
                    (0.120, 0.220, -0.045, 0.124, 0.152),
                    (0.148, 0.213, -0.024, 0.097, 0.121),
                    (0.17, 0.207, -0.008, 0.079, 0.088),
                    (0.177, 0.207, -0.007, 0.067, 0.075),
                ]
            ),
            shoe,
        )
        rng = random.Random(312)
        verts, faces = [], []
        for poly in shoe_obj.data.polygons:
            if poly.normal.z < -0.05 or poly.area < 0.00003:
                continue
            center = poly.center + poly.normal * 0.0007
            tangent = poly.normal.cross(Vector((0, 0, 1)))
            if tangent.length < 0.01:
                continue
            tangent.normalize()
            up = poly.normal.cross(tangent).normalized()
            for _ in range(3):
                point = (
                    center
                    + tangent * rng.uniform(-0.005, 0.005)
                    + up * rng.uniform(-0.003, 0.003)
                )
                size = rng.uniform(0.0019, 0.0035)
                k = len(verts)
                verts.extend(
                    [
                        point + up * size,
                        point - tangent * size,
                        point - up * size,
                        point + tangent * size,
                    ]
                )
                faces.append((k, k + 1, k + 2, k + 3))
        mesh = bpy.data.meshes.new("Shoe flecks")
        mesh.from_pydata(verts, [], faces)
        obj = bpy.data.objects.new("Glints", mesh)
        bpy.context.collection.objects.link(obj)
        mesh.materials.append(glint)

        x = side * 0.196
        z = 1.826
        angles = [2 * pi * i / 56 for i in range(56)]

        # The bridge and outer end pieces join the frame behind the eye whites.
        def oval(rx, rz, y):
            return [(x + rx * cos(t), y, z + rz * sin(t)) for t in angles]

        shell = [
            (0.191, 0.243, -0.393),
            (0.201, 0.251, -0.428),
            (0.195, 0.242, -0.464),
            (0.178, 0.225, -0.479),
            (0.152, 0.200, -0.482),
            (0.144, 0.192, -0.467),
        ]
        ring_surface("PlumSpectacleRim", [oval(*v) for v in shell], frame)
        ellipsoid_front("PairedEye", x, z, 0.148, 0.195, -0.469, 0.033, white)
        ellipsoid_front(
            "Pupil", x + 0.009, z + 0.003, 0.080, 0.112, -0.495, 0.023, pupil
        )
        stroke(
            "Temple",
            [
                (side * 0.370, -0.445, z),
                (side * 0.428, -0.423, z + 0.002),
                (side * 0.430, -0.258, z + 0.004),
                (side * 0.414, -0.216, z - 0.012),
            ],
            0.040,
            frame,
        )
    stroke(
        "Bridge",
        [(-0.047, -0.449, 1.823), (0, -0.451, 1.850), (0.047, -0.449, 1.823)],
        0.030,
        frame,
    )
    stroke(
        "ClosedSmile",
        [
            (-0.201, -0.401, 1.489),
            (-0.142, -0.418, 1.449),
            (-0.050, -0.427, 1.418),
            (0.049, -0.426, 1.411),
            (0.114, -0.415, 1.425),
        ],
        0.044,
        pink,
    )
    stroke(
        "HandDrawnTwo",
        [
            (-0.095, 0, 2.408),
            (-0.067, 0, 2.453),
            (0.006, 0, 2.473),
            (0.078, 0, 2.425),
            (0.083, 0, 2.363),
            (0.042, 0, 2.300),
            (-0.086, 0, 2.151),
            (-0.093, 0, 2.134),
            (-0.056, 0, 2.132),
            (0.091, 0, 2.132),
        ],
        0.032,
        black,
    )
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = active
    bpy.ops.object.join()
    active.name = "SM_CoastTwo_Study01"
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    return active


def studio(directory):
    directory.mkdir(parents=True, exist_ok=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 28
    scene.cycles.use_denoising = True
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 4
    scene.render.resolution_x, scene.render.resolution_y = 500, 710
    scene.render.resolution_percentage = 100
    scene.view_settings.view_transform = "Khronos PBR Neutral"
    scene.world = bpy.data.worlds.new("Studio")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (
        0.61,
        0.65,
        0.67,
        1,
    )
    scene.world.node_tree.nodes["Background"].inputs[1].default_value = 0.48
    # A curved paper sweep avoids a horizon line through the eye or the cell seam.
    sweep = (
        [(-20, 0)]
        + [
            (3 + 2.5 * sin(i * pi / 48), 2.5 * (1 - cos(i * pi / 48)))
            for i in range(25)
        ]
        + [(5.5, 10)]
    )
    mesh = bpy.data.meshes.new("Studio sweep")
    vertices = [(x, y, z) for y, z in sweep for x in (-20, 20)]
    mesh.from_pydata(
        vertices, [], [(i, i + 1, i + 3, i + 2) for i in range(0, len(vertices) - 2, 2)]
    )
    backdrop = bpy.data.objects.new("Cyclorama", mesh)
    bpy.context.collection.objects.link(backdrop)
    mesh.materials.append(material("Studio floor", "A8B8B5", 0.88))
    for face in mesh.polygons:
        face.use_smooth = True
    for pos, energy, size in [
        ((-3, -4, 5.8), 540, 3.6),
        ((3, -2, 3.3), 186, 2.9),
        ((1, 2, 4.4), 355, 2.8),
        ((0.64, -3.0, 2.15), 11, 0.18),
    ]:
        bpy.ops.object.light_add(type="AREA", location=pos)
        light = bpy.context.object
        light.data.energy = energy
        light.data.shape = "DISK"
        light.data.size = size
        aim(light, (0, 0, 1.26))
    bpy.ops.object.camera_add()
    scene.camera = bpy.context.object
    scene.camera.data.type = "ORTHO"
    scene.camera.data.ortho_scale = 2.92
    for name, yaw, elevation in [
        ("front", 0, 2.02),
        ("three-quarter", 33, 2.07),
        ("profile", 90, 2.02),
    ]:
        theta = radians(yaw)
        backdrop.rotation_euler.z = theta
        scene.camera.location = (12 * sin(theta), -12 * cos(theta), elevation)
        aim(scene.camera, (0, 0, 1.26))
        scene.render.filepath = str(directory / (name + ".png"))
        bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("glb", type=Path)
    parser.add_argument("--render", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1 :])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    build()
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
        studio(args.render)
