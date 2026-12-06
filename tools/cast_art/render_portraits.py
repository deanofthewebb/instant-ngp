"""Render transparent, count-correct cast studies with Blender 4.3+.

blender -b --factory-startup -t 4 -P tools/cast_art/render_portraits.py -- --range 1-100

One/Two/Three/Five are freshly imported from pinned authored GLBs in Git. Other
figures are original procedural approximation studies, never extracted show art.
"""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
from designs import COMPOSITIONS, FIVE_SOURCE_REF, PALETTE, RAINBOW, SOURCE_REF, cell_color, describe, layout

MATERIALS = {}
MESHES = {}
FONT = None
AUTHORED = {1: "SM_CoastOne_Face03.glb", 2: "SM_CoastTwo_Study01.glb", 3: "SM_CoastThree_Study01.glb", 5: "SM_CoastFive_Study01.glb"}


def material(hex_color, roughness=.36, metallic=0):
    key = (hex_color, roughness, metallic)
    if key in MATERIALS:
        return MATERIALS[key]
    srgb = [int(hex_color[i:i+2], 16)/255 for i in (0,2,4)]
    linear = [c/12.92 if c <= .04045 else ((c+.055)/1.055)**2.4 for c in srgb]
    mat = bpy.data.materials.new("Enamel_"+hex_color)
    mat.diffuse_color = (*linear,1)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*linear,1)
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Specular IOR Level"].default_value = .3
    MATERIALS[key] = mat
    return mat


def tint(hex_color, factor):
    return ''.join(f'{max(0,min(255,round(int(hex_color[i:i+2],16)*factor))):02x}' for i in (0,2,4))


def sphere(name, at, size, color, roughness=.32):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=12, location=at)
    obj = bpy.context.object
    obj.name = name
    obj.scale = size
    obj.data.materials.append(material(color,roughness))
    for face in obj.data.polygons:
        face.use_smooth = True
    return obj


def box(name, at, size, color, bevel=.045):
    key = (tuple(size),bevel,color)
    if key not in MESHES:
        bpy.ops.mesh.primitive_cube_add(size=1)
        obj = bpy.context.object
        obj.scale = size
        bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
        mod = obj.modifiers.new("Soft enamel corners","BEVEL")
        mod.width = bevel
        mod.segments = 3
        bpy.ops.object.modifier_apply(modifier=mod.name)
        mod = obj.modifiers.new("Flat broad faces","WEIGHTED_NORMAL")
        bpy.ops.object.modifier_apply(modifier=mod.name)
        obj.data.materials.append(material(color))
        MESHES[key] = obj.data
        obj.name = name
    else:
        obj = bpy.data.objects.new(name,MESHES[key])
        bpy.context.collection.objects.link(obj)
    obj.location = at
    return obj


def rod(name, start, end, radius, color):
    start,end = Vector(start),Vector(end)
    bpy.ops.mesh.primitive_cylinder_add(vertices=12,radius=radius,depth=(end-start).length,location=(start+end)/2)
    obj=bpy.context.object
    obj.name=name
    obj.rotation_mode='QUATERNION'
    obj.rotation_quaternion=(end-start).to_track_quat('Z','Y')
    obj.data.materials.append(material(color))
    for face in obj.data.polygons:
        face.use_smooth=True
    sphere(name+"Joint",start,(radius,radius,radius),color)
    sphere(name+"Joint",end,(radius,radius,radius),color)
    return obj


def ring(name, at, radius, thickness, color, oval=1):
    bpy.ops.mesh.primitive_torus_add(major_segments=32,minor_segments=10,location=at,rotation=(math.pi/2,0,0),major_radius=radius,minor_radius=thickness)
    obj=bpy.context.object
    obj.name=name
    obj.scale.z=oval
    obj.data.materials.append(material(color))
    for face in obj.data.polygons:
        face.use_smooth=True
    return obj


def text_number(number, at, scale):
    global FONT
    if FONT is None:
        font_path = ROOT/'lore_coast/assets/fonts/CharacterBold.ttf'
        if font_path.exists():
            FONT=bpy.data.fonts.load(str(font_path))
    curve=bpy.data.curves.new('Numberling','FONT')
    curve.body=str(number)
    curve.align_x='CENTER'
    curve.size=scale
    curve.extrude=.018*scale
    curve.bevel_depth=.006*scale
    curve.bevel_resolution=2
    if FONT:
        curve.font=FONT
    obj=bpy.data.objects.new('Numberling_'+str(number),curve)
    bpy.context.collection.objects.link(obj)
    obj.location=at
    obj.rotation_euler=(math.pi/2,0,0)
    curve.materials.append(material('202A42',.5))
    return obj


def eye(at, radius, rim, gaze=.035, star=False, square=False):
    x,y,z=at
    if square:
        box('SquareEyeRim',(x,y,z),(radius*2.15,.15,radius*2.15),rim,.04)
    else:
        sphere('EyeRim',(x,y,z),(radius*1.14,.13,radius*1.12),rim)
    sphere('CreamSclera',(x,y-.07,z),(radius,.12,radius*.97),'FFFCF0',.29)
    sphere('DarkPupil',(x+gaze,y-.185,z+.008),(radius*.43,.045,radius*.51),'172031',.23)
    sphere('EyeCatchlight',(x+gaze-radius*.13,y-.222,z+radius*.18),(radius*.12,.012,radius*.13),'FFFFFF',.22)


def mouth(center, width, color='723245',open_smile=True):
    x,y,z=center
    sphere('SmileContour',(x,y,z),(width,.075,width*.4),color,.4)
    if open_smile:
        sphere('MouthCavity',(x,y-.04,z+.015),(width*.84,.05,width*.28),'302336',.6)
        sphere('SmileTeeth',(x,y-.09,z+width*.13),(width*.72,.012,width*.085),'FFF6E5',.35)
        sphere('SmallTongue',(x,y-.09,z-width*.14),(width*.38,.014,width*.065),'F3A6AC',.4)


def crown(at, width, color='D6992C'):
    x,y,z=at
    box('CrownRedBand',(x,y,z),(width,.65,.16),'C84442',.05)
    for dx,sz in [(-width*.36,.30),(0,.47),(width*.36,.30)]:
        bpy.ops.mesh.primitive_cone_add(vertices=24,radius1=.13,radius2=.035,depth=sz,location=(x+dx,y,z+sz*.5))
        bpy.context.object.data.materials.append(material(color,.3,.12))
        sphere('CrownTip',(x+dx,y,z+sz),(.065,.065,.065),'FFE49F')


def star_mesh(at,size,color):
    points=[]
    for i in range(10):
        a=math.pi/2+i*math.pi/5
        r=size if i%2==0 else size*.46
        points.append((math.cos(a)*r,math.sin(a)*r))
    vertices=[(x,y,z) for y in [-.05,.05] for x,z in points]
    faces=[tuple(range(9,-1,-1)),tuple(range(10,20))]
    faces += [(i,(i+1)%10,(i+1)%10+10,i+10) for i in range(10)]
    mesh=bpy.data.meshes.new('StarBadge')
    mesh.from_pydata(vertices,[],faces)
    mesh.materials.append(material(color))
    obj=bpy.data.objects.new('StarBadge',mesh)
    bpy.context.collection.objects.link(obj)
    obj.location=at
    bevel=obj.modifiers.new('Star bevel','BEVEL');bevel.width=.015;bevel.segments=2
    return obj


def procedural(number, offset=(0,0,0), numberling=True):
    coords=layout(number)
    minx,maxx=min(x for x,y,z in coords),max(x for x,y,z in coords)
    miny=min(y for x,y,z in coords)
    maxz=max(z for x,y,z in coords)
    width=maxx-minx+1
    height=maxz+1
    leg=.30 if number<11 else min(.62,.22+width*.06)
    front=miny-.50
    top=leg+height
    primary=cell_color(number,0)
    limb_color=tint(primary,.58) if primary!='F4EFE7' else 'B73C4E'
    before=set(bpy.data.objects)
    for i,(x,y,z) in enumerate(coords):
        box(f'Unit_{i+1:03d}',(x,y,z+.5+leg),(.955,.955,.955),cell_color(number,i),.045)
    # Every visible figure has a face; higher entries are explicitly study designs.
    face_z=top-min(.73,height*.24)
    face_x=0
    if number in (15,45,55):
        face_x=maxx-.12
        face_z=top-.65
    if number==100:
        face_z=leg+height*.59
    eye_radius=min(.55,max(.25,width*.17))
    if number==100:
        eye_radius=1.36
        eye((0,front-.04,face_z),eye_radius,'8D2137')
        mouth((0,front-.08,face_z-2.1),.85)
    elif number==1:
        eye((0,front-.04,face_z),.31,limb_color)
        mouth((0,front-.08,face_z-.43),.23)
    else:
        separation=min(width*.27,.72)
        if number in (15,45,55):
            separation=.28;eye_radius=.22
        for side in [-1,1]:
            eye((face_x+side*separation,front-.04,face_z),eye_radius,limb_color,square=number in (4,16,25,36,49,64,81))
        mouth((face_x,front-.09,face_z-eye_radius*1.9),min(.40,width*.2),limb_color)
    arm_z=leg+height*.47
    if height>6:
        arm_z=leg+height*.58
    reach=.55 if width<4 else .7
    for side in [-1,1]:
        x=side*(width/2-.05)
        attached_z = leg+.54 if number in (15,45,55) and side<0 else arm_z
        hand=(x+side*reach,-.08,attached_z+(.12 if side==1 else -.15))
        rod('BendyArm',(x,0,attached_z),hand,.10 if number<30 else .14,limb_color)
        sphere('Hand',hand,(.16,.13,.18),limb_color)
        foot_x=side*min(width*.28,2.6)
        rod('Leg',(foot_x,0,leg+.06),(foot_x,-.02,.12),.10 if number<30 else .16,limb_color)
        sphere('Foot',(foot_x,-.14,.12),(.21 if number<30 else .29,.31,.14),limb_color)
    if number==5:
        star_mesh((-.27,front-.13,face_z),.38,'276DB2')
        eye((.29,front-.04,face_z),.25,limb_color)
    if number in (6,60):
        for sx in [-.25,.25]:
            for sz in [0,.35,.70]:
                sphere('DicePip',(sx,front-.01,leg+.38+sz),(.08,.025,.08),'F5DDF8')
    if number in (8,80):
        for side in [-1,1]:
            for index in range(3):
                z=leg+height*(.22+.17*index)
                rod('OctoArm',(side*(width/2),0,z),(side*(width/2+.42),-.09,z-.14),.095,limb_color)
                sphere('OctoHand',(side*(width/2+.42),-.09,z-.14),(.14,.12,.14),limb_color)
    if number in (21,):
        box('ExplorerHatBrim',(face_x,-.02,top+.10),(1.5,1.05,.10),'BC945D',.06)
        box('ExplorerHatTop',(face_x,.02,top+.30),(.95,.8,.33),'C7A46B',.12)
    if number in (30,):
        crown((0,0,top+.08),min(width*.75,2.0))
    if number in (50,):
        sphere('PerformanceGuitar',(width*.40,front-.3,leg+height*.3),(.40,.15,.55),'C68842')
        rod('GuitarNeck',(width*.4,front-.30,leg+height*.3+.42),(width*.54,front-.28,leg+height*.65),.10,'764B32')
    if number in (90,):
        box('StageHatBrim',(0,0,top+.08),(2.2,1.1,.13),'495365',.05)
        box('StageHat',(0,0,top+.42),(1.55,.8,.6),'657183',.08)
    if numberling:
        text_number(number,(face_x,0,top+.55 if number not in (21,30,90) else top+1.05),max(.52,min(1.25,width*.36)))
    for obj in set(bpy.data.objects)-before:
        obj.location += Vector(offset)
    return {'units':len(coords),'layout':coords}


def authored(number, temp):
    source='unreal/LoreCoast/SourceArt/Characters/'+AUTHORED[number]
    revision=FIVE_SOURCE_REF if number==5 else SOURCE_REF
    data=subprocess.check_output(['git','show',revision+':'+source],cwd=ROOT)
    path=Path(temp)/AUTHORED[number]
    path.write_bytes(data)
    bpy.ops.import_scene.gltf(filepath=str(path))
    return {'source':source,'source_ref':revision,'sha256':hashlib.sha256(data).hexdigest()}


def authored_partner(number, temp, offset):
    """Keep selected faces consistent when One, Two or Three appear in a sum."""
    before=set(bpy.data.objects)
    evidence=authored(number,temp)
    imported=set(bpy.data.objects)-before
    anchor=bpy.data.objects.new('AuthoredPartner'+str(number),None)
    bpy.context.collection.objects.link(anchor)
    for obj in imported:
        if obj.parent not in imported:
            obj.parent=anchor
    # Studio assets use 80 cm cells; portrait study cells are 1 m.
    anchor.scale=(1.25,1.25,1.25)
    anchor.location=offset
    return evidence


def scene_clear():
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)


def point(obj,target):
    obj.rotation_euler=(Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()


def studio(size):
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=size.samples
    scene.cycles.use_denoising=False
    scene.cycles.max_bounces=4
    scene.render.resolution_x=size.size
    scene.render.resolution_y=size.size
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    scene.render.image_settings.color_depth='8'
    scene.render.film_transparent=True
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=0
    scene.world.color=(.25,.25,.25)
    if not scene.world.use_nodes:
        scene.world.use_nodes=True
    scene.world.node_tree.nodes.get('Background').inputs['Color'].default_value=(.65,.72,.85,1)
    scene.world.node_tree.nodes.get('Background').inputs['Strength'].default_value=.35
    depsgraph=bpy.context.evaluated_depsgraph_get()
    positions=[]
    for obj in scene.objects:
        if obj.type in ('MESH','FONT','CURVE'):
            evaluated=obj.evaluated_get(depsgraph)
            positions += [evaluated.matrix_world @ Vector(p) for p in evaluated.bound_box]
    low=Vector([min(p[i] for p in positions) for i in range(3)])
    high=Vector([max(p[i] for p in positions) for i in range(3)])
    center=(low+high)/2
    extent=high-low
    span=max(extent.x+extent.y*.30,extent.z+extent.y*.15)*1.19
    distance=max(span,3)*3
    bpy.ops.object.camera_add(location=center+Vector((.20,-1,.10))*distance)
    camera=bpy.context.object
    camera.name='PortraitCamera'
    camera.data.type='ORTHO'
    camera.data.ortho_scale=span
    point(camera,center)
    scene.camera=camera
    lights=[('SoftboxKey',(-3,-4,5),1100,(1,.87,.73)),('SoftboxFill',(4,-2,3),650,(.72,.85,1)),('EdgeLight',(0,3,4),1100,(1,.93,.80))]
    light_scale=max(extent.z,extent.x,2)/2
    for name,pos,power,color in lights:
        bpy.ops.object.light_add(type='AREA',location=center+Vector(pos)*light_scale)
        light=bpy.context.object
        light.name=name
        light.data.energy=power*light_scale**2
        light.data.shape='DISK'
        light.data.size=4*light_scale
        light.data.color=color
        point(light,center)


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--range',default='1-100')
    parser.add_argument('--output',type=Path,default=ROOT/'docs/cast/portraits')
    parser.add_argument('--size',type=int,default=448)
    parser.add_argument('--samples',type=int,default=64)
    parser.add_argument('--skip-existing',action='store_true')
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
    first,last=[int(value) for value in args.range.split('-')]
    args.output.mkdir(parents=True,exist_ok=True)
    results=[]
    with tempfile.TemporaryDirectory(prefix='lore-cast-authored-') as temp:
        for number in range(first,last+1):
            path=args.output/f'{number:03d}.png'
            if args.skip_existing and path.exists():
                continue
            started=time.time()
            scene_clear()
            evidence=describe(number)
            if number in AUTHORED:
                evidence['model']=authored(number,temp)
            elif number in COMPOSITIONS:
                a,b=COMPOSITIONS[number]
                aw=max(x for x,y,z in layout(a))-min(x for x,y,z in layout(a))+1
                bw=max(x for x,y,z in layout(b))-min(x for x,y,z in layout(b))+1
                procedural(a,(-(bw+.8)/2,0,0))
                if b<=3:
                    evidence['partner_model']=authored_partner(b,temp,((aw+.8)/2,0,0))
                else:
                    procedural(b,((aw+.8)/2,0,0))
            else:
                procedural(number)
            studio(args)
            bpy.context.scene.render.filepath=str(path)
            bpy.ops.render.render(write_still=True)
            evidence['seconds']=round(time.time()-started,2)
            evidence['sha256']=hashlib.sha256(path.read_bytes()).hexdigest()
            results.append(evidence)
            print('CAST_RENDERED',number,path,evidence['seconds'],flush=True)
    report=args.output.parent/f'render-report-{first:03d}-{last:03d}.json'
    report.write_text(json.dumps({'blender':bpy.app.version_string,'source_ref':SOURCE_REF,'size':args.size,'samples':args.samples,'renders':results},indent=2)+'\n')


if __name__=='__main__':
    main()
