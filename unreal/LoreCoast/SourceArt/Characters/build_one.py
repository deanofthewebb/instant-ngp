"""Build the One likeness candidate with Blender 5.2, in metres, facing -Y.

blender -b -P build_one.py -- [--smile-revision | --face-revision | --review-glb FILE] [--render-dir /path/to/review/stills]
The GLB contains only the grounded character. Studio equipment is render-only.
"""
import argparse
from math import cos, pi, radians, sin, sqrt
from pathlib import Path
import sys

import bpy
from mathutils import Vector


def material(name, hex_color, roughness, specular=0.38):
    srgb = [int(hex_color[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    linear = [c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in srgb]
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*linear, 1.0)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = mat.diffuse_color
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Specular IOR Level"].default_value = specular
    return mat


def ring_surface(name, rings, mat, cap_first=False, cap_last=False):
    """Connect equally sampled, consistently wound contour loops."""
    count = len(rings[0])
    faces = [
        (i * count + j, i * count + (j + 1) % count,
         (i + 1) * count + (j + 1) % count, (i + 1) * count + j)
        for i in range(len(rings) - 1) for j in range(count)
    ]
    if cap_first:
        faces.append(tuple(reversed(range(count))))
    if cap_last:
        end = (len(rings) - 1) * count
        faces.append(tuple(range(end, end + count)))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([v for ring in rings for v in ring], [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(mat)
    for face in mesh.polygons:
        face.use_smooth = True
    return obj


def limb(name, rings, mat):
    # Each horizontal slice sets the soft taper of a single continuous limb.
    angles = [2 * pi * i / 20 for i in range(20)]
    loops = [[(x + rx * cos(t), y + ry * sin(t), z) for t in angles]
             for z, x, y, rx, ry in rings]
    return ring_surface(name, loops, mat, cap_first=True, cap_last=True)


def front_loft(name, rings, mat):
    # In a front-facing contour +X is right, +Z is up, and -Y faces camera.
    return ring_surface(name, rings, mat, cap_last=True)


def ellipsoid_front(name, x, z, rx, rz, back, bulge, mat, segments=48):
    loops = []
    for row in range(11):
        latitude = (pi / 2) * (row / 10) * 0.999
        scale = cos(latitude)
        loops.append([(x + rx * scale * cos(2*pi*i/segments), back - bulge * sin(latitude),
                       z + rz * scale * sin(2*pi*i/segments)) for i in range(segments)])
    return front_loft(name, loops, mat)


def build_character(smile_revision=False, face_revision=False):
    smile_revision = smile_revision or face_revision
    body = material("One_Body", "C50812", 0.39, 0.20)
    rim = material("One_FaceRim", "831B24", 0.40)
    limbs = material("One_Limbs", "741B21", 0.44)
    sclera = material("One_Sclera", "FAF9F6", 0.34)
    pupil = material("One_Pupil", "0A0709", 0.13, 0.40)
    mouth = material("One_Mouth", "270B10", 0.60, 0.15)
    tooth = material("One_Teeth", "EEE5D8", 0.38)
    numberling = material("One_Numberling", "111017", 0.55, 0.16)

    bpy.ops.mesh.primitive_cube_add(size=0.80, location=(0, 0, 0.78))
    cube = bpy.context.object
    cube.name = "OneBlock"
    cube.data.materials.append(body)
    bevel = cube.modifiers.new("Soft moulded corners", "BEVEL")
    bevel.width = 0.024
    bevel.segments = 4
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    for face in cube.data.polygons:
        face.use_smooth = True
    normals = cube.modifiers.new("Keep planes flat", "WEIGHTED_NORMAL")
    bpy.ops.object.modifier_apply(modifier=normals.name)

    for side in (-1, 1):
        def mirror(levels):
            return [(z, side*x, y, rx, ry) for z, x, y, rx, ry in levels]

        limb("Leg", mirror([
            (0.000, .166, -.035, .043, .050), (.010, .166, -.035, .057, .065),
            (.030, .166, -.033, .071, .078), (.060, .166, -.028, .080, .085),
            (.097, .164, -.020, .082, .083), (.137, .162, -.013, .079, .076),
            (.205, .160, -.003, .066, .064), (.290, .157, .003, .050, .050),
            (.380, .151, .006, .046, .044), (.414, .151, .007, .043, .041),
        ]), limbs)
        limb("Arm", mirror([
            (.225, .490, -.092, .009, .012), (.234, .490, -.092, .037, .037),
            (.253, .491, -.089, .059, .057), (.282, .491, -.083, .076, .071),
            (.322, .488, -.076, .080, .076), (.367, .482, -.068, .074, .070),
            (.418, .470, -.055, .063, .059), (.482, .448, -.039, .053, .052),
            (.553, .419, -.026, .047, .046), (.618, .393, -.019, .045, .044),
            (.649, .377, -.016, .041, .040),
        ]), limbs)

    angles = [2 * pi * i / 56 for i in range(56)]
    eye_z = 0.883
    def eye_contour(rx, rz, y):
        return [(rx * cos(t), y, eye_z + rz * sin(t)) for t in angles]
    if face_revision:
        # Weld red surround, white and pupil into one convex surface. At each
        # colour boundary the two strips share both vertex positions and normals.
        # Preserve the measured ellipse widths at the pupil, sclera and outer rim.
        profile = [(.258, .280, -.390), (.263, .282, -.402)]
        strip_materials = [0]
        radii = [(.263, .282), (.183, .200), (.106, .118), (.0001, .00011)]
        for section, ((outer_x, outer_z), (inner_x, inner_z)) in enumerate(zip(radii, radii[1:])):
            for i in range(1, 11):
                t = i / 10
                rx = outer_x + t * (inner_x - outer_x)
                rz = outer_z + t * (inner_z - outer_z)
                depth = .402 + .083 * (1 - (rx / .263)**2)**.80
                profile.append((rx, rz, -depth))
                strip_materials.append(section)
        shell = front_loft("EyeShell", [eye_contour(*p) for p in profile], rim)
        shell.data.materials.append(sclera)
        shell.data.materials.append(pupil)
        for face in shell.data.polygons:
            strip = min(face.index // len(angles), len(strip_materials) - 1)
            face.material_index = strip_materials[strip]
    else:
        rim_profile = [
            (.258, .280, -.390), (.263, .282, -.402), (.259, .278, -.419),
            (.251, .271, -.434), (.234, .254, -.448), (.207, .226, -.457),
            (.190, .208, -.455), (.180, .196, -.449), (.175, .192, -.437),
        ]
        # The centre is open; the sclera takes over at the inner edge.
        ring_surface("RaisedEyeRim", [eye_contour(*p) for p in rim_profile], rim)
        ellipsoid_front("EyeWhite", 0, eye_z, .183, .200, -.445, .043, sclera)
        # Follow the curved sclera at the pupil perimeter.
        ellipsoid_front("Pupil", 0, eye_z, .106, .118, -.481, .025, pupil)

    smile_x = -.018
    def smile_outline(rx, rz, lift, mid, y):
        return [(smile_x + rx*cos(t), y,
                 mid + lift*cos(t)**2 - .010*cos(t) + rz*sin(t)*(0.78 if sin(t) > 0 else 1))
                for t in angles]
    lips = [
        (.200, .096, .072, .497, -.392), (.203, .095, .072, .497, -.411),
        (.196, .089, .070, .497, -.432), (.179, .076, .068, .498, -.449),
        (.154, .054, .065, .497, -.455), (.143, .044, .062, .497, -.449),
        (.137, .040, .059, .497, -.435),
    ]
    if face_revision:
        # The lips stay the same size. Bring just the corners of the opening
        # inward to retain the two short dark pockets visible in the still.
        lips[-3:] = [(rx - inset, rz, lift, mid, y)
                     for (rx, rz, lift, mid, y), inset in zip(lips[-3:], (.004, .011, .013))]
    ring_surface("SmileRim", [smile_outline(*p) for p in lips], rim)
    front_loft("SmileInside", [smile_outline(.143, .045, .062, .497, -.435),
                               smile_outline(.006, .002, .001, .497, -.436)], mouth)

    def teeth(name, lower, span):
        vertices, faces = [], []
        for i in range(27):
            u = span * (2 * i / 26 - 1)
            x = smile_x + .142 * u
            arc = sqrt(1 - u*u)
            center = .497 + .062*u*u - .010*u
            edge = center + (-.043 if lower else .044*.78) * arc
            if smile_revision and lower:
                # The reference lower tooth rises in the middle; a curved
                # strip following the bottom lip leaves too much dark space.
                if face_revision:
                    # The credited front smile has nearly meeting tooth shapes
                    # on centre and dark corners. Keep its outer lip untouched.
                    dome = .5035 - .041 * (u / span)**2 - .010*u
                else:
                    dome = .501 - .044 * (u / span)**2 - .010*u
                width = dome - edge
                if width <= 0:
                    continue
            else:
                width = (.014 if lower else .023) * arc * (1 - (u / span)**4)
            a, b = (edge - .003, edge + width) if lower else (edge - width, edge + .003)
            vertices.extend(((x, -.441, a), (x, -.441, b)))
            if len(vertices) > 2:
                j = len(vertices) - 2
                faces.append((j-2, j, j+1, j-1))
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(vertices, [], faces)
        obj = bpy.data.objects.new(name, mesh)
        bpy.context.collection.objects.link(obj)
        mesh.materials.append(tooth)
    teeth("UpperSmile", False, .73 if smile_revision else .93)
    teeth("LowerSmile", True, .78 if smile_revision else .73)

    # The numeral in this still is a narrow, round-ended stroke without a flag or foot.
    limb("Numberling", [
        (1.233, 0, 0, .008, .005), (1.237, 0, 0, .021, .011),
        (1.248, 0, 0, .031, .015), (1.265, 0, 0, .034, .016),
        (1.598, 0, 0, .034, .016), (1.615, 0, 0, .031, .015),
        (1.626, 0, 0, .021, .011), (1.630, 0, 0, .008, .005),
    ], numberling)

    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = cube
    bpy.ops.object.join()
    cube.name = "SM_CoastOne_Smile02" if smile_revision else "SM_CoastOne"
    if face_revision:
        cube.name = "SM_CoastOne_Face03"
    cube.data.name = cube.name
    bpy.context.scene.cursor.location = (0, 0, 0)
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    return cube


def aim(obj, position):
    obj.rotation_euler = (Vector(position) - obj.location).to_track_quat("-Z", "Y").to_euler()


def render_study(directory, include_details=False):
    directory.mkdir(parents=True, exist_ok=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 32
    scene.cycles.use_denoising = True
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 4
    scene.render.resolution_x, scene.render.resolution_y = 540, 650
    scene.render.resolution_percentage = 100
    scene.view_settings.view_transform = "Khronos PBR Neutral"
    scene.view_settings.look = "None"
    scene.world = bpy.data.worlds.new("Neutral studio")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs["Color"].default_value = (.56, .63, .68, 1)
    scene.world.node_tree.nodes["Background"].inputs["Strength"].default_value = .5
    bpy.ops.mesh.primitive_plane_add(size=200)
    floor = bpy.context.object
    floor.data.materials.append(material("StudioFloor", "AFBCBA", .85))

    def area(name, pos, power, size, color):
        bpy.ops.object.light_add(type="AREA", location=pos)
        light = bpy.context.object
        light.name = name
        light.data.energy = power
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = color
        aim(light, (0, 0, .75))
    area("Key", (-2.4, -3.2, 4.7), 410, 3.3, (1, .94, .87))
    area("Fill", (2.8, -2.4, 2.9), 180, 3.8, (.84, .91, 1))
    area("Rim", (1.2, 2.2, 4.3), 430, 2.5, (1, .97, .92))
    area("Eye reflection", (.68, -3.0, 1.7), 9, .23, (1, 1, 1))
    bpy.ops.object.camera_add()
    scene.camera = bpy.context.object
    scene.camera.data.type = "ORTHO"
    scene.camera.data.ortho_scale = 2.03
    for name, degrees, height in [("front", 0, .96), ("three-quarter", 32, 1.50), ("profile", 90, .96)]:
        angle = radians(degrees)
        scene.camera.location = (12*sin(angle), -12*cos(angle), .815 + 3*(height - .815))
        aim(scene.camera, (0, 0, .815))
        scene.render.filepath = str(directory / (name + ".png"))
        bpy.ops.render.render(write_still=True)

    if include_details:
        # Close-ups have independent cameras, all centred on the face. The
        # exact side silhouette makes it possible to compare corneal relief.
        for name, degrees, target in [
            ("front-detail", 0, (0, -.4, .785)),
            ("profile-detail", 90, (0, -.37, .785)),
            ("angle-detail", 32, (0, -.33, .785)),
        ]:
            target = Vector(target)
            angle = radians(degrees)
            scene.camera.data.ortho_scale = .95
            scene.camera.location = target + Vector((12*sin(angle), -12*cos(angle), 0))
            aim(scene.camera, target)
            scene.render.filepath = str(directory / (name + ".png"))
            bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    action = parser.add_mutually_exclusive_group()
    action.add_argument("--smile-revision", action="store_true")
    action.add_argument("--face-revision", action="store_true")
    action.add_argument("--review-glb", type=Path, help="Re-import this GLB and render the matched studio views")

    parser.add_argument("--render-dir", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else [])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if args.review_glb:
        if not args.render_dir:
            parser.error("--review-glb requires --render-dir")
        bpy.ops.import_scene.gltf(filepath=str(args.review_glb.resolve()))
        render_study(args.render_dir.resolve(), include_details=True)
        sys.exit(0)
    character = build_character(args.smile_revision, args.face_revision)
    destination = Path(__file__).resolve().with_name(character.name + ".glb")
    bpy.ops.export_scene.gltf(filepath=str(destination), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_yup=True)
    if args.render_dir:
        render_study(args.render_dir.resolve())
