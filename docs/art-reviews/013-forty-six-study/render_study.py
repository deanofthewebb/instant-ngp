"""Fresh Blender comparison, not an engine capture or canonical character claim.

blender -b --factory-startup -t 4 --python-exit-code 2 \
  -P docs/art-reviews/013-forty-six-study/render_study.py

Then run compose_plate.py with ordinary Python/Pillow. Existing cast/atlas
artifacts are read only and never overwritten by either script.
"""
import collections
import hashlib
import json
import math
from pathlib import Path
import re
import sys
from types import SimpleNamespace

import bpy
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector

OUT=Path(__file__).resolve().parent
ROOT=OUT.parents[2]
sys.path.insert(0,str(ROOT/"tools/cast_art"))
import render_portraits as art
from designs import cell_color


def compact():
    """42-cell six-by-seven base with a centered four-cell cap."""
    coords=[(column-2.5,0,row) for row in range(7) for column in range(6)]
    coords += [(column-1.5,0,7) for column in range(4)]
    leg=.58;front=-.50;face_z=leg+8-.73
    limb=art.tint(cell_color(46,0),.58)
    for index,(x,y,z) in enumerate(coords):
        art.box(f"Unit_{index+1:03d}",(x,y,z+.5+leg),(.955,.955,.955),cell_color(46,index),.045)
    # The eyes, their separation and mouth keep the CURRENT 2x23 dimensions.
    # This isolates the framing benefit of the new formation rather than
    # quietly enlarging the face at the same time.
    for side in (-1,1):
        art.eye((side*.54,front-.04,face_z),.34,limb)
    art.mouth((0,front-.09,face_z-.34*1.9),.40,limb)
    for side in (-1,1):
        arm_z=leg+8*.58
        x=side*(6/2-.05)
        hand=(x+side*.70,-.08,arm_z+(.12 if side==1 else -.15))
        art.rod('BendyArm',(x,0,arm_z),hand,.14,limb)
        art.sphere('Hand',hand,(.16,.13,.18),limb)
        foot_x=side*1.68
        art.rod('Leg',(foot_x,0,leg+.06),(foot_x,-.02,.12),.16,limb)
        art.sphere('Foot',(foot_x,-.14,.12),(.29,.31,.14),limb)
    art.text_number(46,(0,0,leg+8+.55),1.25)
    return face_z


def to_srgb(value):
    return 12.92*value if value<=.0031308 else 1.055*(value**(1/2.4))-.055


def inspect_units(label):
    """Audit actual scene objects/materials; does not trust the requested count."""
    bpy.context.view_layer.update()
    records=[]
    for obj in bpy.context.scene.objects:
        match=re.fullmatch(r"Unit_(\d{3})",obj.name)
        if not match:
            continue
        if obj.type!='MESH':
            raise AssertionError('A unit is not a mesh')
        color=obj.data.materials[0].node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value
        rgb=''.join(f'{round(max(0,min(1,to_srgb(value)))*255):02X}' for value in color[:3])
        records.append({'id':int(match[1]),'center':[round(float(v),6) for v in obj.matrix_world.translation],
                        'dimensions':[round(float(v),6) for v in obj.dimensions],'color':rgb})
    records.sort(key=lambda row:row['id'])
    assert [row['id'] for row in records]==list(range(1,47))
    assert len({tuple(row['center']) for row in records})==46
    assert all(all(abs(size-.955)<.00001 for size in row['dimensions']) for row in records)
    assert collections.Counter(row['color'] for row in records)=={'65B742':40,'8651AB':6}
    lowest=min(row['center'][2] for row in records)
    row_counts=collections.Counter(round(row['center'][2]-lowest) for row in records)
    expected={row:2 for row in range(23)} if label=='current' else {**{row:6 for row in range(7)},7:4}
    assert dict(row_counts)==expected,(label,row_counts)
    return {'label':label,'unit_count':len(records),'row_counts':dict(sorted(row_counts.items())),
            'color_counts':dict(collections.Counter(row['color'] for row in records)),'units':records}


def camera_box(objects):
    scene=bpy.context.scene
    points=[]
    depsgraph=bpy.context.evaluated_depsgraph_get()
    for obj in objects:
        evaluated=obj.evaluated_get(depsgraph)
        for corner in evaluated.bound_box:
            points.append(world_to_camera_view(scene,scene.camera,evaluated.matrix_world@Vector(corner)))
    return [min(p.x for p in points),min(p.y for p in points),max(p.x for p in points),max(p.y for p in points)]


def studio():
    art.studio(SimpleNamespace(size=640,samples=96))
    scene=bpy.context.scene
    scene.render.resolution_x=640;scene.render.resolution_y=840
    bpy.context.view_layer.update()
    models=[obj for obj in scene.objects if obj.type in ('MESH','FONT')]
    bounds=camera_box(models)
    half_extent=max(abs(bounds[0]-.5),abs(bounds[1]-.5),abs(bounds[2]-.5),abs(bounds[3]-.5))
    scene.camera.data.ortho_scale*=half_extent/.445
    bpy.context.view_layer.update()


def render(label,filename):
    scene=bpy.context.scene
    face=[obj for obj in scene.objects if obj.name.startswith(('EyeRim','CreamSclera','DarkPupil','EyeCatchlight','SmileContour','MouthCavity','SmileTeeth','SmallTongue'))]
    bounds=camera_box(face)
    face_pixels=[(bounds[2]-bounds[0])*scene.render.resolution_x,(bounds[3]-bounds[1])*scene.render.resolution_y]
    scene.render.filepath=str(OUT/filename)
    bpy.ops.render.render(write_still=True)
    return {'file':filename,'resolution':[scene.render.resolution_x,scene.render.resolution_y],
            'face_bbox_pixels':[round(v,2) for v in face_pixels],
            'camera_ortho_scale':scene.camera.data.ortho_scale,
            'sha256':hashlib.sha256((OUT/filename).read_bytes()).hexdigest()}


def main():
    protected=ROOT/'docs/cast/portraits/046.png'
    original_hash=hashlib.sha256(protected.read_bytes()).hexdigest()
    result={'status':'concept study; awaiting owner review; not a canonical model or engine capture',
            'blender':bpy.app.version_string,'samples':96,'film_transparent':True,
            'palette':'same40green65B742 +6violet8651AB in both variants',
            'face_dimensions':'same.34m eye radius,.54m horizontal eye offset,.40m mouth halfwidth',
            'lighting':'same three-area-light recipe, AgX Medium High Contrast, exposure0; studio scale follows figure bounds',
            'existing_catalog_046_sha256':original_hash,'variants':[]}
    art.scene_clear();art.procedural(46)
    first=inspect_units('current');studio();first.update(render('current','current-2x23.png'))
    result['variants'].append(first)
    art.scene_clear();face_z=compact()
    second=inspect_units('compact');studio();second.update(render('compact','proposed-6x7-plus4.png'))
    result['variants'].append(second)
    # Same compact scene and lights. Only its camera changes for the face insert.
    scene=bpy.context.scene
    scene.render.resolution_x=640;scene.render.resolution_y=420
    center=Vector((0,-.55,face_z-.29))
    scene.camera.location=center+Vector((.20,-1,.10))*25
    art.point(scene.camera,center)
    scene.camera.data.ortho_scale=2.70
    bpy.context.view_layer.update()
    result['detail']=render('detail','face-detail.png')
    assert hashlib.sha256(protected.read_bytes()).hexdigest()==original_hash
    (OUT/'counts-and-render-evidence.json').write_text(json.dumps(result,indent=2)+'\n')
    print('PASS: actual scene audits46/46,40green+6violet, unchanged catalog046',flush=True)


if __name__=='__main__':main()
