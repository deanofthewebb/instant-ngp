"""Author Nine, a three-by-three square, for the listening bench. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_nine.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Nine shares the square brow tiles of Four, the other square number on the coast.
Each of the nine 80 cm cubes keeps its own pivot so Five and Four can leave as
countable groups. The face, limbs and numeral are one floor-pivot feature mesh.
"""
import argparse
from math import pi, radians, sin, cos
from pathlib import Path
import sys

import bpy

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from build_one import aim, material
from build_two import body_cell, stroke
from build_three import arm
from build_seven import reset_origin
from build_canopy_cast import FIRST, PITCH, socket, smile, sole, tile

COLUMNS = (-.80, 0., .80)
EYE_Z = FIRST + 2*PITCH - .02
SMILE_Z = FIRST + PITCH + .25
NUMERAL_Z = FIRST + 2*PITCH + .40 + .315


def new_objects(before):
    return [o for o in bpy.context.scene.objects if o not in before]


def nine_numeral(z, ink):
    loop = []
    for i in range(41):
        t = 2*pi*i/40
        loop.append((.082*cos(t), -.032, z+.075+.092*sin(t)))
    stroke("Rounded numberling Nine", loop, .030, ink)
    stroke("Numberling tail", [(.082, -.032, z+.075), (.074, -.032, z-.06), (.036, -.032, z-.165), (-.04, -.032, z-.19)], .031, ink)


def build():
    name = "Nine"
    cell = material(name+" enamel body", "AEB3B9", .42, .24)
    skin = material(name+" limbs", "414A55", .47, .24)
    trim = material(name+" face", "485461", .38, .29)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "26222B", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(3):
        for x in COLUMNS:
            o = body_cell(FIRST+PITCH*r, cell)
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    for side in (-1, 1):
        x = side*.36
        socket(name, x, EYE_Z, .232, .244, .46, trim, white, ink, False)
        # The square brows sit level: Nine listens rather than leans in.
        for dx in (-.098, .098):
            tile(x+dx, EYE_Z+.31, 0., trim)
        before = list(bpy.context.scene.objects)
        sole(side, skin, False, None)
        for o in new_objects(before):
            o.location.x += side*.46
        # Relaxed arms hang beside the outer columns, hands open toward the bench.
        arm("Listening elbow", [(side*1.14, .01, 1.62, .078), (side*1.30, .0, 1.53, .090),
            (side*1.40, -.03, 1.38, .104), (side*1.38, -.08, 1.22, .112),
            (side*1.31, -.13, 1.16, .086), (side*1.25, -.135, 1.18, .02)], skin)
    smile(SMILE_Z, .30, trim, cavity, white)
    nine_numeral(NUMERAL_Z, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def render_studio(src, directory, prefix="nine", h=1.55, scale=3.9, face_z=2.2):
    # Reimport the export before photographing it.
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(src))
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"; scene.cycles.device = "CPU"; scene.cycles.samples = 10
    scene.cycles.use_denoising = True; scene.render.threads_mode = "FIXED"; scene.render.threads = 2
    scene.view_settings.view_transform = "Khronos PBR Neutral"; scene.view_settings.exposure = -.45
    scene.world = bpy.data.worlds.new("Soft studio daylight"); scene.world.use_nodes = True
    bg = scene.world.node_tree.nodes["Background"]
    bg.inputs[0].default_value = (.63, .71, .79, 1); bg.inputs[1].default_value = .44
    bpy.ops.mesh.primitive_plane_add(size=200)
    bpy.context.object.data.materials.append(material("Studio floor", "7E9198", .73))
    h = 1.55
    for xyz, joule, size, col in [((-3.5, -5.7, 6.8), 640, 4, (1, .89, .80)),
                                  ((4, -4.2, 4.5), 270, 4, (.78, .89, 1)),
                                  ((2.8, 3.8, 5.4), 610, 3, (.95, .94, 1))]:
        bpy.ops.object.light_add(type="AREA", location=xyz); o = bpy.context.object
        o.data.energy = joule; o.data.shape = "DISK"; o.data.size = size; o.data.color = col; aim(o, (0, 0, h))
    bpy.ops.object.camera_add(); camera = bpy.context.object; camera.data.type = "ORTHO"; scene.camera = camera
    for tag, deg, size, cen in [("front", 0, scale, h), ("quarter", 28, scale, h), ("face", 12, 2.1, face_z)]:
        a = radians(deg); camera.location = (6*sin(a), -6*cos(a), cen+.46); aim(camera, (0, 0, cen))
        camera.data.ortho_scale = size
        scene.render.resolution_x = 500; scene.render.resolution_y = 500 if tag != "face" else 420
        scene.render.resolution_percentage = 100
        scene.render.filepath = str(directory/(prefix+"-"+tag+".png")); bpy.ops.render.render(write_still=True)


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastNine_Bench01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); render_studio(src, args.studio.resolve())
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
