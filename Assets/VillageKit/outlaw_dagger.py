"""Non-canon attacker prop. Blender 5.3 -b -t 2 -P outlaw_dagger.py
Centimetre offsets in the review correspond to VillagePerformance's glove
component frame. The exported mesh is in metres, with its grip at the origin.
"""
from math import sin,cos,pi,tau,radians
from pathlib import Path
from random import Random
import bpy
import bmesh
from mathutils import Vector as V,Quaternion
from mathutils.bvhtree import BVHTree

DIR=Path(__file__).resolve().parent
NAME='SM_OutlawDagger'
IRON,WRAP,BRASS,BLACK=range(4)
PALETTE=(('GraveIron',(.189,.185,.168),.81,.41),
         ('GraveLeather',(.06,.027,.014),0,.78),
         ('GraveBrass',(.302,.161,.05),.71,.52),
         ('GraveShadow',(.012,.009,.007),0,.8))
rand=Random(4129).uniform
verts,faces,slots=[],[],[]


def loft(rows,slot):
    start=len(verts)
    n=len(rows[0])
    faces.append(tuple(range(start,start+n))[::-1])
    for i,row in enumerate(rows):
        verts.extend(row)
        if i:
            a=start+(i-1)*n
            for k in range(n):
                u,v=a+k,a+(k+1)%n
                faces.append((u,v,v+n,u+n))
    faces.append(tuple(range(len(verts)-n,len(verts))))
    slots.extend([slot]*(len(faces)-len(slots)))


def lathe(profile,slot,n=12):
    loft([[(x,r*cos(tau*i/n),w*sin(tau*i/n)) for i in range(n)]
          for x,r,w in profile],slot)


def pin(x,z,r,depth):
    loft([[(x+w*cos(tau*i/10),y,z+w*sin(tau*i/10)) for i in range(10)]
          for y,w in ((-depth,r*.55),(-depth+.001,r),(depth-.001,r),(depth,r*.55))],BRASS)


def blade():
    # Hand-ground bevel, a short twin fuller and irregular shallow edge nicks.
    stations=[(.064,.019),(.091,.0195),(.101,.0179),(.112,.0175),(.122,.0185)]
    for i in range(1,46):
        t=i/45
        stations.append((.122+.232*t,.0185-.006*t-.0123*t**4))
    rows=[]
    for i,(x,w) in enumerate(stations):
        r=.0046*(1-.45*(x/.354)**2)*min(1,w/.007)
        channel=max(0.,min(1.,(x-.099)/.02,(.254-x)/.041))
        cross=[(1.,.043),(.835,.45),(.42,.81),(.34,.83-.25*channel),
               (.2,.89-.26*channel),(.119,.951),(0.,1.)]
        cross=cross+[(-a,b) for a,b in reversed(cross[:-1])]
        profile=cross+[(a,-b) for a,b in reversed(cross)]
        edges={s:w-(rand(.00047,.0015) if i in ((7,21,35,39) if s>0 else (11,15,33)) else 0)
               for s in (-1,1)}
        rows.append([(x,b*r,a*(edges[1 if a>0 else -1] if abs(a)==1 else w))
                     for a,b in profile])
    loft(rows,IRON)
    # A dark chased recess in the ricasso, framed by two small brass pins.
    for s in (-1,1):
        loft([[(x,s*y,z) for x,z in ((.079,0),(.089,.0044),(.099,0),(.089,-.0044))]
              for y in (.0038,.00464)],BLACK)
    pin(.089,0,.0018,.0053)


def guard():
    # Forged swept quillons with diamond shoulders and splayed tips.
    profile=[(0,.064,.014,.010),(.019,.065,.013,.0085),
             (.024,.064,.009,.0072),(.036,.060,.0063,.0059),
             (.048,.054,.0055,.0045),(.055,.05,.007,.0058),
             (.062,.045,.009,.006),(.071,.038,.002,.002)]
    for s in (-1,1):
        loft([[(x+dx*a,dy*b,z*s) for a,b in ((-1,0),(-.75,-.75),(0,-1),
               (.75,-.75),(1,0),(.75,.75),(0,1),(-.75,.75))]
              for z,x,dx,dy in profile],IRON)
        pin(.045,.061*s,.003,.0072)
        loft([[(x+dx*a,dy*b,s*z) for a,b in ((-1,-.71),(-.69,-1),(.69,-1),(1,-.71),
               (1,.71),(.69,1),(-.69,1),(-1,.71))]
              for z,x,dx,dy in ((.021,.065,.012,.009),(.023,.064,.011,.0088),
                                (.025,.064,.0099,.0078))],BRASS)
    pin(.064,0,.0074,.0126)


def handle():
    lathe([(-.063,.012,.015),(-.049,.013,.016),(-.022,.0126,.0153),
           (.023,.0114,.0142),(.052,.012,.015)],BLACK)
    # Slight pitch and uneven thickness distinguish the overlapping leather.
    for i in range(11):
        start=-.055+.00942*i
        r=.0129-.00143*sin(pi*i/10)+rand(-.0004,.0004)
        rows=[]
        for off,dr in ((0,-.0007),(.0018,.0011),(.0077,.0014),(.0108,.0001)):
            rows.append([(start+off+.0023*cos(a),(r+dr)*cos(a),(r+.003+dr)*sin(a))
                         for a in (tau*k/16 for k in range(16))])
        loft(rows,WRAP)
    for x in (-.059,.05):
        lathe([(x-.006,.013,.017),(x-.004,.015,.018),(x+.004,.015,.018),
               (x+.006,.013,.016)],IRON)
        for d in (-.003,.003):
            lathe([(x+d-.00085,.0151,.0181),(x+d,.0156,.0186),
                   (x+d+.00085,.0151,.0181)],BRASS)
    lathe([(-.105,.004,.005),(-.099,.011,.013),(-.085,.018,.021),
           (-.076,.017,.018),(-.067,.012,.014),(-.063,.011,.012)],IRON,10)
    lathe([(-.088,.0171,.02),(-.085,.0188,.022),(-.083,.0183,.0218)],BRASS,10)
    lathe([(-.108,.003,.003),(-.105,.006,.006),(-.102,.006,.006)],BRASS)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.context.scene.unit_settings.system='METRIC'
    blade()
    guard()
    handle()
    mesh=bpy.data.meshes.new(NAME)
    mesh.from_pydata(verts,[],faces)
    for label,color,metal,rough in PALETTE:
        m=bpy.data.materials.new(label)
        m.diffuse_color=(*color,1)
        m.metallic=metal
        m.roughness=rough
        if not m.node_tree:
            m.use_nodes=True
        bs=m.node_tree.nodes.get('Principled BSDF')
        bs.inputs['Base Color'].default_value=(*color,1)
        bs.inputs['Roughness'].default_value=rough
        bs.inputs['Metallic'].default_value=metal
        mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index',slots)
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.normal_update()
    uv=bm.loops.layers.uv.new('UV0')
    for f in bm.faces:
        axis=max(range(3),key=lambda i:abs(f.normal[i]))
        for loop in f.loops:
            p=loop.vert.co
            loop[uv].uv=(p[(axis+1)%3]/2.4,p[(axis+2)%3]/2.4)
    bm.to_mesh(mesh)
    bm.free()
    assert not mesh.validate()
    obj=bpy.data.objects.new(NAME,mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active=obj
    obj.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(DIR/(NAME+'.fbx')),use_selection=True,
        object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',bake_anim=False)
    bpy.ops.wm.save_as_mainfile(filepath=str(DIR/'OutlawDagger.blend'),compress=True)


def review():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    def load(name):
        old=set(scene.objects)
        bpy.ops.import_scene.fbx(filepath=str(DIR/(name+'.fbx')))
        obj,=set(scene.objects)-old
        return obj
    dagger=load(NAME)
    assert dagger.location.length<.0001 and len(dagger.data.uv_layers)==1
    assert [m.name for m in dagger.data.materials]==[label for label,*_ in PALETTE]
    assert abs(dagger.dimensions.x-.462)<.0001
    print('Verified',NAME,dagger.dimensions[:],len(dagger.data.loop_triangles),'triangles')
    def rot(pitch,yaw,roll):
        return (Quaternion((0,0,1),-radians(yaw))@Quaternion((0,1,0),-radians(pitch))
                @Quaternion((1,0,0),radians(roll)))
    def tree(obj):
        return BVHTree.FromPolygons([obj.matrix_world@v.co for v in obj.data.vertices],
                                    [p.vertices[:] for p in obj.data.polygons],all_triangles=True)
    glove=load('SM_TravellerGloveB')
    dagger.location=(.022,-.031,-.322)
    dagger.rotation_mode='QUATERNION'
    dagger.rotation_quaternion=rot(-58,-124,54)
    bpy.context.view_layer.update()
    pairs=tree(dagger).overlap(tree(glove))
    contacts=[dagger.data.polygons[i].center.x for i,j in pairs]
    print('Grip contacts',len(pairs),min(contacts),max(contacts))
    assert min(contacts)>-.069 and max(contacts)<.054
    # Replay the current I=1 attack under the torso transform. A rigid
    # child keeps the grip offset unchanged as the elbow extends.
    offset=dagger.location.copy()
    mount=dagger.rotation_quaternion.copy()
    coat=load('SM_TravellerCoatDetail')
    coat.location.z=.923
    coat.hide_render=True
    bpy.context.view_layer.update()
    torso=tree(coat)
    for i in range(21):
        strike=i/20
        upper=rot(-7+82*strike,15*strike,12*(1-strike)-3)
        palm=upper@rot(18,0,0)
        elbow=V((0,.194,1.417))+upper@V((0,.049,-.251))
        dagger.location=elbow+palm@offset
        dagger.rotation_quaternion=palm@mount
        bpy.context.view_layer.update()
        assert not tree(dagger).overlap(torso),('coat contact',strike)
    print('Verified coat clearance across 21 arm extensions')
    dagger.location=offset
    dagger.rotation_quaternion=mount
    # Display a second copy in the striking grip beneath the free prop.
    hand=rot(75,15,-3)@rot(18,0,0)
    glove.rotation_mode='QUATERNION'
    glove.rotation_quaternion=hand
    glove.location=V((-.194,0,-.092))
    dagger.location=glove.location+hand@dagger.location
    dagger.rotation_quaternion=hand@dagger.rotation_quaternion
    second=dagger.copy()
    scene.collection.objects.link(second)
    second.location=(.082,.015,.104)
    second.rotation_quaternion=rot(0,0,14)
    scene.world=bpy.data.worlds.new('Grey')
    scene.world.color=(.21,.22,.245)
    def aim(data,loc):
        obj=bpy.data.objects.new(data.name,data)
        scene.collection.objects.link(obj)
        obj.location=loc
        obj.rotation_euler=(V((.22,0,0))-obj.location).to_track_quat('-Z','Y').to_euler()
        return obj
    scene.camera=aim(bpy.data.cameras.new('Study'),(.28,-1.14,.16))
    scene.camera.data.type='ORTHO'
    scene.camera.data.ortho_scale=.723
    for loc,power in (((.27,-.44,.51),7),((.19,.07,-.24),4),((-.13,.12,.35),6)):
        data=bpy.data.lights.new('Softbox','AREA')
        data.energy=power
        data.size=.41
        aim(data,loc)
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=6
    scene.render.threads_mode='FIXED'
    scene.render.threads=2
    scene.render.resolution_x=986
    scene.render.resolution_y=534
    scene.render.resolution_percentage=100
    scene.render.filepath=str(DIR/'OutlawDagger.png')
    bpy.ops.render.render(write_still=True)


if __name__=='__main__':
    build()
    review()
