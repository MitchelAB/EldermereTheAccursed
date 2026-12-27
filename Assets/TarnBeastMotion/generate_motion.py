"""Rig the original BeastRevision without rebuilding or changing its mesh.
Blender 5.3 -b -t 2 --python-exit-code 1 -P generate_motion.py
"""
from pathlib import Path
from math import sin, cos, pi, sqrt
import bpy
from mathutils import Vector, Matrix, Quaternion

DIR = Path(__file__).resolve().parent
FPS = 30
CLIPS = {'Idle': 96, 'Run': 18, 'Attack': 33}
SIDES = [(-1, '_R'), (1, '_L')]
P = {}
LINKS = {}


def joint(name, xyz, parent=None):
    P[name] = Vector(xyz)
    LINKS[name] = parent


joint('root',(0,0,0))
joint('pelvis',(-.19,0,.73),'root')
joint('spine',(-.15,0,.91),'pelvis')
joint('chest',(-.086,0,1.19),'spine')
joint('neck',(.033,0,1.452),'chest')
joint('head',(.303,0,1.456),'neck')
joint('jaw',(.394,0,1.395),'head')
for s, side in SIDES:
    f,u = s*.105, s*.087
    joint('thigh'+side,(-.214,s*.14,.736),'pelvis')
    joint('shin'+side,(-.002+f,s*.23,.518),'thigh'+side)
    joint('hock'+side,(-.316+f,s*.25,.299),'shin'+side)
    joint('foot'+side,(-.168+f,s*.267,.067),'hock'+side)
    joint('arm'+side,(-.044,s*.271,1.394),'chest')
    joint('forearm'+side,(-.117,s*.463,1.02),'arm'+side)
    joint('hand'+side,(.172+u,s*.537,.728),'forearm'+side)


def skin(mesh, rig):
    # The source generator joins sweep rings in anatomical order. Bind entire
    # teeth, scutes and talons rigidly, feather muscle rings across joints.
    groups = {k: mesh.vertex_groups.new(name=k) for k in P}
    cursor = 0
    def rows(n,*assignments):
        nonlocal cursor
        for spec in assignments:
            weights = {spec:1.} if isinstance(spec,str) else spec
            for k,w in weights.items():
                groups[k].add(list(range(cursor,cursor+n)),w,'REPLACE')
            cursor += n

    assert len(mesh.data.vertices)==11196 and len(mesh.data.loop_triangles)==20600
    rows(26,'pelvis','pelvis',{'pelvis':.68,'spine':.32},'spine',
         {'spine':.62,'chest':.38},'chest','chest','chest','chest')
    rows(22,'chest',{'chest':.55,'neck':.45},'neck','neck','head')
    rows(21,'neck','neck','neck','chest','chest','chest','chest','chest')
    for s,side in SIDES:
        thigh,shin,hock,foot,arm,fore,hand = [n+side for n in
            ('thigh','shin','hock','foot','arm','forearm','hand')]
        hip = {'pelvis':.55,thigh:.45}
        knee = {thigh:.48,shin:.52}
        elbow = {arm:.47,fore:.53}
        wrist = {fore:.56,hand:.44}
        rows(13,hip,thigh,thigh,knee,shin,{shin:.55,hock:.45},hock,hock,foot)
        rows(13,hip,thigh,knee)
        rows(21,shin)
        rows(52+4*(32+21),foot)
        rows(17,'chest',{'chest':.25,arm:.75},arm,arm,elbow,fore,fore,wrist,hand)
        rows(13,arm,arm,elbow,elbow,fore,fore,wrist,hand,hand)
        rows(4*(36+21)+27+21,hand)
        rows(5*32,'chest')
        rows(7*21+67*21,'chest')
        rows(16*21,fore)
        rows(45*21,thigh)
        rows(24*21,arm)
        rows(4*36,'chest')
        rows(21,shin)
    rows(72+84+30,'head')
    rows(48,'jaw')
    for s,side in SIDES:
        rows(65,'jaw')
        rows(65+39+27+63,'head')
        for i in range(8):
            rows(21,'head')
            if i<7:
                rows(21,'jaw')
    assert cursor==len(mesh.data.vertices)
    assert all(1<=len(v.groups)<=2 and abs(sum(g.weight for g in v.groups)-1)<1e-5 for v in mesh.data.vertices)
    mesh.parent = rig
    mesh.modifiers.new('Skin','ARMATURE').object = rig


def make_rig():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    src = DIR.parent/'BeastRevision'/'BeastRevision.blend'
    with bpy.data.libraries.load(str(src)) as (_, data):
        data.objects=['SM_BeastRevision']
    mesh = data.objects[0]
    mesh.name=mesh.data.name='SK_TarnBeast'
    scene=bpy.context.scene
    scene.collection.objects.link(mesh)
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.render.fps=FPS
    mesh.data.transform(Matrix.Scale(100,4))
    mesh.data.update()
    bpy.ops.object.armature_add(enter_editmode=True)
    rig=bpy.context.object
    rig.name='Armature'
    rig.data.name='TarnBeast'
    bones=rig.data.edit_bones
    bones.remove(bones[0])
    for name,pt in P.items():
        bone=bones.new(name)
        bone.head=pt*100
        child=next((k for k in P if LINKS[k]==name),None)
        tail=P[child] if child else pt+Vector((.13,0,0))
        if name.startswith('hand'):
            tail=pt+Vector((.08,0,-.16))
        if name=='jaw':
            tail=Vector((.76,0,1.14))
        if name=='root':
            tail=Vector((0,0,.18))
        bone.tail=tail*100
        if LINKS[name]:
            bone.parent=bones[LINKS[name]]
    bpy.ops.object.mode_set(mode='OBJECT')
    skin(mesh,rig)
    rig.show_in_front=False
    rig.data.display_type='STICK'
    return mesh,rig


def arc(x=0,y=0,z=0):
    return Quaternion((0,0,1),z) @ Quaternion((0,1,0),y) @ Quaternion((1,0,0),x)


def pose(clip,t):
    # All calculations in metres. Store global rotations relative to bind.
    world={}
    def put(k,r,point=None):
        if point is None:
            parent=LINKS[k]
            base,rot=world[parent]
            point=base+rot@(P[k]-P[parent])
        world[k]=(point,r)

    put('root',arc(),P['root'])
    phase=2*pi*t
    wave=sin(phase)
    run=clip=='Run'
    idle=clip=='Idle'
    def pulse(start,peak,end):
        if not start<t<end:
            return 0.
        u=(t-start)/(peak-start) if t<=peak else (end-t)/(end-peak)
        return u*u*(3-2*u)
    wind=pulse(0,8/33,12/33) if clip=='Attack' else 0.
    hit=pulse(8/33,12/33,24/33) if clip=='Attack' else 0.
    drag=pulse(12/33,17/33,1.) if clip=='Attack' else 0.
    breath=.014*wave if idle else 0.
    sway=.033*wave if run else .009*wave if idle else -.046*wind+.028*hit
    fall=-.047-.042*sin(2*phase) if run else breath-.105*wind-.073*hit-.046*drag
    yaw=.17*cos(phase) if run else .022*wave if idle else -.14*wind+.17*hit
    put('pelvis',arc(-sway*1.45,0,yaw),P['pelvis']+Vector((.105*hit-.075*wind,sway,fall)))
    lean=(.15+.038*sin(2*phase+.8)) if run else -breath*2-.116*wind+.46*hit+.19*drag
    turn=-yaw*.86 if run else yaw*1.82
    put('spine',arc(-sway,lean*.53,turn*.32))
    put('chest',arc(sway,lean,turn))
    sniff=.07*sin(2*phase) if idle else .024*wave
    put('neck',arc(sway*.5,lean*.55+sniff,turn*.6))
    put('head',arc(.048*wave,.051*wave-.19*wind+.045*hit,turn*.28+(.13*wave if idle else 0)))
    put('jaw',world['head'][1] @ arc(y=.047*wave+.34*wind-.137*hit+.104*drag))

    for s,side in SIDES:
        thigh,shin,hock,foot,arm,fore,hand=[n+side for n in
            ('thigh','shin','hock','foot','arm','forearm','hand')]
        swing=s*cos(phase) if run else 0
        reach=.54*swing-.95*hit-.35*drag+(.62 if s<0 else -.14)*wind
        put(arm,arc(-s*(.16*wind+.19*hit),reach,turn+.12*s*wind))
        put(fore,arc(-s*.05*hit,.31*swing-.68*hit-.36*wind-.29*drag,turn*.42-.28*s*hit))
        put(hand,arc(0,.19*swing-1.12*hit-.33*wind-.61*drag,turn*.39-.22*s*hit))
        ankle=P[foot].copy()
        if run:
            # Constant-speed stance, then a lifted return arc.
            u=(t+(.5 if s<0 else 0))%1
            stance=.38
            travel=2.65*CLIPS['Run']/FPS
            v=max(0.,(u-stance)/(1-stance))
            ankle.x=-.15+travel*(stance*.5-u+v*v*(3.-2.*v))
            ankle.z+=.158*sin(pi*v)**2
        hip=world['pelvis'][0]+world['pelvis'][1]@(P[thigh]-P['pelvis'])
        heelrot=arc(y=(-.17*swing if run else .15*wind-.08*hit))
        heel=ankle+heelrot@(P[hock]-P[foot])
        # Analytical knee pole keeps the digitigrade hock behind the toes.
        line=heel-hip
        length=line.length
        a=(P[shin]-P[thigh]).length
        b=(P[hock]-P[shin]).length
        assert abs(a-b)<length<a+b,(clip,t,side,length,a+b)
        along=(length*length+a*a-b*b)/(2*length)
        axis=line.normalized()
        pole=Vector((1,s*.17,0))
        pole=(pole-axis*pole.dot(axis)).normalized()
        knee=hip+axis*along+pole*sqrt(a*a-along*along)
        put(thigh,(P[shin]-P[thigh]).rotation_difference(knee-hip))
        put(shin,(P[hock]-P[shin]).rotation_difference(heel-knee))
        put(hock,heelrot)
        put(foot,arc())
        assert (world[foot][0]-ankle).length<1e-5
    return world


def animate(rig,clip,count):
    scene=bpy.context.scene
    scene.frame_start=1
    scene.frame_end=count+1
    action=bpy.data.actions.new('AN_TarnBeast_'+clip)
    action.use_fake_user=True
    rig.animation_data_create().action=action
    first={}
    for i in range(count+1):
        scene.frame_set(i+1)
        world=pose(clip,i/count)
        for name,(loc,rot) in world.items():
            bone=rig.pose.bones[name]
            rest=bone.bone.matrix_local.to_quaternion()
            parent=LINKS[name]
            local=world[parent][1].inverted() @ rot if parent else rot
            q=rest.inverted() @ local @ rest
            if q.w<0:
                q.negate()
            bone.rotation_quaternion=q
            bone.keyframe_insert('rotation_quaternion',frame=i+1,group=name)
            if name=='pelvis':
                bone.location=rest.inverted()@((loc-P[name])*100)
                bone.keyframe_insert('location',frame=i+1,group=name)
        bpy.context.view_layer.update()
        for name,bone in rig.pose.bones.items():
            assert (bone.head-world[name][0]*100).length<.001,(name,bone.head,world[name])
            if not i:
                first[name]=bone.head.copy()
            if i==count:
                assert (first[name]-bone.head).length<.001
    scene.frame_set(1)
    return action


def export(name,animation):
    bpy.ops.export_scene.fbx(filepath=str(DIR/(name+'.fbx')),use_selection=True,
        object_types={'ARMATURE','MESH'},axis_forward='-Y',axis_up='Z',
        apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',add_leaf_bones=False,
        mesh_smooth_type='FACE',bake_anim=animation,bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0.)


def build():
    mesh,rig=make_rig()
    mesh.select_set(True)
    export('SK_TarnBeast',False)
    # Include the skinned bind pose in each file. Without a mesh the FBX
    # reader takes the first animation sample as the reference skeleton.
    for clip,count in CLIPS.items():
        action=animate(rig,clip,count)
        export(action.name,True)
    rig.animation_data.action=bpy.data.actions['AN_TarnBeast_Idle']
    bpy.context.scene.frame_end=CLIPS['Idle']+1
    bpy.context.scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(DIR/'TarnBeastMotion.blend'),compress=True)


if __name__=='__main__':
    build()
