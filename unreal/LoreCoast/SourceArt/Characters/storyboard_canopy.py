"""Studio key poses for the two canopy rollers, made with the exported cast."""
from pathlib import Path
import sys,math,tempfile
import bmesh
import bpy
from mathutils import Vector
from math import radians
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from build_one import aim,material


def cube(name,position,size,color,bevel=.04):
    bpy.ops.mesh.primitive_cube_add(size=1,location=position);o=bpy.context.object;o.name=name
    o.dimensions=size;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);o.data.materials.append(color)
    if bevel:
        mod=o.modifiers.new('Rounded joinery','BEVEL');mod.width=bevel;mod.segments=3;bpy.ops.object.modifier_apply(modifier=mod.name)
    return o


def tube(name,a,b,r,mat):
    vec=Vector(b)-Vector(a);bpy.ops.mesh.primitive_cylinder_add(vertices=32,radius=r,depth=vec.length,location=(Vector(a)+Vector(b))*.5)
    o=bpy.context.object;o.name=name;o.rotation_euler=vec.to_track_quat('Z','Y').to_euler();o.data.materials.append(mat)
    return o


def cast(role):
    bpy.ops.object.select_all(action='DESELECT');bpy.ops.import_scene.gltf(filepath=str(HERE/f'SM_Coast{role}_Canopy01.glb'))
    return {o.name.split('.')[0]:o for o in bpy.context.selected_objects if o.type=='MESH'}


def partition_features(source,upper):
    obj=source.copy();obj.data=source.data.copy();bpy.context.collection.objects.link(obj)
    bm=bmesh.new();bm.from_mesh(obj.data);remaining=set(bm.verts);discard=[]
    while remaining:
        seed=remaining.pop();component=[seed];queue=[seed]
        while queue:
            v=queue.pop()
            for edge in v.link_edges:
                neighbor=edge.other_vert(v)
                if neighbor in remaining:
                    remaining.remove(neighbor);queue.append(neighbor);component.append(neighbor)
        center=sum((obj.matrix_world@v.co).z for v in component)/len(component)
        if bool(center>=1.96)!=upper:discard.extend(component)
    bmesh.ops.delete(bm,geom=discard,context='VERTS')
    bm.to_mesh(obj.data);bm.free();return obj


def main(out):
    out.mkdir(parents=True,exist_ok=True);bpy.ops.wm.read_factory_settings(use_empty=True)
    e=cast('Eight');left=cast('Four');right=cast('Four')
    sys.path.insert(0,str(HERE.parents[1]/'Content/Python'))
    from coast_canopy_cast import canopy_parts
    data=(HERE/'SM_CoastFour_Canopy01.glb').read_bytes()
    encoded=next(buf for name,buf,_,_ in canopy_parts(data,'Four') if name.endswith('FeaturesLeft'))
    with tempfile.TemporaryDirectory(dir=out) as sub:
        package=Path(sub)/'SM_CoastFour_CanopyFeaturesLeft.glb';package.write_bytes(encoded)
        bpy.ops.import_scene.gltf(filepath=str(package));newpose=next(o for o in bpy.context.selected_objects if o.type=='MESH')
        bpy.data.objects.remove(right['Four_Features'],do_unlink=True);right['Four_Features']=newpose
    swatches={upper:partition_features(e['Eight_Features'],upper) for upper in [False,True]}
    scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=12
    scene.cycles.use_denoising=True;scene.render.threads_mode='FIXED';scene.render.threads=2
    scene.view_settings.view_transform='Khronos PBR Neutral';scene.view_settings.exposure=-.30
    scene.world=bpy.data.worlds.new('Marine daylight');scene.world.use_nodes=True
    scene.world.node_tree.nodes['Background'].inputs[0].default_value=(.67,.81,.85,1)
    scene.world.node_tree.nodes['Background'].inputs[1].default_value=.46
    walnut=material('Waxed pier board','795742',.69);brass=material('Roller brass','CBA466',.36)
    metal=material('Screen frame','335C61',.46);sail=material('Sand canvas','EAD9A9',.84)
    harbor=material('Harbor beyond screen','5797A4',.64);hull=material('Ferry paint','E6D4B0',.45)
    cube('Stage decking',(0,-.5,-.17),(18,9,.34),walnut)
    for n in range(-10,11):cube('Narrow deck seam',(n*.62,-.5,.001),(.014,8.8,.003),metal,0.)
    cube('Sea line',(0,6.0,.40),(24,1.8,.8),harbor)
    cube('Far ferry hull',(-2.35,5.3,1.13),(2.08,.50,.31),hull,.12)
    cube('Far ferry cabin',(-2.35,5.33,1.45),(1.22,.37,.43),hull,.08)
    for x in (-2.75,-2.48,-2.21,-1.94):cube('Ferry window',(x,5.12,1.48),(.17,.02,.14),metal,.017)
    for sign in (-1,1):
        x=2.04*sign;tube('Braced support',(x,1.05,.03),(x,1.05,3.57),.068,metal)
        cube('Bolted brass foot',(x,1.05,.06),(.40,.50,.12),brass)
        for z in (.66,1.44):tube('Tall roller collar',(x-.14,1.03,z),(x+.14,1.03,z),.097,brass)
        tube('Crank axle',(x-sign*.17,.10,1.10),(x-sign*.17,1.08,1.10),.055,brass)
        tube('Hand wheel crank',(x-sign*.17,.10,1.10),(x,.10,1.24),.048,metal)
        tube('Turned grip',(x,-.29,1.24),(x,.14,1.24),.061,brass)
    tube('Headline roller',(-2.22,1.05,3.59),(2.22,1.05,3.59),.12,brass)
    shade=cube('Folded canopy',(0,1.06,3.4),(4.17,.08,.38),sail,.035)
    rail=tube('Weighted hem',(-2.13,1.0,3.22),(2.13,1.0,3.22),.043,brass)
    for pos,pow,sz,col in [((-3,-6,7),1180,5,(1,.88,.72)),((4,-4,4),510,4,(.72,.86,1)),((2,4,7),610,4,(1,.91,.76))]:
        bpy.ops.object.light_add(type='AREA',location=pos);light=bpy.context.object;light.data.energy=pow;light.data.size=sz;light.data.color=col;aim(light,(0,0,1.75))
    bpy.ops.object.camera_add(location=(2,-12.2,4.5));cam=bpy.context.object;cam.data.type='ORTHO';cam.data.ortho_scale=9.15;scene.camera=cam;aim(cam,(0,.42,1.80))
    scene.render.resolution_x=720;scene.render.resolution_y=460;scene.render.resolution_percentage=100
    src={name:o.location.copy() for name,o in e.items()}
    for sign,f in [(-1,left),(1,right)]:
        for o in f.values():
            o.location.x+=sign*3.15;o.location.y-=.07
    for stage,phase in [('joined',0.),('split',.57),('rollers',1.)]:
        for n,o in e.items():
            o.hide_render=(phase==1) or (n.endswith('Features') and phase>0)
            if 'Cell' in n:
                idx=int(n[-2:])-1;side=-1 if idx<4 else 1
                off=Vector((side*3.15*phase,-.07*phase,(-1.60 if side>0 else 0.)*phase))
                o.location=src[n]+off
        for upper,o in swatches.items():
            o.hide_render=not (0<phase<1)
            if not o.hide_render:
                o.location=Vector(((1 if upper else -1)*3.15*phase,-.07*phase,(-1.60 if upper else 0.)*phase))
        for c in (left,right):
            for ob in c.values():ob.hide_render=(phase!=1)
        if phase==1:
            # Both hand rolls pay out a short windscreen. The printed harbor
            # reference and clear horizon remain above and below the hem.
            shade.dimensions=(4.17,.08,.93);shade.location.z=3.125;rail.location.z=2.652
        scene.render.filepath=str(out/(stage+'.png'));bpy.ops.render.render(write_still=True)


if __name__=='__main__':main(Path(sys.argv[-1]).resolve())

