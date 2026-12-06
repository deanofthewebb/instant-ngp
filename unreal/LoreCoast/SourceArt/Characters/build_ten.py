"""Author Ten, two columns of five, for the duet corner. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_ten.py -- OUTPUT_DIR [--studio STUDIO_DIR]
Each column of five leaves as one Five, so the ten 80 cm cubes keep their own
pivots. White cells carry red frames; the frames, face, limbs and numeral are
one floor-pivot feature mesh that is hidden while the cells travel.
"""
import argparse
from math import pi, radians, sin, cos
from pathlib import Path
import sys

import bpy

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from build_one import aim, material
from build_two import body_cell, stroke
from build_three import arm
from build_seven import reset_origin
from build_canopy_cast import FIRST, PITCH, socket, smile, sole
from build_nine import render_studio as nine_studio

COLUMNS = (-.40, .40)
TOP = FIRST + 4*PITCH


def frame_strip(x, z, w, h, mat):
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, -.408, z))
    o = bpy.context.object
    o.dimensions = (w, .02, h)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    o.data.materials.append(mat)


def ten_numeral(z, ink):
    stroke("Numberling one", [(-.105, -.032, z+.135), (-.070, -.032, z+.175), (-.070, -.032, z-.175)], .030, ink)
    stroke("Numberling one base", [(-.115, -.032, z-.175), (-.025, -.032, z-.175)], .028, ink)
    ring = [(.075+.07*cos(2*pi*i/40), -.032, z+.16*sin(2*pi*i/40)) for i in range(41)]
    stroke("Numberling zero", ring, .030, ink)


def build():
    name = "Ten"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    red = material(name+" red frame", "E0262B", .42, .26)
    skin = material(name+" limbs", "C81E25", .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(5):
        for x in COLUMNS:
            o = body_cell(FIRST+PITCH*r, cell)
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{len(cells)+1:02}"
            cells.append(o)
    # A red frame inside each cell's front face, as on the toy blocks.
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
        arm("Ready elbow", [(side*.74, .01, 2.96, .074), (side*.90, 0, 2.86, .088),
            (side*1.00, -.03, 2.70, .102), (side*.98, -.08, 2.54, .110),
            (side*.91, -.13, 2.50, .084), (side*.86, -.135, 2.53, .02)], skin)
    smile(TOP-PITCH+.27, .29, red, cavity, white)
    ten_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastTen_Duet01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True); nine_studio(src, args.studio.resolve(), "ten", 3.3, 6.1, 4.1)
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
