"""Author Twelve, two columns of six, for the crane in the dry loading bay. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_twelve.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Twelve is drawn as Ten with Two on top: ten white cells with red frames and two
apricot cells for the ones. The lower three rows and the upper three rows each
leave as one Six, so the twelve 80 cm cubes keep their own pivots. The frames,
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
from build_ten import COLUMNS, frame_strip

ROWS = 6
TOP = FIRST + (ROWS-1)*PITCH


def twelve_numeral(z, ink):
    stroke("Numberling one", [(-.135, -.032, z+.135), (-.100, -.032, z+.175), (-.100, -.032, z-.175)], .030, ink)
    stroke("Numberling one base", [(-.145, -.032, z-.175), (-.055, -.032, z-.175)], .028, ink)
    # A two: an arch over the top, a diagonal down to the left and a flat base.
    angles = [radians(160-200*i/16) for i in range(17)]
    arch = [(.08+.085*cos(a), -.032, z+.075+.085*sin(a)) for a in angles]
    stroke("Numberling two", arch+[(-.005, -.032, z-.175), (.165, -.032, z-.175)], .030, ink)


def build():
    name = "Twelve"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    ones = material(name+" apricot ones", "FD9826", .42, .21)
    red = material(name+" red frame", "E0262B", .42, .26)
    skin = material(name+" limbs", "C81E25", .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for x in COLUMNS:
            o = body_cell(FIRST+PITCH*r, ones if len(cells) >= 10 else cell)
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # A red frame inside each of the ten white cells' front faces, as on Ten.
    for r in range(5):
        for x in COLUMNS:
            z = FIRST+PITCH*r
            for dz in (-.355, .355):
                frame_strip(x, z+dz, .74, .05, red)
            for dx in (-.355, .355):
                frame_strip(x+dx, z, .05, .66, red)
    for side in (-1, 1):
        socket(name, side*.33, TOP-.01, .224, .236, .46, red, white, ink, False)
        sole(side, skin, False, None)
        arm("Ready elbow", [(side*.74, .01, 3.76, .074), (side*.90, 0, 3.66, .088),
            (side*1.00, -.03, 3.50, .102), (side*.98, -.08, 3.34, .110),
            (side*.91, -.13, 3.30, .084), (side*.86, -.135, 3.33, .02)], skin)
    smile(TOP-PITCH+.27, .29, red, cavity, white)
    twelve_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastTwelve_Crane01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "twelve", 1.55, 9.4, 4.75)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
