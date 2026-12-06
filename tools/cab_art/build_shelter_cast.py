"""Grounded original CAB letter performances. Blender metres, +Z up and −Y forward."""
from pathlib import Path
import math,sys
import bpy
from mathutils import Vector
from mathutils.geometry import tessellate_polygon
repo=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(repo/'unreal/LoreCoast/SourceArt/Characters'))
from build_one import material
from build_two import stroke

out=repo/'unreal/LoreCoast/SourceArt/Cab'
def contour(name,loops,finish,depth=.075,radius=.011):
    # Cubic outline extrusion retains physical counters through the entire solid.
    curve=bpy.data.curves.new(name,'CURVE');curve.dimensions='2D';curve.fill_mode='BOTH'
    curve.resolution_u=10;curve.extrude=depth/2;curve.bevel_depth=radius;curve.bevel_resolution=3
    for contour in loops:
        spline=curve.splines.new('BEZIER');spline.bezier_points.add(len(contour)-1);spline.use_cyclic_u=True
        for bp,p in zip(spline.bezier_points,contour):
            bp.co=(p[0],p[1],0)
            kind='VECTOR' if len(p)>2 else 'AUTO'
            bp.handle_left_type=bp.handle_right_type=kind
    obj=bpy.data.objects.new(name,curve);bpy.context.collection.objects.link(obj)
    obj.rotation_euler.x=math.pi/2;curve.materials.append(finish)
    bpy.context.view_layer.objects.active=obj;obj.select_set(True);bpy.ops.object.convert(target='MESH');obj.select_set(False)
    return obj

def oval(name,p,size,finish,tilt=0):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=20,ring_count=12,location=p)
    o=bpy.context.object;o.name=name;o.scale=size;o.rotation_euler.y=tilt;o.data.materials.append(finish)
    for f in o.data.polygons:f.use_smooth=True
    o.select_set(False);return o

def eye(x,z,sx,sz,tilt,side,dim=False):
    oval('Sculpted eye surround',(x,-.049,z),(sx*1.18,.024,sz*1.18),shadow,tilt)
    oval('Cream eye',(x,-.066,z),(sx,.022,sz),ivory,tilt)
    oval('Pupil',(x+.007*side,-.086,z-.004),(sx*.42,.014,sz*.63),ink,tilt)
    oval('Catchlight',(x+.007*side-.006,-.101,z+.006),(.005,.0025,.004),ivory)
    if dim:
        # A low tilted upper lid changes the eye silhouette instead of floating above it.
        oval('Raised brow',(x-.003,-.089,z+.030),(sx*1.08,.021,sz*.31),block,tilt)

def C():
    contour('Arched upper and lower jaw',[[(-.115,.04),(-.225,.112),(-.27,.23),(-.25,.384),(-.157,.535),
        (-.02,.582),(.126,.553),(.235,.464),(.226,.405),(.157,.407),(.082,.445),(-.014,.449),
        (-.097,.388),(-.123,.284),(-.092,.187),(-.02,.145),(.082,.145),(.171,.205),(.215,.213),
        (.239,.179),(.192,.100),(.088,.047),(-.018,.024)]],block)
    # Front lip shadows stop at the hinge; three enamel teeth actually occupy the empty counter.
    stroke('Mouth crease',[(-.072,-.049,.395),(.015,-.050,.434),(.125,-.050,.422),(.200,-.047,.419)],.008,shadow)
    for x,z in ((.063,.437),(.126,.426),(.184,.422)):
        contour('Inset tooth',[[(x-.021,z,0),(x+.017,z+.002,0),(x+.013,z-.038),(x-.010,z-.049),(x-.019,z-.031)]],ivory,.033,.003)
    eye(-.102,.481,.051,.055,-.20,1);eye(.012,.510,.054,.055,-.08,1)
    for x,z in ((-.19,.333),(-.21,.306),(-.17,.286)):
        oval('Warm freckle',(x,-.058,z),(.008,.003,.007),shadow)

def A():
    outline=[(-.232,.030,0),(-.102,.015,0),(-.047,.166,0),(.084,.161,0),(.125,.016,0),(.245,.036,0),
             (.126,.438),(.061,.572),(-.038,.576),(-.105,.441),(-.173,.216)]
    hole=[(-.018,.304,0),(.045,.301,0),(.017,.424,0)]
    contour('Asymmetric red arch',[outline,hole],block,.10,.013)
    eye(-.082,.443,.047,.053,-.18,1);eye(.077,.432,.036,.049,.18,-1)
    stroke('Red brow',[(-.142,-.081,.477),(-.090,-.089,.496),(-.050,-.089,.487)],.009,shadow)
    stroke('Curved smile',[(-.060,-.068,.233),(-.011,-.074,.214),(.043,-.071,.229)],.010,shadow)
    for x in (-.187,.189):oval('Toe',(x,-.019,.032),(.078,.065,.031),block)

def B():
    outline=[(-.194,.048,0),(-.197,.555,0),(-.035,.562),(.099,.554),(.196,.469),(.201,.388),
             (.148,.311),(.129,.291,0),(.206,.231),(.227,.143),(.171,.061),(.025,.032),(-.094,.032)]
    upper=[(-.016,.366),(.054,.366),(.083,.405),(.057,.443),(-.019,.446,0)]
    lower=[(-.018,.155,0),(.055,.157),(.093,.19),(.071,.229),(-.021,.235,0)]
    contour('Two-lobed blue body',[outline,upper,lower],block,.10,.012)
    eye(-.095,.319,.058,.048,-.22,1,True);eye(.028,.306,.054,.043,.24,-1,True)
    stroke('Half smile',[(-.120,-.071,.199),(-.093,-.075,.184),(-.060,-.071,.188)],.007,shadow)
    for x in (-.139,.113):oval('Foot',(x,-.018,.031),(.077,.061,.030),block)

for letter,make,color,edge in [('C',C,'E4A935','9F652D'),('A',A,'D33836','842C32'),('B',B,'789CCB','354D78')]:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    block=material('CabLetter_'+letter,color,.39,.23);shadow=material('CabLetter_'+letter+'_crease',edge,.49,.21)
    ivory=material('CabLetter_ivory','FFF2D9',.31,.26);ink=material('CabLetter_eyes','232333',.24,.27)
    make();bpy.ops.object.select_all(action='SELECT');bpy.context.view_layer.objects.active=bpy.context.selected_objects[0]
    bpy.ops.object.join();obj=bpy.context.object;bpy.ops.object.origin_set(type='ORIGIN_CURSOR');bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
    obj.name=obj.data.name='SM_CoastShelter_'+letter
    bpy.ops.export_scene.gltf(filepath=str(out/(obj.name+'.glb')),export_format='GLB',use_selection=True,export_texcoords=False,export_tangents=False,export_animations=False)
