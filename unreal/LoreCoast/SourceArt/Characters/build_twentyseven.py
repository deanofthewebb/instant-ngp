"""Author Twenty-Seven, three columns of nine, for the chart table's inlet model. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_twentyseven.py -- OUTPUT_DIR [--studio STUDIO_DIR] [--strip STRIP.jpg]
Twenty-Seven is drawn as Twenty with Seven on top: twenty white cells with
apricot frames, counted in rows from the floor, and Seven's seven rainbow cells
above them. The lower, middle and upper three rows each leave as one Nine, so
the twenty-seven 80 cm cubes keep their own pivots. The frames, face, limbs and
numeral are one floor-pivot feature mesh that is hidden while the cells travel.
--strip joins the three studio views into one picture with ffmpeg. This is a
first approximation for the game, not official art.
"""
import argparse
from math import radians, sin, cos
from pathlib import Path
import subprocess
import sys

import bpy

HERE = Path(__file__).resolve().parent
# The shared helpers live beside the other characters; a staged copy of this script finds them there.
SHARED = Path(__file__).resolve().parent
for folder in (SHARED, HERE):
    sys.path.insert(0, str(folder))
from build_one import aim, material
from build_two import body_cell, stroke
from build_three import arm
from build_seven import SPECTRUM, reset_origin
from build_canopy_cast import FIRST, PITCH, socket, smile, sole
from build_ten import frame_strip

COLUMNS = (-.80, 0., .80)
ROWS = 9
TOP = FIRST + (ROWS-1)*PITCH
WHITE = 20


def twentyseven_numeral(z, ink):
    # A two: an arch over the top, a diagonal down to the left and a flat base.
    arch = [(-.105+.085*cos(radians(160-200*i/16)), -.032, z+.075+.085*sin(radians(160-200*i/16))) for i in range(17)]
    stroke("Numberling two", arch+[(-.19, -.032, z-.175), (-.02, -.032, z-.175)], .030, ink)
    # A seven: a flat top and a long diagonal.
    stroke("Numberling seven top", [(.045, -.032, z+.165), (.205, -.032, z+.165)], .030, ink)
    stroke("Numberling seven", [(.205, -.032, z+.165), (.165, -.032, z+.04), (.115, -.032, z-.175)], .030, ink)


def build():
    name = "TwentySeven"
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    rainbow = [material(name+" seven "+colour.lower(), code, .44, .23) for colour, code in SPECTRUM]
    frame = material(name+" apricot frame", "F08A1E", .42, .26)
    skin = material(name+" limbs", "C8601C", .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for r in range(ROWS):
        for x in COLUMNS:
            index = len(cells)
            o = body_cell(FIRST+PITCH*r, cell if index < WHITE else rainbow[index-WHITE])
            o.location.x = x
            o.name = o.data.name = name+f"_Cell{index+1:02}"
            cells.append(o)
    # An apricot frame inside each of the twenty white cells' front faces, as on Twenty.
    for index in range(WHITE):
        x, z = COLUMNS[index % 3], FIRST+PITCH*(index//3)
        for dz in (-.355, .355):
            frame_strip(x, z+dz, .74, .05, frame)
        for dx in (-.355, .355):
            frame_strip(x+dx, z, .05, .66, frame)
    lift = TOP-4.76
    for side in (-1, 1):
        socket(name, side*.42, TOP-.01, .224, .236, .46, frame, white, ink, False)
        sole(side, skin, False, None)
        arm("Ready elbow", [(side*1.14, .01, 3.76+lift, .074), (side*1.30, 0, 3.66+lift, .088),
            (side*1.40, -.03, 3.50+lift, .102), (side*1.38, -.08, 3.34+lift, .110),
            (side*1.31, -.13, 3.30+lift, .084), (side*1.26, -.135, 3.33+lift, .02)], skin)
    smile(TOP-PITCH+.27, .32, frame, cavity, white)
    twentyseven_numeral(TOP+.40+.30, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def render_studio(src, directory, prefix, centre, scale, face_z):
    # Reimport the export before photographing it. The camera and lights are centred on a tall figure.
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(src))
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"; scene.cycles.device = "CPU"; scene.cycles.samples = 10
    scene.cycles.use_denoising = True; scene.render.threads_mode = "FIXED"; scene.render.threads = 2
    scene.view_settings.view_transform = "Khronos PBR Neutral"; scene.view_settings.exposure = -.45
    scene.world = bpy.data.worlds.new("Soft studio daylight"); scene.world.use_nodes = True
    bg = scene.world.node_tree.nodes["Background"]
    bg.inputs[0].default_value = (.63, .71, .79, 1); bg.inputs[1].default_value = .44
    bpy.ops.mesh.primitive_plane_add(size=200)
    bpy.context.object.data.materials.append(material("Studio floor", "7E9198", .73))
    for xyz, joule, size, col in [((-5.5, -9.0, centre+6.5), 2500, 6, (1, .89, .80)),
                                  ((6.5, -7.0, centre+2.5), 1100, 6, (.78, .89, 1)),
                                  ((4.5, 6.0, centre+5.0), 2300, 5, (.95, .94, 1))]:
        bpy.ops.object.light_add(type="AREA", location=xyz); o = bpy.context.object
        o.data.energy = joule; o.data.shape = "DISK"; o.data.size = size; o.data.color = col; aim(o, (0, 0, centre))
    bpy.ops.object.camera_add(); camera = bpy.context.object; camera.data.type = "ORTHO"; scene.camera = camera
    camera.data.clip_end = 100
    for tag, deg, size, cen in [("front", 0, scale, centre), ("quarter", 28, scale, centre), ("face", 12, 2.1, face_z)]:
        a = radians(deg); camera.location = (12*sin(a), -12*cos(a), cen+.46); aim(camera, (0, 0, cen))
        camera.data.ortho_scale = size
        scene.render.resolution_x = 500; scene.render.resolution_y = 500 if tag != "face" else 420
        scene.render.resolution_percentage = 100
        scene.render.filepath = str(directory/(prefix+"-"+tag+".png")); bpy.ops.render.render(write_still=True)


def join_strip(directory, prefix, strip):
    # Front, three-quarter and face side by side, 500 pixels tall.
    views = [str(directory/(prefix+"-"+tag+".png")) for tag in ("front", "quarter", "face")]
    strip.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["ffmpeg", "-nostdin", "-loglevel", "error", "-y", "-i", views[0], "-i", views[1], "-i", views[2],
                    "-filter_complex", "[2:v]scale=-1:500[f];[0:v][1:v][f]hstack=inputs=3", "-q:v", "3", str(strip)], check=True)


def main():
    p = argparse.ArgumentParser(); p.add_argument("directory", type=Path); p.add_argument("--studio", type=Path)
    p.add_argument("--strip", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True); build()
    src = (args.directory/"SM_CoastTwentySeven_Model01.glb").resolve()
    bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                              export_texcoords=False, export_tangents=False, export_animations=False)
    if args.studio:
        args.studio.mkdir(parents=True, exist_ok=True)
        render_studio(src, args.studio.resolve(), "twentyseven", 4.05, 9.5, TOP+.08)
        if args.strip:
            join_strip(args.studio.resolve(), "twentyseven", args.strip.resolve())
    print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
