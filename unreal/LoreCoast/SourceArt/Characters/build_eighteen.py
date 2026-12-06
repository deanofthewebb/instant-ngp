"""Author Eighteen, three columns of six, for the lock bridge. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_eighteen.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Eighteen is drawn as Ten with Eight on top: ten white cells with red frames,
counted in rows from the floor, and eight of Eight's magenta cells above them.
The lower three rows and the upper three rows each leave as one Nine, so the
eighteen 80 cm cubes keep their own pivots. The frames, face, limbs and numeral
are one floor-pivot feature mesh that is hidden while the cells travel. This is
a first approximation for the game, not official art.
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
ROWS = 6
TOP = FIRST + (ROWS-1)*PITCH


def eighteen_numeral(z, ink):
    stroke("Numberling one", [(-.150, -.032, z+.135), (-.115, -.032, z+.175), (-.115, -.032, z-.175)], .030, ink)
    stroke("Numberling one base", [(-.160, -.032, z-.175), (-.070, -.032, z-.175)], .028, ink)
    # An eight: a smaller loop over a larger one.
    upper = [(.075+.065*cos(radians(a)), -.032, z+.095+.075*sin(radians(a))) for a in range(-90, 271, 15)]
    lower = [(.075+.080*cos(radians(a)), -.032, z-.085+.090*sin(radians(a))) for a in range(90, 451, 15)]
    stroke("Numberling eight top", upper, .028, ink)
    stroke("Numberling eight base", lower, .030, ink)


def build():
    name = "Eighteen"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    magenta = material(name+" magenta eights", "ED27A0", .43, .26)
    red = material(name+" red frame", "E0262B", .42, .26)
    skin = material(name+" limbs", "C81E25", .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for c, x in enumerate(COLUMNS):
            o = body_cell(FIRST+PITCH*r, magenta if len(cells) >= 10 else cell)
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # A red frame inside each of the ten white cells' front faces, as on Ten.
    for index in range(10):
        x, z = COLUMNS[index % 3], FIRST+PITCH*(index//3)
        for dz in (-.355, .355):
            frame_strip(x, z+dz, .74, .05, red)
        for dx in (-.355, .355):
            frame_strip(x+dx, z, .05, .66, red)
    for side in (-1, 1):
        socket(name, side*.42, TOP-.01, .224, .236, .46, red, white, ink, False)
        sole(side, skin, False, None)
        arm("Ready elbow", [(side*1.14, .01, 3.76, .074), (side*1.30, 0, 3.66, .088),
            (side*1.40, -.03, 3.50, .102), (side*1.38, -.08, 3.34, .110),
            (side*1.31, -.13, 3.30, .084), (side*1.26, -.135, 3.33, .02)], skin)
    smile(TOP-PITCH+.27, .32, red, cavity, white)
    eighteen_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastEighteen_Bridge01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "eighteen", 1.55, 9.6, 4.75)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
