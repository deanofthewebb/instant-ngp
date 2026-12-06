"""Author Octoblock and the two-square Four pose for the canopy rollers, in metres."""
import argparse
from math import cos, pi, radians, sin, sqrt
from pathlib import Path
import sys

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from build_one import aim, ellipsoid_front, limb, material, ring_surface
from build_two import body_cell, stroke
from build_three import arm
from build_seven import reset_origin, signed_power

ANGLES = [2*pi*i/48 for i in range(48)]
PITCH = .80
FIRST = .76


def socket(prefix, x, z, width, height, exponent, frame, white, ink, eight):
    """A rolled rim and raised white porcelain dome stay visible off-axis."""
    tilt = .07*(1 if x>0 else -1) if eight else -.025*(1 if x>0 else -1)
    def loop(rx, rz, depth):
        return [(x+rx*signed_power(cos(a),exponent),depth,
                 z+rz*signed_power(sin(a),exponent)+tilt*rx*cos(a)) for a in ANGLES]
    ring_surface(prefix+" rolled eye rim", [loop(width*rx,height*rz,y) for rx,rz,y in [
        (1.,1.,-.375),(1.04,1.04,-.415),(1.,1.,-.475),(.90,.90,-.496),(.78,.76,-.482)]], frame, cap_first=True)
    ring_surface(prefix+" eye white", [loop(.79*width*s,.77*height*s,-.482-.034*sqrt(1.-s*s))
                 for s in (1.,.94,.8,.6,.4,.2,.001)],white,cap_last=True)
    looking = .025 if eight else -.013
    ellipsoid_front(prefix+" pupil",x+looking,z+.006,.060 if eight else .057,
                    .065 if eight else .066,-.515,.012,ink,32)
    ellipsoid_front(prefix+" eye catchlight",x+looking-.015,z+.029,.012,.011,-.525,.002,white,20)
    if eight:
        # A real domed lid, swept across the globe. The two aperture edges rise
        # toward the outside of the confident mask instead of covering the pupil.
        verts=[];faces=[]
        for j in range(9):
            f=j/8
            for i in range(25):
                t=-1.+i/12;xx=t*width*.93;top=height*.98*sqrt(max(0,1-t*t))
                bottom=(.033 if x>0 else .022)+.039*float(x<0)*(-t)+xx*tilt
                zz=bottom*(1-f)+max(bottom,top)*f
                radial=max(0,1-(xx/(width*1.08))**2-(zz/(height*1.17))**2)
                verts.append((x+xx,-.483-.046*sqrt(radial),z+zz))
                if i and j:
                    a=j*25+i;faces.append((a-26,a-25,a,a-1))
        me=bpy.data.meshes.new("Curved upper lid");me.from_pydata(verts,[],faces);me.update()
        obj=bpy.data.objects.new("Eight sculpted upper lid",me);bpy.context.collection.objects.link(obj);me.materials.append(frame)
        for poly in me.polygons:poly.use_smooth=True


def smile(z, width, finish, inside, ivory):
    def loop(rx, upper, lower, depth):
        return [(rx*cos(a),depth+.052*cos(a)**2,z+.085*cos(a)**2+
                 (upper if sin(a)>=0 else lower)*sin(a)) for a in ANGLES]
    ring_surface("Sculpted smiling rim", [loop(width*s,h,l,y) for s,h,l,y in [
        (.95,.055,.135,-.370),(1.,.074,.164,-.416),(.97,.064,.155,-.469),
        (.82,.027,.105,-.495),(.77,.018,.095,-.487)]],finish)
    ring_surface("Deep mouth", [loop(width*.79,.020,.10,-.485),loop(.001,.001,.001,-.478)],inside,cap_last=True)
    verts=[];faces=[]
    for i in range(33):
        t=-1+i/16;xx=t*width*.73;yy=-.489+.052*(xx/(width*.77))**2
        zz=z+.085*(xx/(width*.77))**2+.014*sqrt(max(0,1-(xx/(width*.77))**2))
        verts.extend([(xx,yy,zz),(xx,yy-.0015,zz-.036*(1.-t**4))])
        if i:faces.append((2*i-2,2*i-1,2*i+1,2*i))
    mesh=bpy.data.meshes.new("Upper enamel");mesh.from_pydata(verts,[],faces)
    obj=bpy.data.objects.new("Smile enamel",mesh);bpy.context.collection.objects.link(obj);mesh.materials.append(ivory)


def octo_spines(side, pigment):
    for j,(root_z,tip_z,length) in enumerate([(3.40,3.60,.32),(3.31,3.35,.39),(3.19,3.16,.41),(3.08,2.95,.34)]):
        # Four individually sculpted points edge each side of the eye mask.
        x0=.417;w=(.078,.083,.084,.076)[j]
        rings=[]
        for t,r in ((0,.50),(.12,1.),(.38,.87),(.74,.50),(.96,.12),(1,.015)):
            rings.append([(side*(x0+t*length),-.421+.033*t+sin(a)*w*.76*r,
                           root_z+(tip_z-root_z)*t+cos(a)*w*r) for a in ANGLES[::3]])
        ring_surface("Mask point",rings,pigment,cap_first=True,cap_last=True)


def suction_cup(x,y,z,r,mat):
    rings=[[(x+r*s*cos(a),y+dy,z+r*s*sin(a)) for a in ANGLES[::3]]
           for s,dy in [(1,0),(.98,-.014),(.75,-.022),(.54,-.018),(.33,-.003),(.001,.001)]]
    ring_surface("Raised sucker with cupped center",rings,mat,cap_last=True)


def tentacle(side,z,phase,skin,cup):
    # Separate root and curling end for each of the three side limbs. A rose
    # inner row of suckers follows the contacting half of the curved tip.
    xyz=[(.74,.01,z-.09,.075),(.91,.005,z-.155,.092),(1.095,-.014,z-.145,.105),
         (1.214,-.035,z-.025,.116),(1.26,-.068,z+.155,.123),
         (1.215,-.102,z+.285,.112),(1.154,-.116,z+.309,.08),(1.102,-.108,z+.292,.014)]
    # The top arm on his right leads the beat and opens toward the catch.
    # The opposing middle elbow curls inward, leaving air between each tip.
    row=round((z-.858)/.79)
    reach=((-0.08,.16,.015),(.11,-.045,.19))[int(side>0)][row]
    lift=((-0.09,.10,.18),(.09,-.095,.15))[int(side>0)][row]
    opening=((-.095,.16,-.07),(.11,-.13,.16))[int(side>0)][row]
    points=[]
    for i,(x,y,z0,r) in enumerate(xyz):
        t=i/7
        arch=sin(pi*t)
        points.append((side*(x+reach*t+opening*t**3+.025*sin(phase)*arch),
                       y-.07*side*arch-.055*row*t,z0+lift*t+.035*cos(phase)*arch,r))
    arm("Curling tentacle",points,skin)
    for i in (2,3,4,5):x,y,zz,r=points[i];suction_cup(x,y-r*.98,zz,r*.48,cup)


def sole(side,skin,eight,cup):
    rings=[(0,.557,-.106,.115,.115),(.035,.561,-.123,.17,.14),(.086,.518,-.104,.17,.13),
           (.155,.439,-.058,.13,.115),(.23,.36,-.019,.10,.09),(.31,.318,.009,.08,.084),(.385,.292,.02,.07,.066)]
    if not eight:rings=[(z,x*.78,y,rx*.84,ry) for z,x,y,rx,ry in rings]
    limb("Tentacle sole" if eight else "Planted foot",[(z,side*x,y,rx,ry) for z,x,y,rx,ry in rings],skin)
    if eight:
        for xx,zz,r in ((.555,.063,.045),(.460,.14,.034),(.387,.213,.029)):suction_cup(side*xx,-.221+zz*.48,zz,r,cup)


def tile(x,z,angle,mat):
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,-.431,z));o=bpy.context.object;o.name="Four square brow tile"
    o.dimensions=(.185,.123,.181);bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);o.rotation_euler.y=angle
    o.data.materials.append(mat);bevel=o.modifiers.new("Soft tile edge","BEVEL");bevel.width=.018;bevel.segments=3
    bpy.ops.object.modifier_apply(modifier=bevel.name);o.select_set(False)


def numberling(name,z,ink):
    if name=="Eight":
        pts=[]
        for i in range(33):
            t=2*pi*i/32;pts.append((.105*sin(2*t)*(1+.13*cos(t)),-.032,z+.175*cos(t)))
        stroke("Looped numberling Eight",pts,.030,ink)
    else:
        stroke("Angled numberling Four",[(-.012,-.032,z+.18),(-.13,-.032,z-.017),(-.12,-.032,z-.042),(.104,-.032,z-.042)],.031,ink)
        stroke("Numberling stem",[(.054,-.032,z+.035),(.046,-.032,z-.17)],.031,ink)


def build(name):
    eight=name=="Eight"
    cell=material(name+" enamel body","ED27A0" if eight else "64D81D",.43,.26)
    skin=material(name+" limbs","682440" if eight else "195829",.47,.24)
    trim=material(name+" face","65233D" if eight else "265425",.38,.29)
    cup=material("Octoblock sucker","DD93B8",.48,.25)
    white=material(name+" eye ivory","FFF9EE",.34,.32);ink=material(name+" eye ink","16131B",.22)
    cavity=material(name+" smile depth","2A1728",.56);num=material(name+" numberling ink","17151A",.51)
    cells=[]
    for r in range(4 if eight else 2):
        for c,x in enumerate((-.40,.40)):
            o=body_cell(FIRST+PITCH*r,cell);o.location.x=x;o.name=o.data.name=name+f"_Cell{len(cells)+1:02}";cells.append(o)
    for side in (-1,1):
        x=side*(.292 if eight else .319)
        socket(name,x,3.270 if eight else 1.546,.278 if eight else .223,.262 if eight else .235,
               .93 if eight else .46,trim,white,ink,eight)
        sole(side,skin,eight,cup)
        if eight:
            octo_spines(side,trim)
            for k,z in enumerate((.858,1.648,2.425)):tentacle(side,z,k+.8*side,skin,cup)
        else:
            a=side*.14
            for dx in (-.098,.098):tile(x+dx,1.857-dx*sin(a),a,trim)
            if side>0:
                arm("Turning roller grip",[(.74,.02,1.23,.077),(.875,.016,1.27,.087),
                    (.99,-.033,1.304,.097),(1.085,-.10,1.29,.102),(1.11,-.18,1.24,.09),
                    (1.093,-.191,1.18,.060),(1.07,-.18,1.17,.012)],skin)
            else:
                arm("Loose elbow",[(-.74,.01,1.19,.075),(-.91,0,1.115,.089),(-1.025,-.024,.98,.106),
                    (-1.012,-.067,.84,.116),(-.936,-.123,.826,.088),(-.868,-.124,.85,.019)],skin)
    smile(2.911 if eight else 1.008,.337 if eight else .292,trim,cavity,white)
    numberling(name,3.920 if eight else 2.275,num)
    feats=reset_origin([o for o in bpy.context.scene.objects if o.type=="MESH" and o not in cells]);feats.name=feats.data.name=name+"_Features"
    bpy.ops.object.select_all(action="SELECT")


def render_studio(src,directory):
    # Reimport the export before measuring or photographing it.
    bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath=str(src))
    scene=bpy.context.scene;scene.render.engine="CYCLES";scene.cycles.device="CPU";scene.cycles.samples=10;scene.cycles.use_denoising=True
    scene.render.threads_mode="FIXED";scene.render.threads=2;scene.view_settings.view_transform="Khronos PBR Neutral";scene.view_settings.exposure=-.45
    scene.world=bpy.data.worlds.new("Soft studio daylight");scene.world.use_nodes=True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value=(.63,.71,.79,1);scene.world.node_tree.nodes["Background"].inputs[1].default_value=.44
    bpy.ops.mesh.primitive_plane_add(size=200);bpy.context.object.data.materials.append(material("Studio floor","7E9198",.73))
    eight="Eight" in src.name;h=2.03 if eight else 1.20
    for xyz,joule,size,col in [((-3.5,-5.7,6.8),595,4,(1,.89,.80)),((4,-4.2,4.5),255,4,(.78,.89,1)),((2.8,3.8,5.4),610,3,(.95,.94,1))]:
        bpy.ops.object.light_add(type="AREA",location=xyz);o=bpy.context.object;o.data.energy=joule;o.data.shape="DISK";o.data.size=size;o.data.color=col;aim(o,(0,0,h))
    bpy.ops.object.camera_add();camera=bpy.context.object;camera.data.type="ORTHO";scene.camera=camera
    for tag,deg,scale,cen in [('front',0,(4.49 if eight else 2.89),h),('quarter',24,(4.49 if eight else 2.89),h),('face',15,(1.95 if eight else 1.71),(3.16 if eight else 1.47))]:
        a=radians(deg);camera.location=(6*sin(a),-6*cos(a),cen+.46);aim(camera,(0,0,cen))
        camera.data.ortho_scale=scale;scene.render.resolution_x=436;scene.render.resolution_y=500 if tag!="face" else 406
        scene.render.resolution_percentage=100;scene.render.filepath=str(directory/((src.stem.split("_")[1])+"-"+tag+".png"));bpy.ops.render.render(write_still=True)


def main():
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);p.add_argument('--studio',type=Path)
    args=p.parse_args(sys.argv[sys.argv.index("--")+1:]);args.directory.mkdir(exist_ok=True,parents=True)
    for name in ("Eight","Four"):
        bpy.ops.wm.read_factory_settings(use_empty=True);build(name)
        src=(args.directory/("SM_Coast"+name+"_Canopy01.glb")).resolve()
        bpy.ops.export_scene.gltf(filepath=str(src),export_format="GLB",use_selection=True,export_texcoords=False,export_tangents=False,export_animations=False)
        if args.studio:
            args.studio.mkdir(parents=True,exist_ok=True);render_studio(src,args.studio.resolve())
        print('Authored',src,flush=True)


if __name__=="__main__":
    main()

