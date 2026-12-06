"""Author Thirty-Six, a six-by-six square, for the pavilion floor. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_thirtysix.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Thirty-Six is drawn as Thirty with Six on top: thirty white cells with yellow
frames, counted in rows from the floor, and six of Six's indigo cells along the
top row. The left three columns and the right three columns each leave as one
Eighteen, so the thirty-six 80 cm cubes keep their own pivots. The frames,
face, limbs and numeral are one floor-pivot feature mesh that is hidden while
the cells travel. This is a first approximation for the game, not official art.
"""
import argparse
from math import radians, sin, cos
from pathlib import Path
import sys

import bpy

HERE = Path(__file__).resolve().parent
# In a staging folder the shared helpers are the project's own SourceArt/Characters scripts.
for folder in (HERE, *(parent/"SourceArt"/"Characters" for parent in HERE.parents)):
    if (folder/"build_one.py").is_file():
        sys.path.insert(0, str(folder))
        break
from build_one import material
from build_two import body_cell, stroke
from build_three import arm
from build_seven import reset_origin
from build_canopy_cast import FIRST, PITCH, socket, smile, sole
from build_nine import render_studio as nine_studio
from build_ten import frame_strip

NAME = "ThirtySix"
COLUMNS = (-2.00, -1.20, -.40, .40, 1.20, 2.00)
ROWS = 6
TENS = 30
TOP = FIRST + (ROWS-1)*PITCH


def thirtysix_numeral(z, ink):
    # A three: two bowls that meet in the middle.
    upper = [(-.105+.075*cos(radians(a)), -.032, z+.0875+.0875*sin(radians(a))) for a in range(150, -91, -20)]
    lower = [(-.105+.080*cos(radians(a)), -.032, z-.0875+.0875*sin(radians(a))) for a in range(90, -151, -20)]
    stroke("Numberling three top", upper, .029, ink)
    stroke("Numberling three base", lower, .030, ink)
    # A six: a loop on the floor of the numeral and a tail that rises over it.
    loop = [(.105+.080*cos(radians(a)), -.032, z-.080+.092*sin(radians(a))) for a in range(0, 361, 9)]
    stroke("Numberling six loop", loop, .030, ink)
    stroke("Numberling six tail", [(.025, -.032, z-.080), (.032, -.032, z+.050), (.070, -.032, z+.150), (.150, -.032, z+.185)], .030, ink)


def build():
    cell = material(NAME+" enamel body", "F4F1EA", .40, .24)
    ones = material(NAME+" indigo sixes", "50319E", .43, .26)
    frame = material(NAME+" yellow frame", "E8B81C", .42, .26)
    skin = material(NAME+" limbs", "B88A0E", .47, .24)
    white = material(NAME+" eye ivory", "FFF9EE", .34, .32)
    ink = material(NAME+" eye ink", "16131B", .22)
    cavity = material(NAME+" smile depth", "3A1418", .56)
    num = material(NAME+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for x in COLUMNS:
            o = body_cell(FIRST+PITCH*r, ones if len(cells) >= TENS else cell)
            o.location.x = x
            o.name = o.data.name = NAME+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # A yellow frame inside each of the thirty white cells' front faces: Ten's frames in the Thirties' colour.
    for index in range(TENS):
        x, z = COLUMNS[index % len(COLUMNS)], FIRST+PITCH*(index//len(COLUMNS))
        for dz in (-.355, .355):
            frame_strip(x, z+dz, .74, .05, frame)
        for dx in (-.355, .355):
            frame_strip(x+dx, z, .05, .66, frame)
    for side in (-1, 1):
        # The eyes look out of the two middle cells of the indigo row; the feet stand under the second column in.
        socket(NAME, side*.50, TOP-.01, .272, .286, .46, frame, white, ink, False)
        before = list(bpy.context.scene.objects)
        sole(side, skin, False, None)
        for o in [o for o in bpy.context.scene.objects if o not in before]:
            o.location.x += side*.77
        arm("Ready elbow", [(side*2.34, .01, 3.76, .074), (side*2.50, 0, 3.66, .088),
            (side*2.60, -.03, 3.50, .102), (side*2.58, -.08, 3.34, .110),
            (side*2.51, -.13, 3.30, .084), (side*2.46, -.135, 3.33, .02)], skin)
    smile(TOP-PITCH+.27, .40, frame, cavity, white)
    thirtysix_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = NAME+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastThirtySix_Floor01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "thirtysix", 1.55, 9.8, 4.80)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
