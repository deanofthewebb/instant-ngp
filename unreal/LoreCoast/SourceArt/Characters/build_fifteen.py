"""Author Fifteen, three columns of five, for the portable harbor. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_fifteen.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Fifteen is drawn as Ten beside Five: two columns of white cells with red frames
and one column of Five's cyan. The two white columns leave as Ten and the cyan
column as Five, so the fifteen 80 cm cubes keep their own pivots. The frames,
face, limbs and numeral are one floor-pivot feature mesh that is hidden while
the cells travel. This is a first approximation for the game, not official art.
"""
import argparse
from math import radians, sin, cos
from pathlib import Path
import sys

import bpy

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from build_one import material
from build_two import body_cell, stroke
from build_three import arm
from build_seven import reset_origin
from build_canopy_cast import FIRST, PITCH, socket, smile, sole
from build_nine import render_studio as nine_studio
from build_ten import frame_strip

COLUMNS = (-.80, 0., .80)
ROWS = 5
TOP = FIRST + (ROWS-1)*PITCH


def fifteen_numeral(z, ink):
    stroke("Numberling one", [(-.145, -.032, z+.135), (-.110, -.032, z+.175), (-.110, -.032, z-.175)], .030, ink)
    stroke("Numberling one base", [(-.155, -.032, z-.175), (-.065, -.032, z-.175)], .028, ink)
    # A five: a flag across the top, a short stem and a round belly.
    belly = [(.075+.095*cos(radians(a)), -.032, z-.06+.095*sin(radians(a))) for a in range(140, -155, -15)]
    stroke("Numberling five", [(.17, -.032, z+.175), (.01, -.032, z+.175), (.0, -.032, z+.01)]+belly, .030, ink)


def build():
    name = "Fifteen"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    cyan = material(name+" cyan fives", "28ACCA", .50, .18)
    red = material(name+" red frame", "E0262B", .42, .26)
    skin = material(name+" limbs", "C81E25", .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for c, x in enumerate(COLUMNS):
            o = body_cell(FIRST+PITCH*r, cyan if c == 2 else cell)
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # A red frame inside each white cell's front face, as on Ten.
    for r in range(ROWS):
        for x in COLUMNS[:2]:
            z = FIRST+PITCH*r
            for dz in (-.355, .355):
                frame_strip(x, z+dz, .74, .05, red)
            for dx in (-.355, .355):
                frame_strip(x+dx, z, .05, .66, red)
    for side in (-1, 1):
        socket(name, side*.42, TOP-.01, .224, .236, .46, red, white, ink, False)
        sole(side, skin, False, None)
        arm("Ready elbow", [(side*1.14, .01, 2.96, .074), (side*1.30, 0, 2.86, .088),
            (side*1.40, -.03, 2.70, .102), (side*1.38, -.08, 2.54, .110),
            (side*1.31, -.13, 2.50, .084), (side*1.26, -.135, 2.53, .02)], skin)
    smile(TOP-PITCH+.27, .32, red, cavity, white)
    fifteen_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastFifteen_Harbor01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "fifteen", 1.55, 8.4, 4.0)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
