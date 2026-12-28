"""Blender 5.3 -b -t 2 -P ram_trot.py. In-place trot, +X, 90 cm/cycle at 1.5 m/s."""
from math import pi, cos, sin, sqrt, radians, degrees
from pathlib import Path
import bpy
import numpy as np
from mathutils import Matrix, Vector
from mathutils.kdtree import KDTree

directory = Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(directory/'RamRig.blend'))
bpy.context.preferences.filepaths.save_version = 0
scene = bpy.context.scene
scene.render.threads_mode = 'FIXED'
scene.render.threads = 2
rig = scene.objects['RamRig']
mesh = scene.objects['SK_Ram']
rest = {b.name:b.head_local.copy() for b in rig.data.bones}
legs = [(top+side,mid+side,toe+side,sign,offset) for top,mid,toe,sign in
        [('Fore','Knee','Hoof',1),('Hind','Hock','Heel',-1)]
        for side,offset in [('L',0 if sign==1 else .5),('R',.5 if sign==1 else 0)]]
period = 36
stride = .9
scene.frame_start,scene.frame_end = 1,period
scene.render.fps,scene.render.fps_base = 60,1.
scene.timeline_markers.new('ForeL + HindR contact',frame=1)
scene.timeline_markers.new('ForeR + HindL contact',frame=1+period//2)
scene['advance_metres_per_cycle'] = stride
rig.show_in_front = False
rig.hide_render = True
rig.data.display_type = 'STICK'
def turn(angle,axis='Y'):
    return Matrix.Rotation(radians(angle),3,axis)

def place(key,pos,delta,frame):
    bone = rig.pose.bones[key]
    bind = rig.data.bones[key].matrix_local.to_3x3()
    bone.matrix = Matrix.Translation(pos) @ delta.to_4x4() @ bind.to_4x4()
    for path in ('location','rotation_quaternion'):
        bone.keyframe_insert(data_path=path,frame=frame,group=key)

# Each planted toe moves back at advance speed. Match both endpoint
# velocities on the recovery arc. Ease vertical velocity to zero at contact.
def solve(frame):
    phase = (frame-1)/period
    beat = cos(4*pi*phase)
    bob = Vector((0,0,-.017-.013*beat))
    neck = rest['Neck']
    nod = turn(4-2.6*beat) @ turn(1.3*sin(2*pi*phase),'Z')
    place('Spine',rest['Spine']+bob,turn(.8*sin(2*pi*phase),'X'),frame)
    place('Neck',neck+bob,nod,frame)
    place('Head',neck+bob+nod@(rest['Head']-neck),nod@turn(1.5*beat),frame)
    for top,mid,toe,sign,offset in legs:
        h,k,f = rest[top],rest[mid],rest[toe]
        t = (phase+offset)%1
        u = max(0.,2*t-1.)
        swing = sin(pi*u)**2
        track = .25-t+u*u*(3.-2.*u)
        foot = f+Vector((stride*track+.77*(h.x-f.x),0,.095*swing))
        hip = h+bob+Vector((.035*cos(2*pi*t),0,0))
        a,b = (k-h).length,(f-k).length
        # Fold shoulder into the stride before the chain straightens.
        deficit = (foot-hip).length-(a+b-.004)
        hip.z -= .5*(deficit+sqrt(deficit*deficit+.008**2))
        reach = (foot-hip).length
        axis = (foot-hip).normalized()
        pole = Vector((sign,0,0))
        bend = (pole-axis*axis.dot(pole)).normalized()
        d = (a*a-b*b+reach*reach)/(2*reach)
        joint = hip+d*axis+sqrt(max(0,a*a-d*d))*bend
        place(top,hip,(k-h).rotation_difference(joint-hip).to_matrix(),frame)
        place(mid,joint,(f-k).rotation_difference(foot-joint).to_matrix(),frame)
        place(toe,foot,turn(17*swing*cos(pi*u)),frame)

def positions(data):
    out = np.empty(len(data.vertices)*3,dtype=np.float32)
    data.vertices.foreach_get('co',out)
    return out.reshape(-1,3).astype(np.float64)

def skin():
    return positions(mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()).data)

# Compare the original bind mesh with the neutral evaluated skin. Pair nearby
# vertices at the joins of the toe caps and coronets for a deformation check.
bind = positions(mesh.data)
neutral = np.linalg.norm(bind-skin(),axis=1).max()
assert neutral<1e-5
print('Neutral skin deviation (mm)',1000*neutral)
soles = {}
for _,_,toe,_,_ in legs:
    index = mesh.vertex_groups[toe].index
    soles[toe] = [v.index for v in mesh.data.vertices if v.co.z<.0001 and
                  any(w.group==index for w in v.groups)]
    assert soles[toe]
caps,coronets = set(),set()
for poly in mesh.data.polygons:
    if .045<poly.center.z<.118:
        (caps if poly.material_index==2 else coronets).update(poly.vertices)
tree = KDTree(len(coronets))
for i in coronets:
    tree.insert(bind[i],i)
tree.balance()
joins=[]
for i in caps:
    _,j,dist=tree.find(bind[i])
    if dist<.015:
        joins.append((i,j))
assert joins
i1,i2 = np.array(joins).T
for frame in range(1,period+2):
    solve(frame)
action = rig.animation_data.action
action.name = 'Ram_Trot_90cm'
action.use_fake_user = True
action.use_frame_range = True
action.frame_start,action.frame_end = 1,period+1
action.use_cyclic = True
for layer in action.layers:
    for strip in layer.strips:
        for bag in strip.channelbags:
            for curve in bag.fcurves:
                for p in curve.keyframe_points:
                    p.interpolation = 'LINEAR'
                curve.modifiers.new('CYCLES')

def check():
    drift = ground = lift = seam = 0.
    angles = {'Fore':[],'Hind':[]}
    max_len_err = 0.
    for tick in range(2*period+1):
        scene.frame_set(1+tick//2,subframe=.5*(tick%2))
        phase = tick/(2*period)
        xyz = skin()
        if tick==0:
            initial = xyz
        seam = max(seam,np.abs(np.linalg.norm(xyz[i1]-xyz[i2],axis=1)-
                               np.linalg.norm(bind[i1]-bind[i2],axis=1)).max())
        for top,mid,toe,sign,offset in legs:
            t = (phase+offset)%1
            sample = xyz[soles[toe]]-bind[soles[toe]]
            lift = max(lift,sample[:,2].mean())
            ground = min(ground,sample[:,2].min())
            if t<=.5:
                world = sample[:,0]+stride*(t-.25)-.77*(rest[top].x-rest[toe].x)
                drift = max(drift,np.abs(world).max(),np.abs(sample[:,2]).max())
            h,k,f = [rig.pose.bones[key].head for key in (top,mid,toe)]
            angle = degrees((k-h).angle(f-k))
            angles[top[:-1]].append(angle)
            a,b = (rest[mid]-rest[top]).length,(rest[toe]-rest[mid]).length
            max_len_err = max(max_len_err,abs((h-k).length-a),abs((k-f).length-b))
            assert sign*(k.x-h.x-(f.x-h.x)*(k.z-h.z)/(f.z-h.z))>0
    loop = np.linalg.norm(initial-xyz,axis=1).max()
    print('Bend range degrees',[(k,min(v),max(v)) for k,v in angles.items()])
    print('mm drift ground lift seam maxLinkError loop',*[round(float(x)*1000,5)
          for x in (drift,ground,lift,seam,max_len_err,loop)],'join pairs',len(joins))
    assert drift<.0001 and ground>-.0001 and loop<.0001 and seam<.001
    assert max_len_err<.003 and .094<lift<.096

check()
scene.frame_set(10)
bpy.ops.wm.save_as_mainfile(filepath=str(directory/'RamTrot.blend'),compress=True)
