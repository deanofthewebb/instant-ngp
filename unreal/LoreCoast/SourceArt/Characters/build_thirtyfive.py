"""Author Thirty-Five, seven columns of five, for the inlet's signal. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_thirtyfive.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Thirty-Five is drawn as Thirty beside Five: six columns of white cells, each
with a yellow frame for the Thirties, and one column of Five's cyan. The six
white columns leave as Thirty and the cyan column as Five, so the thirty-five
80 cm cubes keep their own pivots. The frames, face, limbs and numeral are one
floor-pivot feature mesh that is hidden while the cells travel. With --studio
the three review views are also joined side by side as thirtyfive-studio.jpg.
This is a first approximation for the game, not official art.
"""
import argparse
from math import radians, sin, cos
from pathlib import Path
import subprocess
import sys

import bpy

HERE = Path(__file__).resolve().parent
# In a staging folder the shared helpers are the project's own SourceArt/Characters.
SHARED = HERE if (HERE/"build_one.py").is_file() else HERE.parents[4]/"SourceArt/Characters"
if SHARED != HERE:
    # Borrow the shared helpers without writing bytecode beside them.
    sys.dont_write_bytecode = True
sys.path.insert(0, str(SHARED))
from build_one import material
from build_two import body_cell, stroke
from build_three import arm
from build_seven import reset_origin
from build_canopy_cast import FIRST, PITCH, socket, smile, sole
from build_nine import render_studio as nine_studio
from build_ten import frame_strip

COLUMNS = (-2.40, -1.60, -.80, 0., .80, 1.60, 2.40)
ROWS = 5
TOP = FIRST + (ROWS-1)*PITCH


def thirtyfive_numeral(z, ink):
    # A three: a smaller bowl over a larger one, both open to the left.
    upper = [(-.110+.078*cos(radians(a)), -.032, z+.092+.078*sin(radians(a))) for a in range(150, -91, -15)]
    lower = [(-.110+.090*cos(radians(a)), -.032, z-.078+.090*sin(radians(a))) for a in range(90, -151, -15)]
    stroke("Numberling three top", upper, .029, ink)
    stroke("Numberling three base", lower, .030, ink)
    # A five: a flag across the top, a short stem and a round belly.
    belly = [(.11+.095*cos(radians(a)), -.032, z-.06+.095*sin(radians(a))) for a in range(140, -155, -15)]
    stroke("Numberling five", [(.205, -.032, z+.175), (.045, -.032, z+.175), (.035, -.032, z+.01)]+belly, .030, ink)


def build():
    name = "ThirtyFive"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    cyan = material(name+" cyan fives", "28ACCA", .50, .18)
    yellow = material(name+" yellow frame", "E8B81C", .42, .26)
    skin = material(name+" limbs", "B8860F", .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for c, x in enumerate(COLUMNS):
            o = body_cell(FIRST+PITCH*r, cyan if c == 6 else cell)
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # A yellow frame inside each white cell's front face, as on Thirty; Five's column stays plain cyan.
    for r in range(ROWS):
        for x in COLUMNS[:6]:
            z = FIRST+PITCH*r
            for dz in (-.355, .355):
                frame_strip(x, z+dz, .74, .05, yellow)
            for dx in (-.355, .355):
                frame_strip(x+dx, z, .05, .66, yellow)
    for side in (-1, 1):
        # The eyes sit either side of the middle column, on the top row.
        socket(name, side*.42, TOP-.01, .224, .236, .46, yellow, white, ink, False)
        # The feet stand further out than Twenty's, under the wide body.
        before = set(bpy.context.scene.objects)
        sole(side, skin, False, None)
        for o in set(bpy.context.scene.objects)-before:
            o.location.x += side*1.20
        arm("Ready elbow", [(side*2.74, .01, 2.96, .074), (side*2.90, 0, 2.86, .088),
            (side*3.00, -.03, 2.70, .102), (side*2.98, -.08, 2.54, .110),
            (side*2.91, -.13, 2.50, .084), (side*2.86, -.135, 2.53, .02)], skin)
    smile(TOP-PITCH+.27, .32, yellow, cavity, white)
    thirtyfive_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def studio_sheet(directory, prefix):
    # The three review views side by side at one height, as in the art reviews.
    views = [str(directory/(prefix+"-"+tag+".png")) for tag in ("front", "quarter", "face")]
    subprocess.run(["ffmpeg", "-nostdin", "-y", "-loglevel", "error", "-i", views[0], "-i", views[1], "-i", views[2],
                    "-filter_complex", "[2:v]scale=-2:500[face];[0:v][1:v][face]hstack=inputs=3",
                    "-frames:v", "1", "-q:v", "3", str(directory/(prefix+"-studio.jpg"))], check=True)


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastThirtyFive_Signal01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "thirtyfive", 1.55, 10.8, 4.0)
        studio_sheet(args.studio.resolve(), "thirtyfive")
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
