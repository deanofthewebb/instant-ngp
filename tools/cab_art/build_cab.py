"""Author the coastal CAB game mesh and render the same mesh for studio review.

blender -b -P tools/cab_art/build_cab.py -- /absolute/repo
All visible geometry, materials and lettering are created locally.
"""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

root = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
assets = root / "unreal/LoreCoast/SourceArt/Cab"
review = root / "docs/art-reviews/015-cab-to-the-map-room"
bpy.ops.wm.read_factory_settings(use_empty=True)
palette = {}

def finish(name, rgb, metal=0.0, rough=.38):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*rgb, 1)
    mat.use_nodes = True
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*rgb, 1)
    shader.inputs["Metallic"].default_value = metal
    shader.inputs["Roughness"].default_value = rough
    palette[name] = mat
    return mat

finish("Sunflower lacquer", (.99, .541, .022), .16, .27)
finish("Saffron edge", (.91, .265, .017), .22, .32)
finish("Deep lagoon", (.019, .102, .135), .22)
finish("Soft tyre", (.017, .023, .036), .03, .65)
finish("Ocean blue lids", (.115, .201, .61), .15, .29)
finish("Salt enamel", (.98, .903, .67), .15)
finish("Milk glass", (1, .976, .86), .07, .24)
finish("Lamp black", (.012, .019, .031), .12, .31)
finish("Coral A", (.91, .053, .044), .10)
finish("Signal red", (.78, .028, .016), .2, .25)
finish("Brass", (.72, .41, .104), .65, .27)
finish("Canvas case", (.214, .372, .344), 0, .68)

def set_obj(obj, name, mat):
    obj.name = name
    obj.data.materials.append(palette[mat])
    return obj

def box(name, pos, size, mat, bevel=.035, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=pos)
    obj = bpy.context.object
    obj.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if bevel:
        mod = obj.modifiers.new("Rolled edge", "BEVEL")
        mod.width = bevel
        mod.segments = 3
        bpy.ops.object.modifier_apply(modifier=mod.name)
        obj.modifiers.new("Body normals", "WEIGHTED_NORMAL")
    obj.rotation_euler = rot
    return set_obj(obj, name, mat)

def lens(name, pos, size, mat):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=12, location=pos)
    o = bpy.context.object
    o.scale = size
    for poly in o.data.polygons:
        poly.use_smooth = True
    return set_obj(o, name, mat)

def rod(name, start, end, radius, mat):
    a, b = Vector(start), Vector(end)
    axis = b - a
    bpy.ops.mesh.primitive_cylinder_add(vertices=24, radius=radius,
        depth=axis.length, location=(a+b)*.5)
    o = bpy.context.object
    o.rotation_euler = axis.to_track_quat("Z", "Y").to_euler()
    return set_obj(o, name, mat)

def wire(name, pts, radius, mat):
    cu = bpy.data.curves.new(name, "CURVE")
    cu.dimensions = "3D"
    cu.resolution_u = 8
    cu.bevel_depth = radius
    cu.bevel_resolution = 2
    spline = cu.splines.new("BEZIER")
    spline.bezier_points.add(len(pts)-1)
    for p, co in zip(spline.bezier_points, pts):
        p.co = co
        p.handle_left_type = p.handle_right_type = "AUTO"
    ob = bpy.data.objects.new(name, cu)
    bpy.context.collection.objects.link(ob)
    return set_obj(ob, name, mat)

def lettering(word, pos, size, mat, rot):
    cu = bpy.data.curves.new(word, "FONT")
    cu.body = word
    cu.align_x = "CENTER"
    cu.align_y = "CENTER"
    cu.size = size
    cu.extrude = .0018
    ob = bpy.data.objects.new(word, cu)
    bpy.context.collection.objects.link(ob)
    ob.location = pos
    ob.rotation_euler = rot
    return set_obj(ob, word, mat)

# The pivot is intentionally aft of the mid-point. The engine can infer
# the forward direction after Interchange's axis conversion from the bounds.
d = math.radians
box("Running boards", (.49,0,.35), (3.10,1.47,.30), "Deep lagoon", .13)
box("Belt body", (.49,0,.57), (3.22,1.51,.51), "Sunflower lacquer", .17)
box("Rounded bonnet", (1.61,0,.78), (1.03,1.43,.39), "Sunflower lacquer", .15)
box("Passenger deck", (.35,0,.826), (1.60,1.33,.12), "Saffron edge")
box("Rear luggage shelf", (-.72,0,.82), (.64,1.35,.19), "Sunflower lacquer", .065)
for side in [-1, 1]:
    y = side*.75
    box("Side panel", (.40,y,.80), (1.66,.082,.32), "Sunflower lacquer", .039)
    box("Body coachline", (.45,side*.802,.82), (2.77,.014,.038), "Salt enamel", .006)
    for i in range(10):
        # A single fine two-row taxi belt, with distinct alternating shapes.
        for j in range(2):
            if (i+j)%2 == 0:
                box("Taxi check", (-.38+i*.15,side*.802,.701+j*.051),(.144,.012,.048),"Deep lagoon",.003)
    for x in [-.45,1.43]:
        rod("Touring tyre", (x,side*.61,.345),(x,side*.822,.345),.337,"Soft tyre")
        rod("Violet-blue wheel lid", (x,side*.821,.345),(x,side*.854,.345),.22,"Ocean blue lids")
        rod("Hubcap", (x,side*.853,.345),(x,side*.869,.345),.12,"Salt enamel")
        rod("Hub button", (x,side*.869,.345),(x,side*.883,.345),.055,"Brass")
    rod("Back canopy stanchion", (-.53,y*.9,.89),(-.49,y*.87,1.58),.036,"Deep lagoon")
    rod("Windshield frame", (1.12,y*.87,.90),(.88,y*.87,1.57),.036,"Salt enamel")
    lens("Wing mirror", (.94,side*.816,1.08),(.084,.105,.058),"Sunflower lacquer")
    y = .45*side
    lens("Raised headlamp surround", (2.016,y,.857),(.122,.216,.224),"Saffron edge")
    lens("Watchful headlamp", (2.087,y,.868),(.085,.176,.168),"Milk glass")
    lens("Eye", (2.154,y-.018,.877),(.035,.074,.101),"Lamp black")
    lens("Glint", (2.180,y-.036,.916),(.011,.022,.024),"Milk glass")
    box("Tail lamp", (-1.083,side*.53,.647),(.078,.245,.105),"Signal red",.026)
box("Roof", (.18,0,1.596),(1.89,1.54,.136),"Sunflower lacquer",.066)
for s in [-1,1]:
    box("Skylight panel", (.19,s*.27,1.664),(.68,.44,.012),"Deep lagoon",.015)
box("Taxi flag",(.25,0,1.752),(.156,.53,.178),"Salt enamel",.04)
lettering("CAB",(.331,0,1.753),.130,"Deep lagoon",(d(90),0,d(90)))
box("Fender brightwork",(2.079,0,.474),(.148,1.46,.103),"Salt enamel",.048)
wire("Bonnet smile",[(2.095,-.33,.646),(2.107,0,.595),(2.095,.33,.646)],.023,"Deep lagoon")
box("Rear bumper",(-1.105,0,.46),(.124,1.45,.09),"Salt enamel",.039)
box("Number plate",(-1.105,0,.638),(.027,.40,.145),"Deep lagoon",.016)
lettering("COAST",(-1.124,0,.643),.095,"Milk glass",(d(90),0,d(-90)))
for y in [-.33,.33]:
    box("Seat cushion",(.26,y,.929),(.56,.55,.15),"Deep lagoon",.07)
    box("Seat back",(.00,y,1.07),(.12,.56,.38),"Deep lagoon",.048)
# A's asymmetrical red silhouette has an open counter and two expressive eyes.
ay=-.24
rod("A long leg",(.37,ay-.215,.970),(.41,ay+.025,1.473),.077,"Coral A")
rod("A short leg",(.41,ay+.025,1.473),(.36,ay+.189,.989),.100,"Coral A")
rod("A crossbar",(.385,ay-.124,1.15),(.385,ay+.144,1.15),.054,"Coral A")
for y,z in [(ay-.043,1.326),(ay+.093,1.30)]:
    lens("A eye",(.463,y,z),(.047,.068,.06),"Milk glass")
    lens("A pupil",(.50,y-.006,z),(.024,.034,.037),"Lamp black")
rod("Steering column",(.76,ay,1.03),(.68,ay,1.16),.023,"Lamp black")
wire("Steering rim",[(.68,ay+.106*math.cos(i*math.pi/4),1.16+.10*math.sin(i*math.pi/4)) for i in range(9)],.018,"Deep lagoon")
box("Padded paper case",(-.713,.02,1.008),(.51,.88,.223),"Canvas case",.067)
for y in [-.26,.28]:
    box("Case strap",(-.713,y,1.125),(.48,.046,.018),"Salt enamel",.008)
    box("Brass buckle",(-.973,y,1.034),(.026,.073,.073),"Brass",.008)
# One joined static mesh keeps material assignment and pivot deterministic.
bpy.ops.object.select_all(action="SELECT")
bpy.context.view_layer.objects.active = next(iter(bpy.context.scene.objects))
bpy.ops.object.convert(target="MESH")
bpy.ops.object.join()
cab = bpy.context.object
cab.name = cab.data.name = "SM_CoastCab"
bpy.context.scene.cursor.location=(0,0,0)
bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
assets.mkdir(parents=True, exist_ok=True)
bpy.ops.export_scene.gltf(filepath=str(assets/"SM_CoastCab.glb"), use_selection=True, export_format="GLB",export_animations=False)
# Studio lighting for review. Only the cab above goes into the game file.
scene=bpy.context.scene
scene.render.engine="CYCLES"
scene.cycles.samples=32
scene.cycles.use_denoising=False
scene.render.resolution_x, scene.render.resolution_y=1120,735
scene.render.resolution_percentage=100
scene.view_settings.view_transform="AgX"
world=bpy.data.worlds.new("Coastal daylight")
scene.world=world
world.use_nodes=True
world.node_tree.nodes["Background"].inputs[0].default_value=(.52,.65,.78,1)
world.node_tree.nodes["Background"].inputs[1].default_value=.65
finish("Studio",(.23,.36,.37),0,.75)
box("Backdrop",(0,0,-.09),(200,200,.18),"Studio",0)
def point(obj, p):
    obj.rotation_euler=(Vector(p)-obj.location).to_track_quat("-Z","Y").to_euler()
def area(pos, watts, size, rgb):
    bpy.ops.object.light_add(type="AREA",location=pos); obj=bpy.context.object
    obj.data.energy=watts;obj.data.shape="DISK";obj.data.size=size;obj.data.color=rgb;point(obj,(.4,0,.6))
area((.3,-3.8,6.2),730,5,(1,.84,.69))
area((-3,3,4),900,4,(.78,.90,1))
area((4,2,3),310,3,(1,.85,.68))
bpy.ops.object.camera_add()
cam=bpy.context.object
scene.camera=cam
cam.data.type="ORTHO";cam.data.ortho_scale=4.25
review.mkdir(parents=True,exist_ok=True)
scene.render.image_settings.file_format="JPEG";scene.render.image_settings.quality=90
for name,pos in [("cab-front",(5.0,-5.9,3.15)),("cab-approach",(-5.5,-4.6,3.0))]:
    cam.location=pos;point(cam,(.51,0,.82));scene.render.filepath=str(review/(name+".jpg"));bpy.ops.render.render(write_still=True)
