"""Author Twenty-Five, five columns of five, for the story panel. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_twentyfive.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Twenty-Five is drawn as Twenty beside Five: four columns of white cells with
the Twenties' apricot frames and one column of Five's cyan. The four white
columns leave as Twenty and the cyan column as Five, so the twenty-five 80 cm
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

COLUMNS = (-1.60, -.80, 0., .80, 1.60)
ROWS = 5
TOP = FIRST + (ROWS-1)*PITCH


def twentyfive_numeral(z, ink):
    # A two: an arch over the top, a diagonal down to the left and a flat base.
    arch = [(-.115+.085*cos(radians(160-200*i/16)), -.032, z+.075+.085*sin(radians(160-200*i/16))) for i in range(17)]
    stroke("Numberling two", arch+[(-.20, -.032, z-.175), (-.03, -.032, z-.175)], .030, ink)
    # A five: a flag across the top, a short stem and a round belly.
    belly = [(.11+.095*cos(radians(a)), -.032, z-.06+.095*sin(radians(a))) for a in range(140, -155, -15)]
    stroke("Numberling five", [(.205, -.032, z+.175), (.045, -.032, z+.175), (.035, -.032, z+.01)]+belly, .030, ink)


def build():
    name = "TwentyFive"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    cyan = material(name+" cyan fives", "28ACCA", .50, .18)
    frame = material(name+" apricot frame", "F08A1E", .42, .26)
    skin = material(name+" limbs", "C8601C", .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for c, x in enumerate(COLUMNS):
            o = body_cell(FIRST+PITCH*r, cyan if c == 4 else cell)
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # An apricot frame inside each white cell's front face, as on Twenty; Five's column stays plain cyan.
    for r in range(ROWS):
        for x in COLUMNS[:4]:
            z = FIRST+PITCH*r
            for dz in (-.355, .355):
                frame_strip(x, z+dz, .74, .05, frame)
            for dx in (-.355, .355):
                frame_strip(x+dx, z, .05, .66, frame)
    for side in (-1, 1):
        socket(name, side*.42, TOP-.01, .224, .236, .46, frame, white, ink, False)
        sole(side, skin, False, None)
        arm("Ready elbow", [(side*1.94, .01, 2.96, .074), (side*2.10, 0, 2.86, .088),
            (side*2.20, -.03, 2.70, .102), (side*2.18, -.08, 2.54, .110),
            (side*2.11, -.13, 2.50, .084), (side*2.06, -.135, 2.53, .02)], skin)
    smile(TOP-PITCH+.27, .32, frame, cavity, white)
    twentyfive_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastTwentyFive_Panel01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "twentyfive", 1.55, 9.0, 4.0)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
