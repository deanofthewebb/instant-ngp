"""Author Thirty-Four and Seventeen for the inlet's two listening dishes. Blender metres, +Z up, -Y forward.

Run: Blender -b -P build_thirtyfour.py -- OUTPUT_DIR [--studio STUDIO_DIR] [--strips NOTES_DIR]
Thirty-Four is drawn as Thirty with Four on top: six columns, thirty white
cells with yellow frames in five full rows, and Four's four green cells in a
short sixth row. Seventeen is drawn as Ten with Seven on top: three columns,
ten white cells with red frames counted in rows from the floor, then Seven's
seven rainbow cells, the last two in a short sixth row. Each numeral stands in
the corner the short row leaves open. Thirty-Four's left and right halves each
leave as one Seventeen, so every 80 cm cube keeps its own pivot. The frames,
face, limbs and numeral of a character are one floor-pivot feature mesh that is
hidden while the cells travel. --strips joins each character's three studio
views into NOTES_DIR/<name>-studio.jpg with ffmpeg. These are first
approximations for the game, not official art.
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

FULL_ROWS = 5
TOP = FIRST + (FULL_ROWS-1)*PITCH          # the centre of the last full row, where the eyes sit
NOTCH = FIRST + FULL_ROWS*PITCH - .40 + .30   # the numeral's centre, standing on the last full row
DEPTH = -.34                               # the numeral stands at the front edge of the open corner


def one(x, z, ink):
    # A straight stem and a short flag, as two strokes so the corner stays sharp.
    stroke("Numberling one", [(x+.02, DEPTH, z+.165), (x+.02, DEPTH, z-.175)], .030, ink)
    stroke("Numberling one flag", [(x+.02, DEPTH, z+.165), (x-.055, DEPTH, z+.085)], .030, ink)


def seven(x, z, ink):
    stroke("Numberling seven top", [(x-.08, DEPTH, z+.165), (x+.08, DEPTH, z+.165)], .030, ink)
    stroke("Numberling seven", [(x+.08, DEPTH, z+.165), (x+.04, DEPTH, z+.04), (x-.01, DEPTH, z-.175)], .030, ink)


def three(x, z, ink):
    # Two bowls, one over the other, open to the left.
    upper = [(x-.005+.078*cos(radians(150-240*i/14)), DEPTH, z+.087+.078*sin(radians(150-240*i/14))) for i in range(15)]
    lower = [(x-.005+.088*cos(radians(90-240*i/14)), DEPTH, z-.087+.088*sin(radians(90-240*i/14))) for i in range(15)]
    stroke("Numberling three", upper+lower, .030, ink)


def four(x, z, ink):
    stroke("Numberling four arm", [(x+.035, DEPTH, z+.165), (x-.09, DEPTH, z-.055), (x+.09, DEPTH, z-.055)], .030, ink)
    stroke("Numberling four stem", [(x+.035, DEPTH, z+.165), (x+.035, DEPTH, z-.175)], .030, ink)


CAST = {
    "Seventeen": dict(file="SM_CoastSeventeen_Dishes01.glb", columns=(-.80, 0., .80), count=17, white=10, frame="E0262B",
                      limbs="A81C20", tops=None, eye=.42, digits=(one, seven), studio=("seventeen", 2.6, 6.2, 2.7)),
    "ThirtyFour": dict(file="SM_CoastThirtyFour_Dishes01.glb", columns=(-2.0, -1.2, -.40, .40, 1.2, 2.0), count=34, white=30,
                       frame="E8B81C", limbs="B8860F", tops="64D81D", eye=.40, digits=(three, four),
                       studio=("thirtyfour", 2.6, 6.6, 4.6)),
}


def build(name):
    spec = CAST[name]
    columns = spec["columns"]
    cell = material(name+" enamel body", "F4F1EA", .40, .24)
    if spec["tops"]:
        tops = [material(name+" four green", spec["tops"], .44, .23)]*(spec["count"]-spec["white"])
    else:
        tops = [material(name+" seven "+colour.lower(), code, .44, .23) for colour, code in SPECTRUM]
    frame = material(name+" frame", spec["frame"], .42, .26)
    skin = material(name+" limbs", spec["limbs"], .47, .24)
    white = material(name+" eye ivory", "FFF9EE", .34, .32)
    ink = material(name+" eye ink", "16131B", .22)
    cavity = material(name+" smile depth", "3A1418", .56)
    num = material(name+" numberling ink", "17151A", .51)
    cells = []
    for index in range(spec["count"]):
        x, z = columns[index % len(columns)], FIRST+PITCH*(index//len(columns))
        o = body_cell(z, cell if index < spec["white"] else tops[index-spec["white"]])
        o.location.x = x
        o.name = o.data.name = name+f"_Cell{index+1:02}"
        cells.append(o)
        if index < spec["white"]:
            # A frame in the decade's colour inside each white cell's front face, as on Ten and Twenty.
            for dz in (-.355, .355):
                frame_strip(x, z+dz, .74, .05, frame)
            for dx in (-.355, .355):
                frame_strip(x+dx, z, .05, .66, frame)
    half = -columns[0]+.40
    lift = TOP-4.76
    for side in (-1, 1):
        socket(name, side*spec["eye"], TOP-.01, .224, .236, .46, frame, white, ink, False)
        sole(side, skin, False, None)
        reach = half-1.20
        arm("Ready elbow", [(side*(1.14+reach), .01, 3.76+lift, .074), (side*(1.30+reach), 0, 3.66+lift, .088),
            (side*(1.40+reach), -.03, 3.50+lift, .102), (side*(1.38+reach), -.08, 3.34+lift, .110),
            (side*(1.31+reach), -.13, 3.30+lift, .084), (side*(1.26+reach), -.135, 3.33+lift, .02)], skin)
    smile(TOP-PITCH+.27, .32, frame, cavity, white)
    # The numeral stands in the open corner beside the short top row: over the last one or two columns.
    filled = spec["count"] % len(columns)
    corner = (columns[filled]+columns[-1])/2
    spec["digits"][0](corner-.115, NOTCH, num)
    spec["digits"][1](corner+.115, NOTCH, num)
    feats = reset_origin([o for o in bpy.context.scene.objects if o.type == "MESH" and o not in cells])
    feats.name = feats.data.name = name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def render_studio(src, directory, prefix, centre, scale, face_size):
    # Reimport the export before photographing it.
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
    for tag, deg, size, cen in [("front", 0, scale, centre), ("quarter", 28, scale, centre), ("face", 12, face_size, TOP-.05)]:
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
    p.add_argument("--strips", type=Path)
    args = p.parse_args(sys.argv[sys.argv.index("--")+1:]); args.directory.mkdir(exist_ok=True, parents=True)
    for name, spec in CAST.items():
        bpy.ops.wm.read_factory_settings(use_empty=True); build(name)
        src = (args.directory/spec["file"]).resolve()
        bpy.ops.export_scene.gltf(filepath=str(src), export_format="GLB", use_selection=True,
                                  export_texcoords=False, export_tangents=False, export_animations=False)
        if args.studio:
            args.studio.mkdir(parents=True, exist_ok=True)
            prefix, centre, scale, face_size = spec["studio"]
            render_studio(src, args.studio.resolve(), prefix, centre, scale, face_size)
            if args.strips:
                join_strip(args.studio.resolve(), prefix, args.strips.resolve()/(prefix+"-studio.jpg"))
        print("Authored", src, flush=True)


if __name__ == "__main__":
    main()
