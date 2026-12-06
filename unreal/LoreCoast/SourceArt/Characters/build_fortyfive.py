"""Author Forty-Five, five columns of nine, for the paper forest. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_fortyfive.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Forty-Five is drawn as Forty with Five on top: forty white cells with green
frames, counted in rows from the floor, and five of Five's cyan cells along the
top row. The left four columns leave as Thirty-Six and the right column of nine
leaves as Nine, so the forty-five 80 cm cubes keep their own pivots. The
frames, face, limbs and numeral are one floor-pivot feature mesh that is hidden
while the cells travel. This is a first approximation for the game, not
official art.
"""
import argparse
from math import radians, sin, cos
from pathlib import Path
import sys

import bpy

HERE = Path(__file__).resolve().parent
# In a staging folder the shared helpers are the project's own SourceArt/Characters scripts.
for folder in (HERE, *(parent/"SourceArt"/"Characters" for parent in HERE.parents)):
    if (folder/"build_one.py").is_file():
        sys.path.insert(0, str(folder))
        break
from build_one import aim, material
from build_two import body_cell, stroke
from build_three import arm
from build_seven import reset_origin
from build_canopy_cast import FIRST, PITCH, socket, smile, sole
from build_ten import frame_strip

NAME = "FortyFive"
COLUMNS = (-1.60, -.80, 0., .80, 1.60)
ROWS = 9
TENS = 40
TOP = FIRST + (ROWS-1)*PITCH
# Eighteen's arms hang one row below its top row; Forty-Five's hang the same way from its own.
ARM = TOP - 4.76


def fortyfive_numeral(z, ink):
    # A four: a slope down to the bar, the bar, and a stem through it.
    stroke("Numberling four slope", [(-.060, -.032, z+.175), (-.190, -.032, z-.050), (-.020, -.032, z-.050)], .029, ink)
    stroke("Numberling four stem", [(-.060, -.032, z+.175), (-.060, -.032, z-.175)], .030, ink)
    # A five: a flag, a short back and a round belly, as on Fifteen.
    belly = [(.105+.095*cos(radians(a)), -.032, z-.075+.100*sin(radians(a))) for a in range(125, -151, -18)]
    stroke("Numberling five", [(.185, -.032, z+.175), (.045, -.032, z+.175), (.040, -.032, z+.010)]+belly, .030, ink)


def build():
    cell = material(NAME+" enamel body", "F4F1EA", .40, .24)
    ones = material(NAME+" cyan fives", "28ACCA", .43, .26)
    frame = material(NAME+" green frame", "3DAA45", .42, .26)
    skin = material(NAME+" limbs", "2E8A38", .47, .24)
    white = material(NAME+" eye ivory", "FFF9EE", .34, .32)
    ink = material(NAME+" eye ink", "16131B", .22)
    cavity = material(NAME+" smile depth", "3A1418", .56)
    num = material(NAME+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for x in COLUMNS:
            o = body_cell(FIRST+PITCH*r, ones if len(cells) >= TENS else cell)
            o.location.x = x
            o.name = o.data.name = NAME+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # A green frame inside each of the forty white cells' front faces: Ten's frames in the Forties' colour.
    for index in range(TENS):
        x, z = COLUMNS[index % len(COLUMNS)], FIRST+PITCH*(index//len(COLUMNS))
        for dz in (-.355, .355):
            frame_strip(x, z+dz, .74, .05, frame)
        for dx in (-.355, .355):
            frame_strip(x+dx, z, .05, .66, frame)
    for side in (-1, 1):
        # The eyes look out of the cyan row; the feet stand under the second column in.
        socket(NAME, side*.46, TOP-.01, .250, .262, .46, frame, white, ink, False)
        before = list(bpy.context.scene.objects)
        sole(side, skin, False, None)
        for o in [o for o in bpy.context.scene.objects if o not in before]:
            o.location.x += side*.37
        arm("Ready elbow", [(side*1.94, .01, 3.76+ARM, .074), (side*2.10, 0, 3.66+ARM, .088),
            (side*2.20, -.03, 3.50+ARM, .102), (side*2.18, -.08, 3.34+ARM, .110),
            (side*2.11, -.13, 3.30+ARM, .084), (side*2.06, -.135, 3.33+ARM, .02)], skin)
    smile(TOP-PITCH+.27, .36, frame, cavity, white)
    fortyfive_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = NAME+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def render_studio(src, directory, prefix, centre, scale, face_z):
    """The shared studio of build_nine.py, with its camera and lamps raised to a tall figure's middle."""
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
    rise = centre-1.55
    for xyz, joule, size, col in [((-3.5, -5.7, 6.8+rise), 900, 5, (1, .89, .80)),
                                  ((4, -4.2, 4.5+rise), 380, 5, (.78, .89, 1)),
                                  ((2.8, 3.8, 5.4+rise), 860, 4, (.95, .94, 1))]:
        bpy.ops.object.light_add(type="AREA", location=xyz); o = bpy.context.object
        o.data.energy = joule; o.data.shape = "DISK"; o.data.size = size; o.data.color = col; aim(o, (0, 0, centre))
    bpy.ops.object.camera_add(); camera = bpy.context.object; camera.data.type = "ORTHO"; scene.camera = camera
    for tag, deg, size, cen in [("front", 0, scale, centre), ("quarter", 28, scale, centre), ("face", 12, 2.1, face_z)]:
        a = radians(deg); camera.location = (9*sin(a), -9*cos(a), cen+.46); aim(camera, (0, 0, cen))
        camera.data.ortho_scale = size
        scene.render.resolution_x = 500; scene.render.resolution_y = 500 if tag != "face" else 420
        scene.render.resolution_percentage = 100
        scene.render.filepath = str(directory/(prefix+"-"+tag+".png")); bpy.ops.render.render(write_still=True)


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastFortyFive_Forest01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); render_studio(src, args.studio.resolve(), "fortyfive", 4.15, 9.6, 7.20)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
