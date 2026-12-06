"""Character and CPU studio for Seven. Blender metres, +Z up, -Y forward."""
import argparse
from math import cos, pi, radians, sin, sqrt
from pathlib import Path
import sys

import bpy
import bmesh
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from build_one import aim, ellipsoid_front, limb, material, ring_surface
from build_two import body_cell, stroke
from build_three import arm

SPECTRUM = (("Red", "EF2223"), ("Orange", "FF9619"), ("Yellow", "F6E91B"),
            ("Green", "4CCD15"), ("Blue", "5CCFEA"), ("Indigo", "7926D4"), ("Violet", "A760CB"))
THETA = [2*pi*i/64 for i in range(64)]
CELL = .8
BASE = .76


def signed_power(x, p):
    return (1 if x >= 0 else -1) * abs(x)**p


def eye(side, rim, white, pupil):
    x, z = .247*side, 5.785 - side*.007
    def loop(rx, rz, depth):
        return [(x+rx*signed_power(cos(a),.66),depth,z+rz*signed_power(sin(a),.70)) for a in THETA]
    ring_surface("Enamel eye socket", [loop(rx,rz,y) for rx,rz,y in
                 [(.214,.124,-.345),(.235,.145,-.395),(.241,.153,-.422),(.235,.147,-.452),
                  (.220,.132,-.473),(.204,.113,-.469)]],rim,cap_first=True)
    ring_surface("Porcelain eye", [loop(.205*s,.114*s,-.468-.023*sqrt(1-s*s))
                 for s in (1.,.94,.79,.61,.40,.18,.001)],white,cap_last=True)
    ellipsoid_front("Pupil",x-.013,z+.004,.054,.052,-.490,.012,pupil,32)
    ellipsoid_front("Catchlight",x-.027,z+.020,.009,.008,-.501,.002,white,20).name="Seven_Catchlight"


def mouth(rim, inside, white):
    # The high corners and long yellow lower lip follow the continuous aperture in profile.
    def loop(rx, top, bot, y):
        return [(rx*cos(a),y+.021*cos(a)**2,5.36+.067*cos(a)**2+(top if sin(a)>=0 else bot)*sin(a))
                for a in THETA]
    ring_surface("Golden lips", [loop(*s) for s in [
        (.214,.036,.112,-.394),(.236,.058,.143,-.413),(.237,.060,.148,-.429),
        (.230,.057,.140,-.455),(.200,.034,.107,-.474),(.185,.020,.095,-.468)]],rim)
    ring_surface("Smile opening",[loop(.187,.021,.097,-.466),loop(.005,.001,.002,-.459)],inside,cap_last=True)
    verts,faces=[],[]
    for i in range(41):
        t=2*i/40-1; x=.165*t; z=5.360+.067*(x/.186)**2+.016*sqrt(1-(x/.186)**2)
        y=-.469+.021*(x/.185)**2
        verts.extend([(x,y,z),(x,y-.001,z-.025*(1-t**4))])
        if i: faces.append((2*i-2,2*i-1,2*i+1,2*i))
    mesh=bpy.data.meshes.new("Tooth strip");mesh.from_pydata(verts,[],faces)
    obj=bpy.data.objects.new("Tooth strip",mesh);bpy.context.collection.objects.link(obj);mesh.materials.append(white)


def crest(i, paint):
    # Alternating low/high ribbons fan sideways. A broad enamel face and a narrow rounded edge
    # survive a quarter turn without making the crest into spikes or a row of round bristles.
    h=(.32,.465,.36,.48,.34,.46,.31)[i];root=(i-3)*.077; outer=(i-3)*.056
    rings=[]
    for t,w in ((0,.040),(.055,.057),(.22,.068),(.64,.076),(.92,.076),(.980,.071),(1.,.051)):
        x=root+outer*(t*.68+t*t*.32);z=5.939+h*t
        y=-.083+.040*(i-3)**2/9+.071*t*t
        tilt=(i-3)*.111
        rings.append([(x+w*signed_power(cos(a),.59)*cos(tilt),
                       y+.031*signed_power(sin(a),.72),z-w*signed_power(cos(a),.59)*sin(tilt)) for a in THETA[::4]])
    ring_surface("Crest ribbon",rings,paint,True,True)


def reset_origin(objects):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:obj.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    bpy.ops.object.join()
    obj=bpy.context.object
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    obj.select_set(False)
    return obj


def build():
    colors=[material("Seven_"+n,c,.44,.23) for n,c in SPECTRUM]
    rim=material("Seven_Sunshine", "E5BE16",.36,.25)
    white=material("Seven_Porcelain","FFF8EB",.32,.30)
    pupil=material("Seven_Iris","160F19",.22,.35)
    deep=material("Seven_Smile","2E1727",.53)
    limbs=material("Seven_Limbs","7626A0",.44,.23)
    ink=material("Seven_Numberling","211A24",.53)
    cells=[]
    for i,col in enumerate(colors):
        cell=body_cell(BASE+CELL*i,col)
        cell.name=cell.data.name=f"Seven_Cell{i+1:02}"
        cells.append(cell)
        crest(i,col)
    for side in (-1,1):
        eye(side,rim,white,pupil)
        limb("Planted sole",[(z,side*x,y,rx,ry) for z,x,y,rx,ry in [
            (0,.241,-.077,.036,.057),(.014,.242,-.079,.077,.098),(.063,.232,-.063,.092,.111),
            (.127,.220,-.038,.091,.095),(.21,.204,-.007,.080,.079),(.30,.187,.005,.070,.073),
            (.37,.175,.012,.062,.061)]],limbs)
    arm("Greeting sleeve",[(-.37,0,5.02,.065),(-.51,-.014,5.108,.074),(-.68,-.042,5.214,.083),
        (-.86,-.086,5.282,.093),(-.99,-.101,5.297,.106),(-1.071,-.111,5.287,.064),(-1.105,-.113,5.284,.009)],limbs)
    arm("Resting sleeve",[(.37,.01,5.03,.066),(.461,.008,4.874,.068),(.51,-.008,4.627,.076),
        (.592,-.042,4.413,.086),(.644,-.083,4.288,.101),(.652,-.101,4.227,.063),(.645,-.108,4.20,.008)],limbs)
    mouth(rim,deep,white)
    stroke("Numberling", [(-.083,-.048,6.91),(.074,-.048,6.909),(.098,-.048,6.897),
        (.067,-.049,6.824),(-.019,-.049,6.631),(-.061,-.048,6.533)],.032,ink)
    # Keep specular flecks with the gaze when all the face meshes are joined.
    feature_parts=[o for o in bpy.context.scene.objects if o.type=="MESH" and o not in cells]
    for obj in feature_parts:
        if obj.name.startswith(("Seven_Catchlight","Pupil")):
            obj.vertex_groups.new(name="RailGaze").add([v.index for v in obj.data.vertices],1.,"REPLACE")
    features=reset_origin(feature_parts)
    features.name=features.data.name="Seven_Features"
    features.shape_key_add(name="Basis")
    gaze=features.shape_key_add(name="FollowRail",from_mix=False)
    gaze.value=0.
    look=features.vertex_groups["RailGaze"].index
    for v in features.data.vertices:
        if any(g.group==look for g in v.groups): gaze.data[v.index].co+=Vector((.041,.003,-.030))
    gesture=features.shape_key_add(name="IndicateSeam",from_mix=False)
    gesture.value=0.
    for v in features.data.vertices:
        x,y,z=v.co
        if x < -.40 and 4.86<z<5.47:
            weight=min(1.,(-x-.4)/.65)
            gesture.data[v.index].co+=Vector((.125*weight,-.16*weight,-.445*weight**1.28))
    bpy.ops.object.select_all(action="SELECT")
    return cells,features


def studio(out, do_motion):
    scene=bpy.context.scene
    scene.render.engine="CYCLES";scene.cycles.device="CPU";scene.cycles.samples=12;scene.cycles.use_denoising=True
    scene.render.threads_mode="FIXED";scene.render.threads=2;scene.view_settings.view_transform="Khronos PBR Neutral"
    scene.view_settings.exposure=-.42
    scene.world=bpy.data.worlds.new("Coast daylight");scene.world.use_nodes=True
    bg=scene.world.node_tree.nodes.get("Background");bg.inputs["Color"].default_value=(.55,.67,.76,1);bg.inputs["Strength"].default_value=.35
    for xyz,power,size,kelvin in [((-4,-6,8),1120,5,(1,.91,.81)),((5,-4,5.8),530,5,(.77,.89,1)),
                                ((2,3,8.7),920,3.5,(.93,.94,1))]:
        bpy.ops.object.light_add(type="AREA",location=xyz);light=bpy.context.object
        light.data.energy=power;light.data.shape="DISK";light.data.size=size;light.data.color=kelvin;aim(light,(0,0,3.4))
    profile=[(-18.,-.007)]+[(4+4*sin(t*pi/48),-.007+4*(1-cos(t*pi/48))) for t in range(25)]+[(8,17)]
    mesh=bpy.data.meshes.new("Neutral cyclorama")
    mesh.from_pydata([(x,y,z) for y,z in profile for x in (-18.,18.)],[],
                     [(i,i+1,i+3,i+2) for i in range(0,2*len(profile)-2,2)])
    floor=bpy.data.objects.new("Studio sweep",mesh);bpy.context.collection.objects.link(floor)
    mesh.materials.append(material("Studio_slate","87999F",.94,.12))
    for face in mesh.polygons:face.use_smooth=True
    scene.render.image_settings.file_format="PNG";scene.render.resolution_percentage=100
    bpy.ops.object.camera_add();cam=bpy.context.object;cam.data.type="ORTHO";scene.camera=cam
    cells=[bpy.data.objects[f"Seven_Cell{i+1:02}"] for i in range(7)]
    feat=bpy.data.objects["Seven_Features"];keys=feat.data.shape_keys.key_blocks
    def shot(name,yaw,z,scope,x=0):
        a=radians(yaw);cam.location=(x+12*sin(a),-12*cos(a),z+.45);aim(cam,(x,0,z))
        floor.rotation_euler.z=a;cam.data.ortho_scale=scope;scene.render.filepath=str(out/(name+".png"));bpy.ops.render.render(write_still=True)
    out.mkdir(parents=True,exist_ok=True);scene.render.resolution_x=420;scene.render.resolution_y=660
    for name,yaw in (("front",0),("quarter",31),("profile",90)):shot(name,yaw,3.46,7.40)
    scene.render.resolution_x=560;scene.render.resolution_y=450;shot("expression",16,5.53,1.98,-.02)
    # Preserve a planted foot pair and keep Seven's gaze on the travelling pair after separation.
    # The numeral retires as soon as the single seven-cell assembly opens.
    keys["FollowRail"].value=1.;keys["IndicateSeam"].value=1.
    def partition(label,keep):
        graph=bpy.context.evaluated_depsgraph_get();bpy.context.view_layer.update()
        drawn=bpy.data.meshes.new_from_object(feat.evaluated_get(graph),depsgraph=graph)
        obj=bpy.data.objects.new(label,drawn);scene.collection.objects.link(obj)
        mesh=bmesh.new();mesh.from_mesh(obj.data)
        bmesh.ops.delete(mesh,geom=[v for v in mesh.verts if not keep(v.co.z)],context="VERTS")
        mesh.to_mesh(obj.data);mesh.free();obj.data.update();obj.select_set(False);obj.hide_render=True
        return obj
    sole=partition("Seven grounded soles",lambda z:z<.51)
    expression=partition("Seven follows the moving pair",lambda z:2.5<z<6.49)
    # Authentic returning character finishes appear when the same seven moving bodies have landed.
    originals={}
    for name in ("SM_CoastFive_Glove02","SM_CoastTwo_Study01"):
        bpy.ops.import_scene.gltf(filepath=str(HERE/(name+".glb")))
        originals[name]=list(bpy.context.selected_objects)
        for obj in originals[name]:obj.hide_render=True
    scene.render.resolution_x=460;scene.render.resolution_y=620
    folder=out/"motion";folder.mkdir(exist_ok=True)
    def smooth(t):
        t=max(0.,min(1.,t));return t*t*(3-2*t)
    for frame in (range(33) if do_motion else (0,13,23,32)):
        t=frame/32; gaze=smooth((t-.04)/.17); reach=smooth((t-.10)/.24)
        departure=smooth((t-.35)/.46);lower=smooth((t-.54)/.30)
        keys["FollowRail"].value=gaze;keys["IndicateSeam"].value=reach
        for i,obj in enumerate(cells):
            obj.hide_render=t>=.84
            obj.location.x=(0. if i<5 else 1.50*departure)
            obj.location.z=BASE+CELL*i+(-5*CELL*lower if i>=5 else 0.)
        parting=.35<=t<.84
        feat.hide_render=t>=.35
        sole.hide_render=expression.hide_render=not parting
        expression.location=(1.50*departure,0.,-5*CELL*lower)
        for n,os in originals.items():
            for obj in os:
                obj.location.x=0. if "Five" in n else 1.50
                obj.hide_render=t<.84
        if t>=.84:
            # In their actual source meshes Five and Two stand 2 cm and 6 cm higher, respectively.
            for obj in originals["SM_CoastFive_Glove02"]:obj.location.z=-.02*(1-smooth((t-.84)/.16))
            for obj in originals["SM_CoastTwo_Study01"]:obj.location.z=-.06*(1-smooth((t-.84)/.16))
        shot("motion/frame-%03d"%frame,15-7*departure,3.46,7.44,.61*departure)
    print("Verified exported seven-cell studio",out,flush=True)


def main():
    p=argparse.ArgumentParser();p.add_argument("glb",type=Path);p.add_argument("--render",type=Path);p.add_argument("--motion",action="store_true")
    args=p.parse_args(sys.argv[sys.argv.index("--")+1:]);bpy.ops.wm.read_factory_settings(use_empty=True);build()
    bpy.ops.export_scene.gltf(filepath=str(args.glb.resolve()),export_format="GLB",use_selection=True,
        export_texcoords=False,export_tangents=False,export_animations=False,export_morph=True)
    bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath=str(args.glb.resolve()))
    objs=[o for o in bpy.context.selected_objects if o.type=="MESH"]
    assert len(objs)==8 and len([o for o in objs if o.name.startswith("Seven_Cell")])==7
    for i in range(7):
        c=bpy.data.objects[f"Seven_Cell{i+1:02}"]
        assert abs(c.location.z-(BASE+CELL*i))<.0001 and max(abs(k-.8) for k in c.dimensions)<.0001
    assert min((o.matrix_world@v.co).z for o in objs for v in o.data.vertices)<.001
    if args.render:studio(args.render,args.motion)


if __name__=="__main__": main()
