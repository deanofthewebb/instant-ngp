"""Author Twenty-One, Twenty with One on top, for the garden overlook. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_twentyone.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Twenty-One is drawn as Twenty with One standing on its corner: twenty white
cells with apricot frames in four columns of five, and one of One's red cells
above the first column. The twenty leave as Twenty and the last cell as One, so
the twenty-one 80 cm cubes keep their own pivots. The frames, face, limbs and
numeral are one floor-pivot feature mesh that is hidden while the cells travel.
This is a first approximation for the game, not official art.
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


def twentyone_numeral(z, ink):
    # A two: an arch over the top, a diagonal down to the left and a flat base.
    arch = [(-.075+.085*cos(radians(160-200*i/16)), -.032, z+.075+.085*sin(radians(160-200*i/16))) for i in range(17)]
    stroke("Numberling two", arch+[(-.16, -.032, z-.175), (.01, -.032, z-.175)], .030, ink)
    stroke("Numberling one", [(.105, -.032, z+.135), (.140, -.032, z+.175), (.140, -.032, z-.175)], .030, ink)
    stroke("Numberling one base", [(.095, -.032, z-.175), (.185, -.032, z-.175)], .028, ink)


def build():
    name = "TwentyOne"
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
    # One's red cell stands on the first column, one step above the twenty.
    one = body_cell(FIRST+PITCH*ROWS, material(name+" one red", "C50812", .39, .20))
    one.location.x = COLUMNS[0]
    one.name = one.data.name = name+f"_Cell{len(cells)+1:02}"
    cells.append(one)
    # An apricot frame inside each of the twenty white cells' front faces.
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
    twentyone_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastTwentyOne_Overlook01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "twentyone", 1.55, 9.2, 4.0)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
