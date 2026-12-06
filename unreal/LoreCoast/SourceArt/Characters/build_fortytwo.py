"""Author Forty-Two, seven columns of six, for the festival-cart depot. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_fortytwo.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Forty-Two is drawn as forty and two, row by row from the floor: forty white
cells, each with a green frame for the Forties, and then two apricot cells for
the ones, which end the top row. When Forty-Two splits into two Twenty-Ones the
cells regroup, so the forty-two 80 cm cubes keep their own pivots. The frames,
face, limbs and numeral are one floor-pivot feature mesh that is hidden while
the cells travel. This is a first approximation for the game, not official
art.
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

COLUMNS = (-2.40, -1.60, -.80, 0., .80, 1.60, 2.40)
ROWS = 6
TENS = 40
TOP = FIRST + (ROWS-1)*PITCH
# The feet stand this far from the middle, and the arms hang this much further out than Twenty's.
STANCE = 1.20


def fortytwo_numeral(z, ink):
    # A four: the bar from the right, the diagonal up to the top, and the upright down.
    stroke("Numberling four", [(-.020, -.032, z-.060), (-.195, -.032, z-.060), (-.070, -.032, z+.175),
                               (-.070, -.032, z-.175)], .030, ink)
    # A two: an arch over the top, a diagonal down to the left and a flat base.
    arch = [(.105+.085*cos(radians(160-200*i/16)), -.032, z+.075+.085*sin(radians(160-200*i/16))) for i in range(17)]
    stroke("Numberling two", arch+[(.02, -.032, z-.175), (.19, -.032, z-.175)], .030, ink)


def moved(dx, make):
    """Run a shared helper, then slide what it added along X."""
    before = set(bpy.context.scene.objects)
    make()
    for o in set(bpy.context.scene.objects)-before:
        o.location.x += dx


def build():
    name = "FortyTwo"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    ones = material(name+" apricot ones", "FD9826", .42, .21)
    green = material(name+" green frame", "3DAA45", .42, .26)
    skin = material(name+" limbs", "2B7E34", .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for c, x in enumerate(COLUMNS):
            # Forty white cells, then the two ones in Two's apricot.
            o = body_cell(FIRST+PITCH*r, cell if len(cells) < TENS else ones)
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # A green frame inside each of the forty white cells' front faces.
    for index in range(TENS):
        x, z = COLUMNS[index % len(COLUMNS)], FIRST+PITCH*(index//len(COLUMNS))
        for dz in (-.355, .355):
            frame_strip(x, z+dz, .74, .05, green)
        for dx in (-.355, .355):
            frame_strip(x+dx, z, .05, .66, green)
    for side in (-1, 1):
        socket(name, side*.42, TOP-.01, .224, .236, .46, green, white, ink, False)
        moved(side*(STANCE-.43), lambda: sole(side, skin, False, None))
        arm("Ready elbow", [(side*(STANCE+1.54), .01, 2.96, .074), (side*(STANCE+1.70), 0, 2.86, .088),
            (side*(STANCE+1.80), -.03, 2.70, .102), (side*(STANCE+1.78), -.08, 2.54, .110),
            (side*(STANCE+1.71), -.13, 2.50, .084), (side*(STANCE+1.66), -.135, 2.53, .02)], skin)
    smile(TOP-PITCH+.27, .32, green, cavity, white)
    fortytwo_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastFortyTwo_Routes01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "fortytwo", 1.55, 9.8, 4.8)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
