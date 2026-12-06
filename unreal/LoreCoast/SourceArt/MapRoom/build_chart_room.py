"""Build the dockside chart archive and its movable viewfinder in centimetres."""
from pathlib import Path
from math import cos, sin, pi, radians
import bpy
from mathutils import Vector
from mathutils.geometry import tessellate_polygon

import sys

OUT = Path(__file__).resolve().parent
sys.path.insert(0, str(OUT.parent))
from coastal_prop_geometry import block, export, finish, lens, line, loop, pin, pos, surface
bpy.ops.wm.read_factory_settings(use_empty=True)
COLORS = {
    "Verdigris": (0.039,0.18,0.166,.45,.36), "Lacquer": (.021,.062,.066,.33,.18),
    "Satin_brass": (.59,.34,.12,.30,.74), "Aged_bronze": (.22,.12,.062,.48,.58),
    "Beech": (.37,.20,.105,.54,0), "Oiled_walnut": (.14,.064,.035,.49,0),
    "Shell": (.81,.70,.51,.61,.04), "Denim": (.021,.12,.30,.31,.18),
    "Viewer_blue": (.046,.54,.72,.23,.28), "Sea_glass": (.061,.32,.32,.22,.19),
    "Chalk": (.83,.80,.69,.58,0), "Pupil": (.012,.019,.027,.16,.05),
    "Warm_lamp": (1,.65,.27,.23,.1),
}
for name, (red, green, blue, roughness, metallic) in COLORS.items():
    material = surface(name, (red, green, blue), roughness, metallic)
    if name == "Warm_lamp":
        shader = material.node_tree.nodes.get("Principled BSDF")
        shader.inputs["Emission Color"].default_value = (1, .57, .20, 1)
        shader.inputs["Emission Strength"].default_value = 1.6

# Waterline chart archive. Oak floor seams and glazed green ceiling ribs lead to
# the screen. The left/right bays contain shallow drawers for individual charts.
block("Floor",(0,-48,-6),(661,558,12),"Oiled_walnut",1)
for i in range(21):
    x=(i-10)*31
    block("Deck plank",(x,-45,-.7),(30.4,546,1.5),"Beech" if i%4 else "Oiled_walnut",.35)
block("Rear plaster",(0,217,151),(656,8,304),"Shell",1)
for side in (-1,1):
    block("Side plaster",(side*328,-42,150),(8,525,304),"Shell")
    for y in (-194,-55,86,206):
        block("Side pilaster",(side*318,y,146),(16,13,294),"Verdigris",1.2)
        block("Column shoe",(side*317,y,13),(20,20,26),"Lacquer")
    for h in (19,272,286):
        block("Side moulding",(side*319,-42,h),(13,526,4),"Aged_bronze")
    x=side*217
    block("Chart case",(x,160,64),(116,68,128),"Oiled_walnut",2.8)
    block("Case cap",(x,159,130),(122,72,6),"Beech",2)
    for row in range(6):
        z=17+19*row
        block("Chart drawer",(x,124,z),(105,4,16),"Beech",1)
        block("Index holder",(x,121.2,z),(19,1.5,7),"Satin_brass",.6)
        block("Ivory ticket",(x,120.3,z),(14.6,.45,4.4),"Chalk",.15)
        for k in (-1,1):
            line("Bent drawer pull",[(x+k*34-5,122,z),(x+k*34-4,118,z-2),
                (x+k*34+4,118,z-2),(x+k*34+5,122,z)],.65,"Aged_bronze",True)
    block("Bathymetric chart frame",(x,210,205),(126,5,128),"Beech")
    block("Bathymetric chart",(x,206.6,205),(120,.8,122),"Lacquer")
    for k in range(10):
        pts=[]
        for t in range(19):
            z=-52+t*5.8
            xx=-46+k*8 + 9*cos(.074*z+.17*k)+4*sin(.13*z-.32*k)
            pts.append((x+xx,205.7,205+z))
        line("Sounding contour",pts,.28 if k%3 else .55,"Sea_glass" if k%3 else "Satin_brass",True)
for y in (-213,-85,63,203):
    pts=[(305*cos(i*pi/32),y,242+72*sin(i*pi/32)) for i in range(33)]
    line("Cambered ceiling rib",pts,4.2,"Verdigris")
    line("Rib bead",[(x,yy-4,z-1.6) for x,yy,z in pts],.64,"Satin_brass")
block("Vault fascia",(0,212,291),(648,13,23),"Verdigris",2)
# The projection cloth and moving blind are separate native components.
block("Projection alcove",(0,144,160),(271,21,178),"Verdigris",5)
block("Blackened screen reveal",(0,130,155),(226,8,134),"Lacquer",3.1)
for side in (-1,1):
    block("Brass guide",(side*105,121,156),(4,5,112),"Satin_brass",.85)
pin("Screen lintel",(-114,121,214),(114,121,214),4.3,"Satin_brass",32)
block("Console desk",(0,7,77),(300,146,10),"Beech",4.3)
block("Inlaid writing surface",(0,6,82),(276,126,1.5),"Verdigris",1.6)
for side in (-1,1):
    block("Writing desk trestle",(side*113,11,37),(12,105,75),"Oiled_walnut",2.4)
    block("Trestle foot",(side*113,10,6),(25,119,8),"Aged_bronze",2)
# Projector barrel points toward +Y with its source at Z=104. The three lens
# retaining rings and a hinged ventilator remain distinct in the scanner insert.
block("Projector pedestal",(0,-55,89),(34,24,14),"Lacquer",2.6)
pin("Optical tube",(0,-68,104),(0,-38,104),9.4,"Verdigris",40)
for y in (-64,-59,-43,-39):
    pin("Machined collar",(0,y-1,104),(0,y+1,104),10.1,"Satin_brass",40)
lens("Rear opal",(0,-68,104),7.7,1.3,7.7,"Sea_glass")
# Nautical dial flanking the behind-glass harbour map.
for side in (-1,1):
    x=side*144
    loop("Archive medallion",(x,125,191),9,9,"Satin_brass",1)
    for j in range(8):
        a=j*pi/4
        line("Tick",[(x+6*cos(a),124,191+6*sin(a)),(x+8*cos(a),124,191+8*sin(a))],.4,"Shell")
    line("Pointer",[(x-3,123,188),(x+4,123,197)],.7,"Shell")
export(OUT, "SM_CoastChartRoom")

# A separate instrument moves between three etched sockets. Its companion is
# the blue scanning numeral; the family and number-block crew remain separate.
outline=[(-10,0),(12,0),(12,4),(7,5),(7,31),(2,32),(-10,24),(-8,19),(-2,22),(-2,5),(-10,4)]
poly=[Vector((x,z,0)) for x,z in outline];tri=tessellate_polygon([poly]);n=len(poly)
verts=[pos((x,y,z)) for y in (-3.2,3.2) for x,z in outline]
faces=[tuple(t) for t in tri]+[tuple(n+i for i in reversed(t)) for t in tri]+[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)]
m=bpy.data.meshes.new("Numeral");m.from_pydata(verts,[],faces);m.update()
o=bpy.data.objects.new("Reader",m);bpy.context.collection.objects.link(o);finish(o,"Cobalt enamel numeral","Denim")
bpy.context.view_layer.objects.active=o;o.select_set(True)
bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.mesh.normals_make_consistent(inside=False);bpy.ops.object.mode_set(mode='OBJECT')
bev=o.modifiers.new("Enamel radius","BEVEL");bev.width=.007;bev.segments=4
o.modifiers.new("Finish normals","WEIGHTED_NORMAL")
for x in (-.2,4.):
    lens("Eye",(x,-3.35,23.7),1.7,.66,2.3,"Chalk");lens("Pupil",(x-.25,-3.95,23.5),.73,.32,1.30,"Pupil")
pin("Pivot ring",(9,0,22),(15,0,22),5.3,"Satin_brass",32)
# The two narrow retaining rails follow the same curve as the optical glass.
from mathutils.geometry import interpolate_bezier
guide = [(-8.1,-8.8),(-3,-11.7),(5.5,-12.2),(12.5,-9.1),(15,-3),(15,0)]
path = []
controls = [Vector(p) for p in guide]
for i in range(len(controls)-1):
    p0 = controls[max(i-1,0)]
    p1, p2 = controls[i:i+2]
    p3 = controls[min(i+2,len(controls)-1)]
    section = interpolate_bezier(p1, p1+(p2-p0)/6, p2-(p3-p1)/6, p2, 7)
    path.extend(section if i==0 else section[1:])
for z in (17,27):
    line("Sapphire retaining bead",[(v.x,v.y,z) for v in path],.42,"Viewer_blue")
for i in (0,len(path)-1):
    v=path[i]
    pin("Visor ferrule",(v.x,v.y,16.9),(v.x,v.y,27.1),.48,"Satin_brass",18)
export(OUT, "SM_CoastChartReader")

# Arc-length UVs keep the optical scan moving at constant speed across the glass.
dist=[0.]
for a,b in zip(path,path[1:]):
    dist.append(dist[-1]+(b-a).length)
vertices=[]
uvs=[]
faces=[]
for i,(point,arc) in enumerate(zip(path,dist)):
    for j in range(5):
        t=j/4
        vertices.append(pos((point.x,point.y-.48*sin(pi*t),17.1+9.8*t)))
        uvs.append((arc/dist[-1],t))
        if i and j:
            q=i*5+j;faces.append((q-6,q-1,q,q-5))
mesh=bpy.data.meshes.new("Curved sightglass")
mesh.from_pydata(vertices,[],faces);mesh.update()
layer=mesh.uv_layers.new(name="Optical sweep")
for poly in mesh.polygons:
    poly.use_smooth=True
    for idx in poly.loop_indices:
        layer.data[idx].uv=uvs[mesh.loops[idx].vertex_index]
glass=bpy.data.objects.new("Sightglass",mesh);bpy.context.collection.objects.link(glass)
finish(glass,"Curved sightglass","Sea_glass")
export(OUT, "SM_CoastScannerGlass")
