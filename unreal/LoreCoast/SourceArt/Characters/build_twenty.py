"""Author Twenty, four columns of five, for the garden sound path. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_twenty.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Twenty is drawn as two Tens side by side: twenty white cells, each with an
apricot frame for the Twenties. The left two columns and the right two columns
each leave as one Ten, so the twenty 80 cm cubes keep their own pivots. The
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
sys.path.insert(0, str(HERE))
from build_one import material
from build_two import body_cell, stroke
from build_three import arm
from build_seven import reset_origin
from build_canopy_cast import FIRST, PITCH, socket, smile, sole
from build_nine import render_studio as nine_studio
from build_ten import frame_strip

COLUMNS = (-1.20, -.40, .40, 1.20)
ROWS = 5
TOP = FIRST + (ROWS-1)*PITCH


def twenty_numeral(z, ink):
    # A two: an arch over the top, a diagonal down to the left and a flat base.
    arch = [(-.105+.085*cos(radians(160-200*i/16)), -.032, z+.075+.085*sin(radians(160-200*i/16))) for i in range(17)]
    stroke("Numberling two", arch+[(-.19, -.032, z-.175), (-.02, -.032, z-.175)], .030, ink)
    ring = [(.105+.075*cos(radians(a)), -.032, z+.165*sin(radians(a))) for a in range(0, 361, 9)]
    stroke("Numberling zero", ring, .030, ink)


def build():
    name = "Twenty"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    red = material(name+" apricot frame", "F08A1E", .42, .26)
    skin = material(name+" limbs", "C8601C", .47, .24)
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
    # An apricot frame inside every cell's front face: Ten's frames in the Twenties' colour.
    for r in range(ROWS):
        for x in COLUMNS:
            z = FIRST+PITCH*r
            for dz in (-.355, .355):
                frame_strip(x, z+dz, .74, .05, red)
            for dx in (-.355, .355):
                frame_strip(x+dx, z, .05, .66, red)
    for side in (-1, 1):
        socket(name, side*.40, TOP-.01, .224, .236, .46, red, white, ink, False)
        sole(side, skin, False, None)
        arm("Ready elbow", [(side*1.54, .01, 2.96, .074), (side*1.70, 0, 2.86, .088),
            (side*1.80, -.03, 2.70, .102), (side*1.78, -.08, 2.54, .110),
            (side*1.71, -.13, 2.50, .084), (side*1.66, -.135, 2.53, .02)], skin)
    smile(TOP-PITCH+.27, .32, red, cavity, white)
    twenty_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastTwenty_Garden01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "twenty", 1.55, 8.4, 4.0)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
