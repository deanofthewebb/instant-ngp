"""Author Forty, eight columns of five, for the festival pavilion. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_forty.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Forty is drawn as two Twenties side by side: forty white cells, each with a
green frame for the Forties. The left four columns and the right four columns
each leave as one Twenty, so the forty 80 cm cubes keep their own pivots. The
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
# The shared helpers live beside the other characters in the project.
SHARED = Path(__file__).resolve().parent
for folder in (SHARED, HERE):
    sys.path.insert(0, str(folder))
from build_one import material
from build_two import body_cell, stroke
from build_three import arm
from build_seven import reset_origin
from build_canopy_cast import FIRST, PITCH, socket, smile, sole
from build_nine import render_studio as nine_studio
from build_ten import frame_strip

COLUMNS = (-2.80, -2.00, -1.20, -.40, .40, 1.20, 2.00, 2.80)
ROWS = 5
TOP = FIRST + (ROWS-1)*PITCH
# Each half is a Twenty, 3.2 m wide; its middle is 1.6 m from Forty's middle.
HALF = 1.60


def forty_numeral(z, ink):
    # A four: the bar from the right, the diagonal up to the top, and the upright down.
    stroke("Numberling four", [(-.020, -.032, z-.060), (-.195, -.032, z-.060), (-.070, -.032, z+.175),
                               (-.070, -.032, z-.175)], .030, ink)
    ring = [(.105+.075*cos(radians(a)), -.032, z+.165*sin(radians(a))) for a in range(0, 361, 9)]
    stroke("Numberling zero", ring, .030, ink)


def moved(dx, make):
    """Run a shared helper, then slide what it added along X."""
    before = set(bpy.context.scene.objects)
    make()
    for o in set(bpy.context.scene.objects)-before:
        o.location.x += dx


def build():
    name = "Forty"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    green = material(name+" green frame", "3DAA45", .42, .26)
    skin = material(name+" limbs", "2B7E34", .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for c, x in enumerate(COLUMNS):
            o = body_cell(FIRST+PITCH*r, cell)
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # A green frame inside every cell's front face: Ten's frames in the Forties' colour.
    for r in range(ROWS):
        for x in COLUMNS:
            z = FIRST+PITCH*r
            for dz in (-.355, .355):
                frame_strip(x, z+dz, .74, .05, green)
            for dx in (-.355, .355):
                frame_strip(x+dx, z, .05, .66, green)
    for side in (-1, 1):
        socket(name, side*.40, TOP-.01, .224, .236, .46, green, white, ink, False)
        # A foot under the middle of each half, and an arm at each outer edge.
        moved(side*(HALF-.43), lambda: sole(side, skin, False, None))
        arm("Ready elbow", [(side*(HALF+1.54), .01, 2.96, .074), (side*(HALF+1.70), 0, 2.86, .088),
            (side*(HALF+1.80), -.03, 2.70, .102), (side*(HALF+1.78), -.08, 2.54, .110),
            (side*(HALF+1.71), -.13, 2.50, .084), (side*(HALF+1.66), -.135, 2.53, .02)], skin)
    smile(TOP-PITCH+.27, .32, green, cavity, white)
    forty_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastForty_Doors01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "forty", 1.55, 9.4, 4.0)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
