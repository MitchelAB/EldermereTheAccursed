"""Bake and validate an in-place Mistwood spider loop. No FBX or rig writes.
blender -b -t 2 --python-exit-code 1 -P Assets/VillageKit/spider_skitter.py
"""
from pathlib import Path
from math import sin, cos, tau, pi, sqrt
from itertools import combinations
import sys
import bpy
from mathutils import Vector, Quaternion
from mathutils.bvhtree import BVHTree

ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT))
sys.dont_write_bytecode=True
from spider_rig import anatomy

CYCLE=1.06
COUNT=56
STANCE=30/COUNT
FPS=120
FILE=ROOT/'SpiderSkitter.blend'
V=Vector


def phase(i,u):
    return (u+.5*((i%2)^(i//4))+(i%4)/56)%1


def pose(rig,u):
    def rest(name):
        return rig.data.bones[name].head_local
    def key(name,p,q):
        bone=rig.pose.bones[name]
        bind=bone.bone.matrix_local.to_quaternion()
        bone.location=bind.inverted()@(p-rest(name))
        bone.rotation_quaternion=bind.inverted()@q@bind
        bone.keyframe_insert('location',group=name)
        bone.keyframe_insert('rotation_quaternion',group=name)
    bob=V((0,.014*sin(tau*u),-.022*cos(2*tau*u)))
    key('Spine',rest('Spine')+bob,Quaternion((1,0,0),.019*sin(tau*u)))
    key('Head',rest('Head')+bob,Quaternion((0,1,0),.027*cos(2*tau*u+.31)))
    for i in range(8):
        names=[part+str(i) for part in ('Base','Knee','Ankle')]
        h,k,f=map(rest,names)
        t=phase(i,u)
        v=max(0.,(t-STANCE)/(1-STANCE))
        # Match root speed at both ends of the return arc. The first and
        # last swing samples have zero vertical velocity.
        dx=CYCLE*(STANCE*.5-t+v*v*(3-2*v))
        lift=sin(pi*v)**2
        hip=h+bob
        ankle=f+V((dx,0,.17*lift))
        axis=ankle-hip
        length=axis.length
        axis.normalize()
        a,b=(k-h).length,(f-k).length
        assert abs(a-b)<length<a+b,(i,t,length,a+b)
        d=(a*a-b*b+length*length)/(2*length)
        offset=k-h
        pole=offset-axis*offset.dot(axis)
        joint=hip+axis*d+pole.normalized()*sqrt(a*a-d*d)
        key(names[0],hip,(k-h).rotation_difference(joint-hip))
        key(names[1],joint,(f-k).rotation_difference(ankle-joint))
        key(names[2],ankle,Quaternion((0,1,0),.095*lift*cos(pi*v)))


def check(scene,rig,mesh,legs):
    # Use real skinned triangle pairs. Report the shoulder sockets separately,
    # as adjacent leg roots overlap inside the shell on the static model.
    triangles=[list(t.vertices) for t in mesh.data.loop_triangles]
    pieces=[]
    for start,end in legs:
        sole=min(v.co.z for v in mesh.data.vertices[start:end])
        tip=min(range(start,end),key=lambda j:mesh.data.vertices[j].co.z)
        local=[[i-start for i in face] for face in triangles if start<=face[0]<end]
        pieces.append((start,end,tip,local,sole))
    glide=0.
    planted={}
    min_z=1.
    collisions=set()
    sockets=set()
    furthest={}
    for step in range(-1,2*COUNT+1):
        u=step/(2*COUNT)
        scene.frame_set(1+step//2,subframe=(step%2)*.5)
        evaluated=mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
        points=[p.co.copy() for p in (mesh if step==-1 else evaluated).data.vertices]
        if step==0:
            first=points
        min_z=min(min_z,min(p.z for p in points))
        trees=[]
        for i,(start,end,tip,local,sole) in enumerate(pieces):
            trees.append(BVHTree.FromPolygons(points[start:end],local,all_triangles=True))
            if step>=0 and phase(i,u)<=STANCE+1e-7:
                contact=points[tip]+V((u*CYCLE,0,0))
                if i in planted:
                    glide=max(glide,(contact-planted[i]).length)
                else:
                    planted[i]=contact
            else:
                planted.pop(i,None)
        for a,b in combinations(range(8),2):
            for fa,fb in trees[a].overlap(trees[b]):
                def reaches_outside(i,face):
                    start,end,_,local,_=pieces[i]
                    extent=max(abs(points[start+j].y) for j in local[face])
                    furthest[a,b]=max(extent,furthest.get((a,b),0.))
                    return extent>.416
                if reaches_outside(a,fa) or reaches_outside(b,fb):
                    if step>=0 and not collisions:
                        for i,f in ((a,fa),(b,fb)):
                            start,end,_,local,_=pieces[i]
                            idx=start+local[f][0]
                            print(i,idx-start,mesh.data.vertices[idx].co,points[idx],
                                  [(mesh.vertex_groups[g.group].name,g.weight) for g in mesh.data.vertices[idx].groups])
                    collisions.add((a,b,step))
                else:
                    sockets.add((a,b))
        if step==-1:
            print('Rest overlaps',furthest)
            furthest.clear()
            collisions.clear()
    seam=max((a-b).length for a,b in zip(first,points))
    print('Worst glide, min Z, seam (mm)',glide*1000,min_z*1000,seam*1000)
    print('Leg contacts outside socket',len(collisions),sorted(collisions)[:20])
    print('Internal socket contacts',sorted(sockets))
    print('Furthest by pair',furthest)
    return seam,glide,min_z,collisions


def objects():
    scene=bpy.context.scene
    rig,=[o for o in scene.objects if o.type=='ARMATURE']
    mesh,=[o for o in scene.objects if o.type=='MESH']
    return scene,rig,mesh


def build():
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'SpiderRig.blend'))
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    scene,rig,mesh=objects()
    _,legs=anatomy(mesh)
    scene.render.fps=FPS
    scene.frame_start=1
    scene.frame_end=COUNT
    action=bpy.data.actions.new('SpiderSkitter')
    rig.animation_data_create().action=action
    action['metres_per_cycle']=CYCLE
    action['period_seconds']=COUNT/FPS
    action['closed_endpoint']=COUNT+1
    for frame in range(1,COUNT+2):
        scene.frame_set(frame)
        pose(rig,(frame-1)/COUNT)
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    for key in curve.keyframe_points:
                        key.interpolation='LINEAR'
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(FILE),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(FILE))
    scene,rig,mesh=objects()
    assert rig.animation_data.action.name=='SpiderSkitter'
    seam,glide,min_z,collisions=check(scene,rig,mesh,legs)
    assert seam<.00001 and glide<.0001 and min_z>-.0001 and not collisions


if __name__=='__main__':
    build()
