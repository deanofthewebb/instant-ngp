"""A physical paper-and-light set for the two shadow sizes in Seven's storyboards."""
from math import radians
from pathlib import Path
import sys
import bpy
from mathutils import Vector

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from build_one import material,aim

def block(label,location,half,mat,bevel=.025):
    bpy.ops.mesh.primitive_cube_add(size=2,location=location)
    o=bpy.context.object;o.name=label;o.scale=half;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    b=o.modifiers.new("Edge","BEVEL");b.width=bevel;b.segments=3
    o.modifiers.new("Face normals","WEIGHTED_NORMAL");o.data.materials.append(mat)
    return o

def mesh(label,verts,faces,mat):
    m=bpy.data.meshes.new(label);m.from_pydata(verts,[],faces)
    o=bpy.data.objects.new(label,m);bpy.context.collection.objects.link(o);m.materials.append(mat);return o

def scene(out):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene;s.render.engine="CYCLES";s.cycles.samples=24;s.cycles.use_denoising=True
    s.cycles.device="CPU";s.render.threads_mode="FIXED";s.render.threads=2;s.view_settings.view_transform="Khronos PBR Neutral"
    s.world=bpy.data.worlds.new("Twilight");s.world.color=(.11,.12,.15)
    teal=material("Night blue enamel","24424B",.45);cloth=material("Unbleached cloth","E4D6B5",.97)
    brass=material("Brass","B48646",.35);wood=material("Oiled wood","77543A",.72)
    ivory=material("Ferry paper","F2E4C3",.78);blue=material("Ferry blue fold","456D8A",.61)
    block("Platform",(0,-.3,-.08),(5.5,5,.08),wood)
    block("Screen cloth",(0,1.2,2.0),(2.16,.017,1.27),cloth)
    for x in (-2.19,2.19):
        block("Side stile",(x,1.23,1.67),(.041,.055,1.66),teal)
        block("Paired footing",(x,1.02,.068),(.24,.47,.063),teal)
    for z in (.70,3.31):block("Hem bar",(0,1.2,z),(2.23,.048,.033),brass)
    for x in (-1.94,-1.81):
        block("Five-stop rail",(x,-.66,1.55),(.025,1.48,.025),brass)
        for y in (-2.12,.80):block("Rail foot",(x,y,.76),(.025,.027,.76),teal)
    stops=(-2.05,-1.40,-.75,-.10,.55)
    for i,y in enumerate(stops):
        block(f"Rail stop {i+1}",(-1.875,y,1.59),(.100,.048,.045),ivory)
    for char,x,y in (("Five_Glove02",-2.48,-.33),("Two_Study01",2.32,.73)):
        bpy.ops.import_scene.gltf(filepath=str(HERE/f"SM_Coast{char}.glb"))
        for o in bpy.context.selected_objects:o.scale=(.46,)*3;o.location=(x,y,0)
    # Rigid origami silhouette. Mesh vertices form the facets, and the key light alone projects them onto the cloth.
    base=[(-.62,-.17,0.),(.59,-.17,0.),(.38,-.17,-.17),(-.40,-.17,-.17),(-.62,.17,0.),(.59,.17,0.),(.38,.17,-.17),(-.4,.17,-.17)]
    paper=mesh("Paper ferry",base,[(0,3,2,1),(4,5,6,7),(3,7,6,2),(0,4,7,3),(1,2,6,5)],blue)
    flap=mesh("Folded sail",[(-.47,-.14,.0),(.38,-.14,0.),(-.08,.025,.40),(-.42,.10,0.),(.40,.10,0.)],
              [(0,1,2),(2,4,3),(1,4,2)],ivory);flap.parent=paper
    arm=block("Sliding cross arm",(-.94,0,1.60),(.94,.015,.012),teal)
    # Small-source spotlight with a distinct shadow edge.
    bpy.ops.object.light_add(type="SPOT",location=(-.15,-4.45,1.77));spot=bpy.context.object
    spot.data.energy=1900;spot.data.spot_size=radians(52);spot.data.spot_blend=.53;spot.data.shadow_soft_size=.055
    spot.data.color=(1,.89,.65);aim(spot,(0,1.2,2.12))
    for loc,power,color in [((-3,-4,5),340,(.75,.86,1)),((4,-2,6),330,(.77,.88,1))]:
        bpy.ops.object.light_add(type="AREA",location=loc);fill=bpy.context.object;fill.data.energy=power;fill.data.size=5;fill.data.color=color;aim(fill,(0,0,1.1))
    bpy.ops.object.camera_add(location=(3.8,-9.2,4.35));cam=bpy.context.object;cam.data.type="ORTHO";cam.data.ortho_scale=7.22;aim(cam,(0,-.12,1.64));s.camera=cam
    s.render.resolution_x=710;s.render.resolution_y=415;s.render.resolution_percentage=100
    out.mkdir(parents=True,exist_ok=True)
    for label,y in (("wide-shadow",stops[0]),("small-shadow",stops[-1])):
        paper.location=(.05,y,1.93);arm.location.y=y
        s.render.filepath=str(out/(label+".png"));bpy.ops.render.render(write_still=True)
scene(Path(sys.argv[-1]))
