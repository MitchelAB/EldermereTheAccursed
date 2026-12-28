"""Optional sleeve candidates. Blender 5.3 -b -t 2 -P sleeve_detail.py.
Use the original traveller shoulder pivots and single GraveCloth slot.
"""
from pathlib import Path
from math import cos,sin,pi,tau,exp,radians
import sys
import bpy
import bmesh
from mathutils import Vector,Quaternion
from mathutils.bvhtree import BVHTree

DIR=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(DIR))
from clothing_detail import lens,cord,verts,faces,slots,import_part,PIVOT

SIDES=(('A',-1),('B',1))
# The profile is measured up the arm relative to its shoulder socket.
# The inner and outer lip turn back on themselves below the elbow.
PROFILE=[(-.253,.049,.057,.052),(-.278,.049,.062,.056),
         (-.285,.049,.068,.063),(-.281,.049,.074,.067),
         (-.274,.049,.073,.068),(-.269,.049,.070,.066),
         (-.241,.048,.069,.065),(-.236,.047,.074,.068),
         (-.231,.046,.073,.067),(-.227,.046,.066,.063),
         (-.214,.044,.079,.072),(-.192,.042,.082,.073),
         (-.157,.039,.078,.066),(-.108,.03,.079,.067),
         (-.055,.019,.086,.073),(-.016,.009,.091,.076),
         (.012,.002,.087,.072),(.036,-.005,.079,.064),
         (.056,-.012,.066,.049),(.068,-.014,.047,.033),
         (.073,-.015,.024,.013)]


def section(t):
    i=min(len(PROFILE)-2,int(t))
    u=t-i
    a,b,c,d=(PROFILE[max(0,min(len(PROFILE)-1,j))] for j in range(i-1,i+3))
    return [y+.5*u*((z-x)+u*((2*x-5*y+4*z-w)+u*(3*(y-z)+w-x)))
            for x,y,z,w in zip(a,b,c,d)]


def cloth(side,t,a,lift=0):
    h,centre,depth,width=section(t)
    outside=sin(a)
    # Wear localised to the lower binding, and tension lines at the elbow.
    if t<9:
        wear=.0009*sin(a*11+side)+.00063*cos(a*23+side)
        wear-=.0028*exp(-((a-1.3-.14*side)/.086)**2)
        h+=min((h+.285)*.24,.005)*sin(a+.38*side)
        fold=wear*(.5+.5*cos(t*.43))+.0011*sin(3*a+t*.41)
    else:
        elbow=exp(-((h+.191)/.076)**2)
        shoulder=exp(-((h+.022)/.049)**2)
        drape=.0034*sin(a*8+4*h+side)+.0017*sin(a*15-9*h)
        compression=.006*sin(h*136+2.4*outside+.65*side)+.0027*sin(h*222-3*a)
        tension=.0031*sin(13*a+17*h+side)+.0021*cos(105*h-3*outside)
        fold=(drape+elbow*compression+shoulder*tension)*min(1.,(20-t)*.55,(t-9)*1.1)
    # Flatten the inner head of each sleeve beneath the turning hood.
    y=centre+(width+fold+lift)*outside
    weight=max(0,min(1,(h+.016)/.043))
    y+=max(0,-y-.021)*.84*weight*weight*(3-2*weight)
    return Vector(((depth+fold+lift)*cos(a),side*y,h))


def tailor(side):
    # Dense cuff rings preserve the lip. Long upper panels follow the arm.
    ring=lambda t:[cloth(side,t,tau*i/64) for i in range(64)]
    lens([ring(i/3) for i in range(61)],0)
    for t in (4.22,6.76):
        cord([cloth(side,t,tau*j/64,.00045) for j in range(65)],.00134,0)
    # Uneven hand stitches and a raised outer seam running into the cuff.
    for i in range(38):
        if (i+side)%19!=0:
            cord([cloth(side,5.27+.055*sin(3*i),tau*(i+u)/38,.0014)
                  for u in (.06,.35,.67)],.00094,0,5)
    for offset in (-.034,.034):
        cord([cloth(side,9+9*i/54,1.16+.18*sin(i*.058)+offset,.0006)
              for i in range(55)],.00152,0,6)
    # Small darned patch on one outer elbow. Matched wool catches the light.
    if side<0:
        def patch(t,a,pad=.002):
            return cloth(side,10.62+t*1.22,.42+a*.69,pad)
        panel=[]
        for i in range(13):
            u=i/12
            panel.append([patch(u,j/10) for j in range(11)]+
                         [patch(u,j/10,-.004) for j in reversed(range(11))])
        lens(panel,0)
        for j in (0,1):
            cord([patch(j,k/12) for k in range(13)],.0014,0)
            cord([patch(k/12,j) for k in range(13)],.0014,0)
            for i in range(7):
                cord([patch(j-.077,i/7+.027),patch(j+.084,i/7+.073)],.00097,0,5)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.context.scene.unit_settings.system='METRIC'
    material=bpy.data.materials.new('GraveCloth')
    material.diffuse_color=(.058,.067,.081,1)
    if not material.node_tree:
        material.use_nodes=True
    bs=material.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=material.diffuse_color
    bs.inputs['Roughness'].default_value=.85
    for key,s in SIDES:
        name='SM_TravellerSleeve'+key+'Detail'
        tailor(s)
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata(verts,[],faces)
        mesh.materials.append(material)
        verts.clear()
        faces.clear()
        slots.clear()
        bm=bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        bmesh.ops.triangulate(bm,faces=list(bm.faces))
        bm.normal_update()
        uv=bm.loops.layers.uv.new('UV0')
        for face in bm.faces:
            face.smooth=True
            axis=max(range(3),key=lambda i:abs(face.normal[i]))
            for loop in face.loops:
                co=loop.vert.co
                loop[uv].uv=co[(axis+1)%3]/2.4,co[(axis+2)%3]/2.4
        bm.to_mesh(mesh)
        bm.free()
        assert not mesh.validate()
        obj=bpy.data.objects.new(name,mesh)
        bpy.context.collection.objects.link(obj)
        bpy.ops.object.select_all(action='DESELECT')
        obj.select_set(True)
        bpy.context.view_layer.objects.active=obj
        bpy.ops.export_scene.fbx(filepath=str(DIR/(name+'.fbx')),use_selection=True,
            object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
            axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',bake_anim=False)
        obj.location=(0,.194*s,1.417)
    bpy.ops.wm.save_as_mainfile(filepath=str(DIR/'SleeveDetail.blend'),compress=True)


def surface(obj):
    return BVHTree.FromPolygons([obj.matrix_world@v.co for v in obj.data.vertices],
                                [p.vertices[:] for p in obj.data.polygons],all_triangles=True)


def review():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    coat=import_part('TravellerCoatDetail')
    coat.location.z=PIVOT
    head=import_part('GuideHead')
    head.location.z=PIVOT+.575
    head.rotation_euler.y=.087
    for key,s in SIDES:
        old=import_part('TravellerSleeve'+key)
        sleeve=import_part('TravellerSleeve'+key+'Detail')
        assert old.location.length<.0001 and sleeve.location.length<.0001
        assert len(sleeve.data.uv_layers)==1
        for o in (old,sleeve):
            assert [m.name.split('.')[0] for m in o.data.materials]==['GraveCloth']
        for end in (min,max):
            assert abs(end(p[2] for p in old.bound_box)-end(p[2] for p in sleeve.bound_box))<.0001
        old.hide_render=True
        sleeve.location=(0,.194*s,PIVOT+.494)
        sleeve.rotation_euler=(s*.052,.122,0)
        glove=import_part('TravellerGlove'+key)
        glove.location=sleeve.location+sleeve.rotation_euler.to_matrix()@Vector((0,s*.049,-.251))
        glove.rotation_euler=(s*.052,-.19,0)
        bpy.context.view_layer.update()
        tree=surface(sleeve)
        assert tree.overlap(surface(coat)) and tree.overlap(surface(glove))
        assert not tree.overlap(surface(head))
        print('Verified neutral connections, pivot, UV, slot',key,
              sleeve.dimensions[:],len(sleeve.data.loop_triangles),'triangles')
    scene.world=bpy.data.worlds.new('Slate')
    scene.world.color=(.162,.181,.203)
    def aim(data,p):
        obj=bpy.data.objects.new(data.name,data)
        scene.collection.objects.link(obj)
        obj.location=p
        obj.rotation_euler=(Vector((.036,0,1.258))-obj.location).to_track_quat('-Z','Y').to_euler()
        return obj
    scene.camera=aim(bpy.data.cameras.new('Shoulder fit'),(1.515,-.923,1.418))
    scene.camera.data.lens=64
    for p,energy,color in (((1.17,-.95,2.14),58,(1,.83,.64)),
                           ((.65,.87,1.49),19,(.65,.83,1)),((-.53,.42,2.1),39,(1,.9,.8))):
        source=bpy.data.lights.new('Softbox','AREA')
        source.size=.74
        source.energy=energy
        source.color=color
        aim(source,p)
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=5
    scene.render.threads_mode='FIXED'
    scene.render.threads=2
    scene.render.resolution_x=764
    scene.render.resolution_y=720
    scene.render.resolution_percentage=100
    scene.render.filepath=str(DIR/'SleeveDetail.png')
    bpy.ops.render.render(write_still=True)


def animated_fit():
    """Sample VillagePerformance.cpp in the moving torso frame.

    Pitch and yaw of the body and movement of its pelvis affect every part
    together, so remove that common transform to compare joint fit directly.
    """
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    coat=import_part('TravellerCoatDetail')
    coat.location.z=PIVOT
    heads=[import_part(key+'Head') for key in ('Guide','Outlaw')]
    for head in heads:
        head.location.z=PIVOT+.575
    arms=[(import_part('TravellerSleeve'+key+'Detail'),import_part('TravellerGlove'+key))
          for key,s in SIDES]
    def rot(pitch,yaw,roll):
        return (Quaternion((0,0,1),-radians(yaw)) @ Quaternion((0,1,0),-radians(pitch))
                @ Quaternion((1,0,0),radians(roll)))
    def move(obj,rotation):
        obj.rotation_mode='QUATERNION'
        obj.rotation_quaternion=rotation
    def pose(threat=False,t=-1.,phase=0.,weight=0.,clock=0.,fall_roll=-24):
        def ramp(a,b):
            k=max(0,min(1,(t-a)/(b-a)))
            return k*k*(3-2*k)
        fall=ramp(5.23,6.43) if threat else ramp(2.15,2.93)
        strike=ramp(1.22,1.93)*(1-ramp(2.04,2.54)) if threat else 0.
        guard=(ramp(2.57,3.8)*(1-ramp(5.15,5.48)) if threat
               else ramp(.25,1.41)*(1-ramp(2.05,2.68)))
        breath=sin(clock*2.55)*(1-fall)
        look=max(0,min(1,(sin(1.46*clock)-.3)/.6))
        glance=weight*look*look*(3-2*look) if not threat and t<0 else 0.
        head=heads[int(threat)]
        move(head,rot(-5+breath-14*fall+4*guard,
                      6*sin(clock*1.4)*(1-weight)*(1-fall)-43*glance,2*glance))
        for i,(sleeve,glove) in enumerate(arms):
            # UE flips Blender Y at import. Restore the sign after rotation.
            s=-SIDES[i][1]
            p=(phase+.5*i)%1.
            v=max(0.,2*p-1)
            step=weight*(38.5-154*p if p<.5 else -38.5+77*v*v*(3-2*v))
            reach=82*strike+30*guard if i else 12*guard-18*strike
            arm=rot(-step*.57-7+reach,-s*15*strike,s*(3+fall_roll*fall))
            sleeve.location=(0,-.194*s,PIVOT+.494)
            move(sleeve,arm)
            glove.location=sleeve.location+arm@Vector((0,-.049*s,-.251))
            move(glove,arm@rot(18+39*guard+19*fall,-s*16*guard,0))
        bpy.context.view_layer.update()
        return [coat,head,*[o for pair in arms for o in pair]]

    bpy.context.view_layer.update()
    torso=surface(coat)
    def test():
        samples=[(False,-1.,i/20,1.,i/20*1.54/1.85) for i in range(20)]
        samples.extend((threat,t,0.,0.,t) for threat,n in ((False,30),(True,65))
                       for t in (i/10 for i in range(n+1)))
        samples.extend([(True,1.93,0,0,1.93),(False,1.41,0,0,1.41)])
        hits=[]
        coords=[]
        for args in samples:
            _,head,*_=pose(*args)
            hood=surface(head)
            for i,(sleeve,glove) in enumerate(arms):
                sleeve_tree=surface(sleeve)
                assert sleeve_tree.overlap(torso),('shoulder gap',args,i)
                assert sleeve_tree.overlap(surface(glove)),('elbow gap',args,i)
                over=sleeve_tree.overlap(hood)
                if over:
                    hits.append((i,args[0],args[1]))
                    coords.extend(sleeve.data.polygons[j].center.copy() for j,k in over)
        if coords:
            print('Overlap zone',[(min(v[i] for v in coords),max(v[i] for v in coords)) for i in range(3)])
        print('Samples',len(samples),'shoulder/elbow pairs',len(samples)*2,'head contacts',hits)
        assert not hits
    if '--fall' in sys.argv:
        for roll in (24,-24):
            for threat,t in ((False,2.93),(True,6.43)):
                pose(threat,t,0.,0.,t,roll)
                for sleeve,glove in arms:
                    print('Threat',threat,'roll',roll,'elbow Y',round(glove.location.y*100,2),
                          'glove/torso contacts',len(surface(glove).overlap(torso)),
                          'sleeve/coat contacts',len(surface(sleeve).overlap(torso)))
    if '--test' in sys.argv:
        test()
    if '--poses' not in sys.argv:
        return
    # Separate copies keep the original active pieces out of the contact sheet.
    for o in scene.objects:
        o.hide_render=True
    cases=[(False,-1.,0.,1.,.66),(False,1.55,0.,0.,1.55),
           (True,1.96,0.,0.,1.96),(True,4.,0.,0.,4.),(False,2.93,0.,0.,2.93)]
    if '--fall' in sys.argv:
        cases=[(False,2.93,0.,0.,2.93,24),(False,2.93,0.,0.,2.93,-24),
               (True,6.43,0.,0.,6.43,24),(True,6.43,0.,0.,6.43,-24)]
    for column,sample in enumerate(cases):
        orientation=Quaternion((0,0,1),(.41,-.46,-.88,-.25,.36)[column])
        if '--fall' in sys.argv:
            orientation=Quaternion((0,0,1),.21)
        for obj in pose(*sample):
            dup=obj.copy()
            scene.collection.objects.link(dup)
            dup.hide_render=False
            spacing=1.12 if '--fall' in sys.argv else .886
            dup.location=orientation@obj.location+Vector((0,(column-(len(cases)-1)*.5)*spacing,0))
            move(dup,orientation@obj.matrix_world.to_quaternion())
    scene.world=bpy.data.worlds.new('Slate')
    scene.world.color=(.187,.193,.215)
    def aim(data,p):
        obj=bpy.data.objects.new(data.name,data)
        scene.collection.objects.link(obj)
        obj.location=p
        obj.rotation_euler=(Vector((0,0,1.231))-obj.location).to_track_quat('-Z','Y').to_euler()
        return obj
    scene.camera=aim(bpy.data.cameras.new('Torso fit'),(7,0,1.88))
    scene.camera.data.type='ORTHO'
    scene.camera.data.ortho_scale=4.51
    for loc,w in (((2,-1.32,3.56),250),((.87,2,1.94),82),((-.94,0,2.21),144)):
        source=bpy.data.lights.new('Softbox','AREA')
        source.size=3.
        source.energy=w
        aim(source,loc)
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=5
    scene.render.threads_mode='FIXED'
    scene.render.threads=2
    scene.render.resolution_x=1710
    scene.render.resolution_y=493
    scene.render.resolution_percentage=100
    scene.render.filepath=str(DIR/('SleeveFall.png' if '--fall' in sys.argv else 'SleevePoses.png'))
    bpy.ops.render.render(write_still=True)


if __name__=='__main__':
    if '--reuse' not in sys.argv:
        build()
        if '--quick' not in sys.argv:
            review()
    if '--poses' in sys.argv or '--test' in sys.argv:
        animated_fit()
