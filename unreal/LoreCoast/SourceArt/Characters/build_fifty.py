"""Author Fifty, ten columns of five, for the postcard on the moon deck. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_fifty.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Fifty is drawn as five Tens side by side in the Fifties' colour: fifty white
cells in ten columns of five, each with a cyan frame. The left five columns
leave as one Twenty-Five and the right five as the other, so the fifty 80 cm
cubes keep their own pivots. The frames, face, limbs and numeral are one
floor-pivot feature mesh that is hidden while the cells travel. This is a
first approximation for the game, not official art.
"""
import argparse
from math import radians, sin, cos
from pathlib import Path
import sys

import bpy

HERE = Path(__file__).resolve().parent
if not (HERE/"build_one.py").is_file():
    # Run from a staging folder: borrow the shared helpers without writing bytecode beside them.
    HERE = Path(__file__).resolve().parent
    sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE))
from build_one import material
from build_two import body_cell, stroke
from build_three import arm
from build_seven import reset_origin
from build_canopy_cast import FIRST, PITCH, socket, smile, sole
from build_nine import render_studio as nine_studio
from build_ten import frame_strip

COLUMNS = tuple(-3.60+.80*c for c in range(10))
ROWS = 5
TOP = FIRST + (ROWS-1)*PITCH
# Each half is a Twenty-Five, 4 m wide; its middle is 2 m from Fifty's middle.
HALF = 2.00


def moved(dx, make):
    """Run a shared helper, then slide what it added along X."""
    before = set(bpy.context.scene.objects)
    make()
    for o in set(bpy.context.scene.objects)-before:
        o.location.x += dx


def fifty_numeral(z, ink):
    # A five: a flag across the top, a short stem and a round belly.
    belly = [(-.105+.095*cos(radians(a)), -.032, z-.06+.095*sin(radians(a))) for a in range(140, -155, -15)]
    stroke("Numberling five", [(-.010, -.032, z+.175), (-.170, -.032, z+.175), (-.180, -.032, z+.01)]+belly, .030, ink)
    ring = [(.105+.075*cos(radians(a)), -.032, z+.165*sin(radians(a))) for a in range(0, 361, 9)]
    stroke("Numberling zero", ring, .030, ink)


def build():
    name = "Fifty"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    cyan = material(name+" cyan frame", "28ACCA", .42, .26)
    skin = material(name+" limbs", "1C7F9A", .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for x in COLUMNS:
            o = body_cell(FIRST+PITCH*r, cell)
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # A cyan frame inside every cell's front face: Ten's frames in the Fifties' colour.
    for r in range(ROWS):
        for x in COLUMNS:
            z = FIRST+PITCH*r
            for dz in (-.355, .355):
                frame_strip(x, z+dz, .74, .05, cyan)
            for dx in (-.355, .355):
                frame_strip(x+dx, z, .05, .66, cyan)
    for side in (-1, 1):
        socket(name, side*.40, TOP-.01, .224, .236, .46, cyan, white, ink, False)
        # A foot under the middle of each half, and an arm at each outer edge.
        moved(side*(HALF-.43), lambda: sole(side, skin, False, None))
        arm("Ready elbow", [(side*(HALF+1.94), .01, 2.96, .074), (side*(HALF+2.10), 0, 2.86, .088),
            (side*(HALF+2.20), -.03, 2.70, .102), (side*(HALF+2.18), -.08, 2.54, .110),
            (side*(HALF+2.11), -.13, 2.50, .084), (side*(HALF+2.06), -.135, 2.53, .02)], skin)
    smile(TOP-PITCH+.27, .32, cyan, cavity, white)
    fifty_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastFifty_Postcard01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "fifty", 1.55, 10.2, 4.0)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
