"""Blender modelling tools for coastal props. Source dimensions are Unreal centimetres."""
from math import cos, sin, pi
import bpy
from mathutils import Vector

def surface(name, rgb, roughness, metallic, emission=0.0):
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    shader = material.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*rgb, 1)
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metallic
    if emission:
        shader.inputs["Emission Color"].default_value = (*rgb, 1)
        shader.inputs["Emission Strength"].default_value = emission
    return material

# Coordinates match the Unreal room actor, whose positive Y axis points into the theatre.
def pos(p): return Vector((p[0]/100,-p[1]/100,p[2]/100))
def finish(o,name,mat):
    o.name=name; o.data.materials.append(bpy.data.materials[mat]); return o
def block(name,center,size,mat,r=0.8):
    bpy.ops.mesh.primitive_cube_add(size=1,location=pos(center))
    o=bpy.context.object;o.dimensions=Vector(size)/100
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if r:
        bev=o.modifiers.new("Round the edges","BEVEL");bev.width=min(r,min(size)*.40)/100;bev.segments=3
        bev.harden_normals=True
        o.modifiers.new("Panel normals","WEIGHTED_NORMAL")
    return finish(o,name,mat)
def pin(name,a,b,r,mat,n=16):
    a,b=pos(a),pos(b);v=b-a
    bpy.ops.mesh.primitive_cylinder_add(vertices=n,radius=r/100,depth=v.length,location=(a+b)/2)
    o=bpy.context.object;o.rotation_euler=v.to_track_quat('Z','Y').to_euler()
    for f in o.data.polygons:
        f.use_smooth=len(f.vertices)==4
    return finish(o,name,mat)
def line(name,points,r,mat,smooth=False,closed=False):
    data=bpy.data.curves.new(name,'CURVE');data.dimensions='3D';data.resolution_u=5
    data.bevel_depth=r/100;data.bevel_resolution=1
    spl=data.splines.new('BEZIER' if smooth else 'POLY')
    if smooth:
        spl.bezier_points.add(len(points)-1)
        for b,p in zip(spl.bezier_points,points):
            b.co=pos(p);b.handle_left_type=b.handle_right_type='AUTO'
    else:
        spl.points.add(len(points)-1)
        for b,p in zip(spl.points,points):b.co=(*pos(p),1)
    spl.use_cyclic_u=closed
    o=bpy.data.objects.new(name,data);bpy.context.collection.objects.link(o)
    return finish(o,name,mat)
def lens(name,c,rx,ry,rz,mat):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32,ring_count=16,location=pos(c))
    o=bpy.context.object;o.scale=Vector((rx,ry,rz))/100
    for f in o.data.polygons:f.use_smooth=True
    return finish(o,name,mat)
def loop(name,c,rx,rz,mat,r):
    x,y,z=c;line(name,[(x+rx*cos(i*pi/30),y,z+rz*sin(i*pi/30)) for i in range(60)],r,mat,closed=True)
def export(directory, name):
    objs=list(bpy.context.scene.objects)
    bpy.ops.object.select_all(action='SELECT')
    bpy.context.view_layer.objects.active=objs[0];bpy.ops.object.convert(target='MESH');bpy.ops.object.join()
    o=bpy.context.object
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.name=name;o.data.name=name
    bpy.ops.export_scene.gltf(filepath=str(directory/(name+'.glb')),export_format='GLB',use_selection=True,
                             export_yup=True,export_animations=False,export_cameras=False,export_lights=False)
    for ob in list(bpy.context.scene.objects):bpy.data.objects.remove(ob,do_unlink=True)

