"""Build the Lore Coast passenger catamaran in meters, with the origin on its waterline.

blender -b -P build_harbor_ferry.py -- --render /absolute/path/waterline.png
"""

import argparse
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector

SOURCE = Path(__file__).resolve().parent
NAME = "SM_CoastFerry"
MAT = {}


def srgb(hex_string):
    rgb = [int(hex_string[i : i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(
        v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in rgb
    ) + (1,)


def material(name, color, roughness, metal=0):
    m = bpy.data.materials.new("Ferry_" + name)
    m.diffuse_color = srgb(color)
    m.use_backface_culling = True
    m.use_nodes = True
    p = m.node_tree.nodes.get("Principled BSDF")
    p.inputs["Base Color"].default_value = m.diffuse_color
    p.inputs["Roughness"].default_value = roughness
    p.inputs["Metallic"].default_value = metal
    MAT[name] = m
    return m


def mesh(name, verts, faces, finish, bevel=0):
    data = bpy.data.meshes.new(name)
    data.from_pydata(verts, [], faces)
    data.update()
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    data.materials.append(MAT[finish])
    if bevel:
        mod = obj.modifiers.new("Fabrication radius", "BEVEL")
        mod.width = bevel
        mod.segments = 3
        mod.limit_method = "ANGLE"
        mod.harden_normals = True
        obj.modifiers.new("Panel normals", "WEIGHTED_NORMAL")
    return obj


def loft(name, sections, finish, bevel=0, open_edges=()):
    count = len(sections[0])
    verts = [point for section in sections for point in section]
    faces = [tuple(range(count - 1, -1, -1))]
    for i in range(len(sections) - 1):
        for j in range(count):
            if j in open_edges:
                continue
            a = i * count + j
            b = i * count + (j + 1) % count
            faces.append((a, b, b + count, a + count))
    faces.append(tuple(range(len(verts) - count, len(verts))))
    return mesh(name, verts, faces, finish, bevel)


def slab(name, plan, low, high, finish, bevel=0):
    return loft(
        name, [[(x, y, h) for x, y in plan] for h in (low, high)], finish, bevel
    )


def box(name, center, dimensions, finish, bevel=0):
    x, y, z = center
    a, b, c = (dim * 0.5 for dim in dimensions)
    return slab(
        name,
        [(x - a, y - b), (x + a, y - b), (x + a, y + b), (x - a, y + b)],
        z - c,
        z + c,
        finish,
        bevel,
    )


def rail(start, end, radius=0.024, finish="Alloy"):
    start, end = Vector(start), Vector(end)
    bpy.ops.mesh.primitive_cylinder_add(
        vertices=10,
        radius=radius,
        depth=(end - start).length,
        location=(start + end) * 0.5,
    )
    obj = bpy.context.object
    obj.name = "Tube"
    obj.rotation_euler = (end - start).to_track_quat("Z", "Y").to_euler()
    obj.data.materials.append(MAT[finish])
    for face in obj.data.polygons:
        face.use_smooth = len(face.vertices) == 4
    return obj


def hull(side):
    # Long chine sections rise into two distinct fine stems above the waterline.
    stations = [
        (-7.2, 0.54, 0.82, -0.60),
        (-6.7, 0.67, 0.82, -0.72),
        (-5, 0.70, 0.83, -0.77),
        (-2, 0.71, 0.92, -0.79),
        (1, 0.69, 1.01, -0.77),
        (3.5, 0.59, 1.05, -0.68),
        (5.3, 0.45, 1.06, -0.50),
        (6.5, 0.28, 1.00, -0.27),
        (7.28, 0.13, 0.83, -0.04),
        (7.7, 0.025, 0.64, 0.18),
    ]
    rings = []
    for x, w, top, keel in stations:
        yc = side * (1.92 - 0.08 * max(0, (x - 3) / 4.7))
        # Cross section viewed from the bow, CCW in the local y/z plane.
        section = [
            (0, keel),
            (0.64 * w, keel + 0.12),
            (0.94 * w, keel * 0.43 + 0.035),
            (w, top * 0.63),
            (w * 0.997, top * 0.73),
            (w * 0.992, top * 0.78),
            (0.93 * w, top),
            (-0.93 * w, top),
            (-w * 0.992, top * 0.78),
            (-w * 0.997, top * 0.73),
            (-w, top * 0.63),
            (-0.94 * w, keel * 0.43 + 0.035),
            (-0.64 * w, keel + 0.12),
        ]
        rings.append([(x, yc + y, z) for y, z in section])
    obj = loft("Wave-piercing hull", rings, "Lagoon", 0.018)
    for key in ["Ivory", "Ochre", "Rubber"]:
        obj.data.materials.append(MAT[key])
    for face in obj.data.polygons[1:-1]:
        edge = (face.index - 1) % 13
        face.material_index = 1 if edge in (5, 6, 7) else 2 if edge in (4, 8) else 0
        face.use_smooth = edge in (0, 1, 2, 10, 11, 12)


def deck_rail(path, height=0.88):
    for x, y, z in path:
        rail((x, y, z), (x, y, z + height), 0.025)
    for a, b in zip(path, path[1:]):
        for h, r in ((height, 0.029), (0.48, 0.015)):
            rail((a[0], a[1], a[2] + h), (b[0], b[1], b[2] + h), r)


def pane(name, points):
    # Opaque, coated marine glazing keeps all draw calls in the opaque mobile pass.
    direction = (Vector(points[1]) - Vector(points[0])).cross(
        Vector(points[2]) - Vector(points[0])
    )
    midpoint = sum((Vector(point) for point in points), Vector((0, 0, 0))) / len(points)
    outward = (
        Vector((1, 0, 0)) if name == "Bridge windscreen" else Vector((0, midpoint.y, 0))
    )
    order = (0, 1, 2, 3) if direction.dot(outward) > 0 else (3, 2, 1, 0)
    mesh(name, points, [order], "Glass")


def life_ring(side):
    # The ring is lashed to the aft rail clear of the passenger opening.
    x, y, z = -6.43, side * 2.49, 1.60
    bpy.ops.mesh.primitive_torus_add(
        location=(x, y, z),
        rotation=(math.pi / 2, 0, 0),
        major_segments=36,
        minor_segments=8,
        major_radius=0.245,
        minor_radius=0.066,
    )
    ring = bpy.context.object
    ring.name = "Rescue ring"
    ring.data.materials.append(MAT["Ochre"])
    ring.data.materials.append(MAT["Ivory"])
    for face in ring.data.polygons:
        angle = math.atan2(face.center.y, face.center.x)
        band = (angle - math.pi / 4) % (math.pi / 2)
        face.material_index = 1 if min(band, math.pi / 2 - band) < 0.12 else 0
        face.use_smooth = True
    rail((x - 0.21, y, 1.83), (x - 0.21, y, 1.90), 0.012, "Rubber")
    rail((x + 0.21, y, 1.83), (x + 0.21, y, 1.90), 0.012, "Rubber")


def label(side):
    bpy.ops.object.text_add(location=(-2.1, side * 2.044, 1.40))
    text = bpy.context.object
    text.data.body = "L O R E   C O A S T"
    text.data.align_x = "CENTER"
    text.data.align_y = "CENTER"
    text.data.size = 0.235
    text.data.extrude = 0.001
    text.data.resolution_u = 3
    text.rotation_euler = (math.pi / 2, 0, 0 if side < 0 else math.pi)
    text.data.materials.append(MAT["Lagoon"])
    bpy.ops.object.convert(target="MESH")


def build():
    material("Ivory", "ECE7D5", 0.32, 0.17)
    material("Lagoon", "176467", 0.3, 0.28)
    material("Glass", "142E37", 0.155, 0.31)
    material("Alloy", "9BAEB0", 0.285, 0.76)
    material("Rubber", "293638", 0.66, 0.02)
    material("Ochre", "D87C38", 0.36, 0.17)
    for side in [-1, 1]:
        hull(side)
    plan = [
        (-7.02, -2.32),
        (-6.68, -2.56),
        (3.9, -2.56),
        (5.4, -2.35),
        (6.04, -1.94),
        (6.04, 1.94),
        (5.4, 2.35),
        (3.9, 2.56),
        (-6.68, 2.56),
        (-7.02, 2.32),
    ]
    slab("Bridge deck", plan, 0.62, 1.04, "Ivory", 0.045)
    slab(
        "Rubbing strake", [(x, y * 1.013) for x, y in plan], 0.82, 0.94, "Rubber", 0.035
    )
    slab(
        "Working deck",
        [(x * 0.995, y * 0.985) for x, y in plan],
        1.038,
        1.067,
        "Alloy",
        0.012,
    )

    # The windscreen slopes aft into a long wheelhouse. The roof projects
    # forward beyond the glazing and shades the open boarding foredeck.
    def cabin_section(z, half, stern, bow, roundoff):
        return [
            (stern, -half + 0.22, z),
            (stern + 0.22, -half, z),
            (bow - roundoff, -half, z),
            (bow, -half + 0.43, z),
            (bow, half - 0.43, z),
            (bow - roundoff, half, z),
            (stern + 0.22, half, z),
            (stern, half - 0.22, z),
        ]

    loft(
        "Coaming",
        [
            cabin_section(1.06, 2.04, -5.28, 4.64, 0.44),
            cabin_section(1.72, 2.04, -5.24, 4.53, 0.44),
        ],
        "Ivory",
        0.055,
    )
    loft(
        "Faceted salon",
        [
            cabin_section(1.69, 2.04, -5.24, 4.54, 0.44),
            cabin_section(3.13, 1.86, -4.98, 3.62, 0.42),
        ],
        "Ivory",
        0.035,
        open_edges=(1, 5),
    )

    def side_y(z):
        return 2.04 - (z - 1.69) * 0.18 / 1.44 + 0.014

    for s in [-1, 1]:
        # Full-height boarding door at the head of the gangway. Its glazing,
        # printed sill and meeting stile are offset from the removable rail.
        def door_y(z):
            return s * (side_y(max(z, 1.69)) + 0.014)

        door = [
            (-5.0, door_y(1.08), 1.08),
            (-4.08, door_y(1.08), 1.08),
            (-4.08, door_y(3.02), 3.02),
            (-4.88, door_y(3.02), 3.02),
        ]
        mesh(
            "Boarding door seam",
            door,
            [(0, 1, 2, 3) if s < 0 else (3, 2, 1, 0)],
            "Rubber",
        )
        door2 = [
            (-4.958, door_y(1.12) + s * 0.007, 1.12),
            (-4.12, door_y(1.12) + s * 0.007, 1.12),
            (-4.12, door_y(2.97) + s * 0.007, 2.97),
            (-4.85, door_y(2.97) + s * 0.007, 2.97),
        ]
        mesh(
            "Enamel boarding door",
            door2,
            [(0, 1, 2, 3) if s < 0 else (3, 2, 1, 0)],
            "Ivory",
        )
        pane(
            "Door glass",
            [
                (-4.88, door_y(1.77) + s * 0.019, 1.77),
                (-4.17, door_y(1.77) + s * 0.019, 1.77),
                (-4.17, door_y(2.90) + s * 0.019, 2.90),
                (-4.79, door_y(2.90) + s * 0.019, 2.90),
            ],
        )
        rail(
            (-4.19, door_y(1.48) + s * 0.045, 1.48),
            (-4.19, door_y(1.74) + s * 0.045, 1.74),
            0.021,
            "Alloy",
        )
        # The solid sides stop at the sill. Recessed panes and proud jambs
        # leave a real 14 cm reveal in the long salon openings. The lower
        # silhouettes of upholstered seats sit behind the outer frame line.
        box("Salon sill", (-0.44, s * 1.99, 1.735), (9.08, 0.13, 0.145), "Ivory", 0.023)
        box(
            "Salon header", (-0.76, s * 1.84, 3.075), (8.15, 0.14, 0.13), "Ivory", 0.023
        )
        for i in range(6):
            left = -3.98 + 1.215 * i
            right = left + 1.215
            corners = [
                Vector((left, s * side_y(1.81), 1.81)),
                Vector((right, s * side_y(1.81), 1.81)),
                Vector((right - 0.16, s * side_y(3.00), 3.00)),
                Vector((left - 0.16, s * side_y(3.00), 3.00)),
            ]
            center = sum(corners, Vector((0, 0, 0))) / 4
            inners = []
            for j, pt in enumerate(corners):
                inside = center + (pt - center) * 0.94
                # Hinged upper edge of alternating hoppers tips into the cabin.
                depth = 0.13 + (0.055 if i in (1, 4) and j >= 2 else 0)
                inside.y -= s * depth
                inners.append(inside)
            reveal = mesh(
                "Extruded window jamb",
                corners + inners,
                [
                    (j, (j + 1) % 4, 4 + (j + 1) % 4, 4 + j)
                    if s < 0
                    else (j, 4 + j, 4 + (j + 1) % 4, (j + 1) % 4)
                    for j in range(4)
                ],
                "Alloy",
            )
            pane("Recessed salon pane", inners)
            rail(corners[0], corners[3], 0.028, "Rubber")
            if i in (1, 3, 5):
                box(
                    "Seat headrest",
                    (left + 0.45, s * 1.97, 1.89),
                    (0.38, 0.072, 0.26),
                    "Rubber",
                    0.048,
                )
                box(
                    "Headrest shoulder",
                    (left + 0.45, s * 1.98, 1.975),
                    (0.34, 0.037, 0.035),
                    "Lagoon",
                    0.015,
                )
            if i in (1, 4):
                rail(
                    inners[0].lerp(inners[3], 0.72),
                    inners[1].lerp(inners[2], 0.72),
                    0.014,
                    "Rubber",
                )
        pane(
            "Bridge quarter glass",
            [
                (3.30, s * side_y(1.81), 1.81),
                (4.015, s * side_y(1.81), 1.81),
                (3.25, s * side_y(3.00), 3.00),
                (3.13, s * side_y(3.00), 3.00),
            ],
        )
        # Narrow front corner panes continue from the side lights into the two windshields.
        pane(
            "Bridge corner",
            [
                (4.070, s * 1.990, 1.81),
                (4.455, s * 1.598, 1.81),
                (3.702, s * 1.454, 3.00),
                (3.313, s * 1.852, 3.00),
            ],
        )
        label(s)

    def windshield_x(z):
        return 4.54 - (z - 1.69) * 0.92 / 1.44 + 0.019

    for low, high in [(-1.50, -0.06), (0.06, 1.50)]:
        pane(
            "Bridge windscreen",
            [
                (windshield_x(1.81), low, 1.81),
                (windshield_x(1.81), high, 1.81),
                (windshield_x(3.00), high * 0.925, 3.00),
                (windshield_x(3.00), low * 0.925, 3.00),
            ],
        )
        a = (windshield_x(1.84) + 0.012, low + 0.37, 1.84)
        b = (windshield_x(2.40) + 0.012, high - 0.36, 2.40)
        rail(a, b, 0.014, "Rubber")
    roof = [
        (-6.18, -1.97),
        (-5.83, -2.27),
        (3.21, -2.19),
        (4.99, -1.93),
        (5.19, -1.62),
        (5.19, 1.62),
        (4.99, 1.93),
        (3.21, 2.19),
        (-5.83, 2.27),
        (-6.18, 1.97),
    ]
    slab("Visor reveal", roof, 3.12, 3.245, "Lagoon", 0.04)
    slab(
        "Curved roof cap",
        [(x * 0.997, y * 0.999) for x, y in roof],
        3.23,
        3.35,
        "Ivory",
        0.065,
    )
    for s in [-1, 1]:
        rail((-5.83, s * 1.90, 1.06), (-5.83, s * 1.90, 3.13), 0.044)
        rail((4.84, s * 1.77, 1.06), (4.81, s * 1.75, 3.13), 0.04)
        life_ring(s)
        # The 1.22 m unrailed gap is for a gangway, each side at the aft salon door.
        deck_rail([(x, s * 2.46, 1.067) for x in [-6.62, -5.24]])
        deck_rail(
            [(x, s * 2.45, 1.067) for x in [-4.02, -2.9, -1.45, 0, 1.6, 3.2, 4.35]]
            + [(5.40, s * 2.22, 1.067), (5.90, s * 1.91, 1.067)]
        )
        for x in [-4.05, 1.35]:
            # The fender eye hangs from the actual middle rail, then over the
            # strake. Its line meets the cap without disappearing behind the hull.
            top = (x + 0.17, s * 2.45, 1.548)
            edge = (x + 0.05, s * 2.62, 1.065)
            eye = (x, s * 2.657, 0.93)
            rail(top, edge, 0.017, "Rubber")
            rail(edge, eye, 0.017, "Rubber")
            box(
                "Fender eye",
                (x, s * 2.657, 0.918),
                (0.11, 0.084, 0.08),
                "Rubber",
                0.025,
            )
            box(
                "Side fender",
                (x, s * 2.657, 0.608),
                (0.23, 0.195, 0.63),
                "Rubber",
                0.077,
            )
        box("Cleat", (-6.65, s * 1.70, 1.12), (0.30, 0.075, 0.10), "Alloy", 0.026)
    deck_rail([(5.91, y, 1.067) for y in [-1.91, -0.94, 0, 0.94, 1.91]])
    deck_rail([(-6.81, y, 1.067) for y in [-2.30, -1.25, 0, 1.25, 2.30]])
    box("Bridge escape hatch", (2.11, -0.32, 3.382), (0.88, 0.79, 0.075), "Alloy", 0.06)
    box("Hatch light", (2.11, -0.32, 3.425), (0.76, 0.67, 0.035), "Glass", 0.055)
    for y in [-1.31, 1.31]:
        for i in range(4):
            box(
                "Raised longitudinal roof bead",
                (-2.22, y + i * 0.074, 3.36),
                (6.57, 0.028, 0.016),
                "Ivory",
                0.007,
            )
    # Ventilation and a low radar arch. Keep the signal lantern dominant in the scene.
    for x in [-3.68, -2.56]:
        box("Vent cover", (x, 0, 3.48), (1.02, 1.18, 0.28), "Ivory", 0.07)
        for i in range(6):
            box(
                "Exhaust louvre",
                (x - 0.34 + i * 0.136, 0, 3.625),
                (0.044, 0.81, 0.014),
                "Rubber",
                0.004,
            )
    for s in [-1, 1]:
        rail((0.35, s * 0.72, 3.34), (0.03, s * 0.48, 4.13), 0.052, "Alloy")
    rail((0.03, -0.49, 4.13), (0.03, 0.49, 4.13), 0.052, "Alloy")
    box("Radar scanner", (0.03, 0, 4.235), (0.20, 1.16, 0.14), "Ivory", 0.06)
    rail((0.05, 0, 4.28), (0.04, 0, 4.65), 0.015, "Rubber")

    objects = list(bpy.context.scene.objects)
    for o in objects:
        bpy.context.view_layer.objects.active = o
        if o.type == "MESH":
            for mod in list(o.modifiers):
                bpy.ops.object.modifier_apply(modifier=mod.name)
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.object.join()
    model = bpy.context.object
    model.name = NAME
    model.data.name = NAME
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.export_scene.gltf(
        filepath=str(SOURCE / (NAME + ".glb")),
        export_format="GLB",
        use_selection=True,
        export_yup=True,
        export_texcoords=False,
        export_tangents=False,
    )


def aim(obj, at):
    obj.rotation_euler = (Vector(at) - obj.location).to_track_quat("-Z", "Y").to_euler()


def render(path):
    # Re-open the distributed GLB before setting up the waterline study.
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(SOURCE / (NAME + ".glb")))
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 22
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 1376
    scene.render.resolution_y = 860
    scene.render.resolution_percentage = 100
    world = bpy.data.worlds.new("Estuary sky")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    sky = world.node_tree.nodes.new("ShaderNodeTexSky")
    try:
        sky.sky_type = "MULTIPLE_SCATTERING"
    except TypeError:
        sky.sky_type = "NISHITA"
    if hasattr(sky, "sun_elevation"):
        sky.sun_elevation = math.radians(24)
        sky.sun_rotation = math.radians(228)
    if hasattr(sky, "sun_disc"):
        sky.sun_disc = False
    bg.inputs["Strength"].default_value = 0.16
    world.node_tree.links.new(sky.outputs[0], bg.inputs["Color"])
    bpy.ops.object.light_add(type="SUN", location=(6, -8, 9))
    sun = bpy.context.object
    aim(sun, (0, 0, 0))
    sun.data.energy = 3.3
    sun.data.angle = math.radians(3)
    sun.data.color = (1, 0.72, 0.45)
    bpy.ops.object.light_add(type="AREA", location=(-5, 6, 8))
    rim = bpy.context.object
    aim(rim, (0, 0, 1))
    rim.data.energy = 350
    rim.data.shape = "DISK"
    rim.data.size = 9
    rim.data.color = (0.68, 0.84, 1)
    bpy.ops.mesh.primitive_plane_add(size=6000, location=(0, 0, 0))
    water = bpy.data.materials.new("ReviewWater")
    water.use_nodes = True
    bpy.context.object.data.materials.append(water)
    nodes = water.node_tree.nodes
    links = water.node_tree.links
    shader = nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = srgb("1C616D")
    shader.inputs["Metallic"].default_value = 0.34
    shader.inputs["Roughness"].default_value = 0.17
    shader.inputs["IOR"].default_value = 1.333
    tex = nodes.new("ShaderNodeTexCoord")
    scale = nodes.new("ShaderNodeVectorMath")
    scale.operation = "MULTIPLY"
    scale.inputs[1].default_value = (0.80, 2.65, 1)
    links.new(tex.outputs["Object"], scale.inputs[0])
    noise = nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = 2.2
    noise.inputs["Detail"].default_value = 3
    links.new(scale.outputs["Vector"], noise.inputs["Vector"])
    bump = nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.19
    bump.inputs["Distance"].default_value = 0.055
    links.new(noise.outputs["Fac"], bump.inputs["Height"])
    links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    # A dark photographer's flag reflected in the glass breaks up the broad sky.
    bpy.ops.mesh.primitive_plane_add(size=2, location=(-4, -18, 2.4))
    flag = bpy.context.object
    flag.rotation_euler = (math.pi / 2, 0, -0.20)
    flag.scale = (9, 1.75, 1)
    flag.visible_camera = False
    flag.visible_shadow = False
    flag.data.materials.append(material("Reflection flag", "2C383C", 0.8))
    bpy.ops.object.camera_add(location=(15.9, -21.5, 5.3))
    cam = bpy.context.object
    scene.camera = cam
    cam.data.lens = 54
    aim(cam, (0.55, 0, 1.47))
    cam.data.clip_end = 10000
    scene.view_settings.view_transform = "AgX"
    path.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--render", type=Path)
    args = parser.parse_args(
        sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else []
    )
    bpy.ops.wm.read_factory_settings(use_empty=True)
    build()
    if args.render:
        render(args.render.resolve())
