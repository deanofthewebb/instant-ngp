"""Author Twenty-Four, four columns of six, for the workshop doors. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_twentyfour.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Twenty-Four is drawn as Twenty with Four on top: twenty white cells with apricot
frames, counted in rows from the floor, and four of Four's green cells as the
top row. The left two columns and the right two columns each leave as one
Twelve, and on the display trolley the same cells rearrange into other
rectangles, so the twenty-four 80 cm cubes keep their own pivots. The frames,
face, limbs and numeral are one floor-pivot feature mesh that is hidden while
the cells travel and shown only in the standing four-by-six outline. This is a
first approximation for the game, not official art.
"""
import argparse
from math import radians, sin, cos
from pathlib import Path
import sys

import bpy

HERE = Path(__file__).resolve().parent
# The shared authoring helpers live in the game's SourceArt/Characters; this script may still be in a staging folder.
SHARED = next(p for p in (HERE, *(q/"SourceArt"/"Characters" for q in HERE.parents)) if (p/"build_one.py").exists())
sys.path.insert(0, str(SHARED))
from build_one import material
from build_two import body_cell, stroke
from build_three import arm
from build_seven import reset_origin
from build_canopy_cast import FIRST, PITCH, socket, smile, sole
from build_nine import render_studio as nine_studio
from build_ten import frame_strip

COLUMNS = (-1.20, -.40, .40, 1.20)
ROWS = 6
TENS = 20
TOP = FIRST + (ROWS-1)*PITCH


def twentyfour_numeral(z, ink):
    # A two: an arch over the top, a diagonal down to the left and a flat base.
    arch = [(-.105+.085*cos(radians(160-200*i/16)), -.032, z+.075+.085*sin(radians(160-200*i/16))) for i in range(17)]
    stroke("Numberling two", arch+[(-.19, -.032, z-.175), (-.02, -.032, z-.175)], .030, ink)
    # A four: a slope down to the bar, the bar, and the stem through it.
    stroke("Numberling four slope", [(.150, -.032, z+.175), (.030, -.032, z-.050), (.200, -.032, z-.050)], .030, ink)
    stroke("Numberling four stem", [(.150, -.032, z+.175), (.150, -.032, z-.175)], .030, ink)


def build():
    name = "TwentyFour"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    green = material(name+" green fours", "64D81D", .43, .26)
    apricot = material(name+" apricot frame", "F08A1E", .42, .26)
    skin = material(name+" limbs", "C8601C", .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for x in COLUMNS:
            o = body_cell(FIRST+PITCH*r, green if len(cells) >= TENS else cell)
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # An apricot frame inside each of the twenty white cells' front faces: Ten's frames in the Twenties' colour.
    for index in range(TENS):
        x, z = COLUMNS[index % 4], FIRST+PITCH*(index//4)
        for dz in (-.355, .355):
            frame_strip(x, z+dz, .74, .05, apricot)
        for dx in (-.355, .355):
            frame_strip(x+dx, z, .05, .66, apricot)
    for side in (-1, 1):
        socket(name, side*.40, TOP-.01, .224, .236, .46, apricot, white, ink, False)
        sole(side, skin, False, None)
        arm("Ready elbow", [(side*1.54, .01, 3.76, .074), (side*1.70, 0, 3.66, .088),
            (side*1.80, -.03, 3.50, .102), (side*1.78, -.08, 3.34, .110),
            (side*1.71, -.13, 3.30, .084), (side*1.66, -.135, 3.33, .02)], skin)
    smile(TOP-PITCH+.27, .32, apricot, cavity, white)
    twentyfour_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastTwentyFour_Trolley01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "twentyfour", 1.55, 9.8, 4.75)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
