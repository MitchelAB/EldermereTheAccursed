"""Rig SpiderStudy.blend for procedural component-space motion.

Blender 5.3 -b -t 2 --python-exit-code 1 -P spider_rig.py
Flat root hierarchy with all axes matching the stag rig.
"""
from pathlib import Path
import sys
import bpy
from mathutils import Vector
sys.dont_write_bytecode=True
DIR=Path(__file__).resolve().parent
sys.path.insert(0,str(DIR))
import spider_study as source


def anatomy(body):
    # Replay only the sweep topology in memory. The mesh we skin is the
    # actual Blender source, and a coordinate check guards against edits.
    verts=source.kit.verts
    source.body()
    trunk=len(verts)
    legs=[]
    for s in (-1,1):
        source.face(s)
        for i,goal in enumerate(((1.35,.927,1.228),(.717,1.459,1.256),
                                 (-.484,1.552,1.19),(-1.353,1.056,1.115))):
            start=len(verts)
            source.leg(i,s,*goal)
            legs.append((start,len(verts)))
    assert len(verts)==len(body.data.vertices)
    for axis,size in enumerate(source.SIZE):
        lo=min(p[axis] for p in verts)
        hi=max(p[axis] for p in verts)
        for p in verts:
            p[axis]=(p[axis]-lo)*size/(hi-lo)-(size*.5 if axis<2 else 0.)
    assert max((v.co-p).length for v,p in zip(body.data.vertices,verts))<.00001
    return trunk,legs


def smooth(t):
    t=max(0.,min(1.,t))
    return t*t*(3.-2.*t)


def build():
    bpy.ops.wm.open_mainfile(filepath=str(DIR/'SpiderStudy.blend'))
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    body,=[o for o in bpy.context.scene.objects if o.type=='MESH']
    body.name=body.data.name='SK_Spider'
    trunk,legs=anatomy(body)
    coords=[v.co.copy() for v in body.data.vertices]
    bones={'Root':Vector(),'Spine':Vector((-.18,0,.66)),'Head':Vector((.17,0,.612))}
    assignments={}
    contacts=[]
    for index in range(trunk):
        h=smooth((coords[index].x-.05)/.385)
        assignments[index]={'Spine':1-h,'Head':h}
    for leg,(start,end) in enumerate(legs):
        names=[part+str(leg) for part in ('Base','Knee','Ankle')]
        # Each article begins with seven 14-point rings. A burr has 15
        # vertices and the two femoral ridges have 40 vertices apiece.
        ring=14
        def centre(i):
            return sum(coords[i:i+ring],Vector())/ring
        base=start+7*ring+4*15
        knee=base+2*7*ring+(3+28)*15+2*40
        ankle=knee+2*7*ring+(6+22)*15
        h,k,f=centre(base),centre(knee),centre(ankle)
        assert .48<h.z<.61 and k.z>1.05 and .43<f.z<.6
        bones.update(zip(names,(h,k,f)))
        sole=min(p.z for p in coords[start:end])
        toes=[i for i in range(start,end) if coords[i].z<sole+.002]
        tip=sum((coords[i] for i in toes),Vector())/len(toes)
        contacts.append((toes,tip))
        print('LEG',leg,'Base Knee Ankle Tip (Blender cm)',
              [tuple(round(x*100,2) for x in pt) for pt in (h,k,f,tip)])
        for idx in range(start,end):
            p=coords[idx]
            if idx<base:
                w=smooth((abs(p.y)-.223)/.186)
                weights={'Spine':1-w,names[0]:w}
            elif (p-k).length<.137:
                w=smooth(.5+((p-h).length-(h-k).length+(k-f).length-(p-f).length)/.213)
                weights={names[0]:1-w,names[1]:w}
            elif (p-f).length<.128:
                w=smooth(.5+(f.z-p.z)/.166)
                weights={names[1]:1-w,names[2]:w}
            elif idx>=end-15*10:
                weights={names[2] if idx<end-15*8 else names[1]:1.}
            elif idx>=end-15*10-3*72:
                # Three joint shells, six rings of twelve vertices each.
                joint=(idx-(end-15*10-3*72))//72
                weights={names[joint]:1.}
            else:
                weights={names[0 if idx<knee else 1 if idx<ankle else 2]:1.}
            assignments[idx]=weights
        shell=end-15*10-3*72
        assert all(assignments[j]=={names[0]:1.} for j in range(shell,shell+72))
    # Pedipalps, mouth parts and eyes occupy the gaps between leg batches.
    for i in range(trunk,len(coords)):
        assignments.setdefault(i,{'Head':1.})
    bpy.ops.object.select_all(action='DESELECT')
    arm=bpy.data.armatures.new('SpiderBones')
    rig=bpy.data.objects.new('SpiderRig',arm)
    bpy.context.collection.objects.link(rig)
    rig.select_set(True)
    bpy.context.view_layer.objects.active=rig
    bpy.ops.object.mode_set(mode='EDIT')
    for name,point in bones.items():
        bone=arm.edit_bones.new(name)
        bone.head=point
        bone.tail=point+Vector((0,0,.13))
        if name!='Root':
            bone.parent=arm.edit_bones['Root']
    bpy.ops.object.mode_set(mode='OBJECT')
    groups={k:body.vertex_groups.new(name=k) for k in bones}
    for idx,weights in assignments.items():
        for key,w in weights.items():
            if w>1e-7:
                groups[key].add([idx],w,'REPLACE')
    body.modifiers.new('Deform','ARMATURE').object=rig
    body.parent=rig
    body.select_set(True)
    check(body,rig,bones,contacts)
    bpy.ops.wm.save_as_mainfile(filepath=str(DIR/'SpiderRig.blend'),compress=True)
    bpy.ops.export_scene.fbx(filepath=str(DIR/'SK_Spider.fbx'),use_selection=True,
        object_types={'ARMATURE','MESH'},use_mesh_modifiers=False,add_leaf_bones=False,
        axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(DIR/'SK_Spider.fbx'))
    body,=[o for o in bpy.context.scene.objects if o.type=='MESH']
    rig,=[o for o in bpy.context.scene.objects if o.type=='ARMATURE']
    check(body,rig,bones,contacts)


def check(body,rig,bones,contacts):
    assert len(rig.data.bones)==27
    assert [m.name for m in body.data.materials]==[k for k,c in source.kit.PALETTE]
    assert len(body.data.uv_layers)==1 and len(body.data.loop_triangles)==52604
    assert all(abs(a-b)<.0001 for a,b in zip(body.dimensions,source.SIZE))
    assert all(1<=len(v.groups)<=2 and abs(sum(g.weight for g in v.groups)-1)<.0001
               for v in body.data.vertices)
    for k,p in bones.items():
        b=rig.data.bones[k]
        assert k=='Root' or b.parent.name=='Root'
        assert (rig.matrix_world@b.head_local-p).length<.0001
    # Exercise the alternating tetrapods with actual skinned vertices. Each
    # stance leg stays planted while its contralateral partner rises.
    for active in ((0,2,5,7),(1,3,4,6)):
        for i in active:
            for prefix in ('Base','Knee','Ankle'):
                b=rig.pose.bones[prefix+str(i)]
                m=b.matrix.copy()
                m.translation+=rig.matrix_world.inverted().to_3x3()@Vector((.086,0,.135))
                b.matrix=m
        bpy.context.view_layer.update()
        deformed=body.evaluated_get(bpy.context.evaluated_depsgraph_get())
        for i,(indices,p) in enumerate(contacts):
            tip=sum((deformed.matrix_world@deformed.data.vertices[j].co for j in indices),Vector())/len(indices)
            expected=p+Vector((.086,0,.135)) if i in active else p
            assert (tip-expected).length<.0001,(i,tip,expected)
        for b in rig.pose.bones:
            b.matrix_basis.identity()
        bpy.context.view_layer.update()
    print('Verified',len(body.data.vertices),'weighted vertices, 27 joints, both tetrapods',body.dimensions[:])


if __name__=='__main__':
    build()
