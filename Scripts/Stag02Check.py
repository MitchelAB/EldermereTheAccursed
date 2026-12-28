"""Independent FBX reimport and contract checks. Run in background Blender 5.3."""
import bpy
from pathlib import Path

D=Path(__file__).resolve().parents[1]/'Assets'/'Stag02'
scene=bpy.context.scene


def load(path,stag=True,painted=True):
    global scene
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.render.fps=30
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    bpy.ops.import_scene.fbx(filepath=str(path),anim_offset=0.)
    rig,=[o for o in scene.objects if o.type=='ARMATURE']
    mesh,=[o for o in scene.objects if o.type=='MESH']
    assert len(rig.data.bones)==(24 if stag else 21)
    assert len(mesh.data.loop_triangles)==(27128 if stag else 20600)
    assert all(1<=len(v.groups)<=3 and abs(sum(g.weight for g in v.groups)-1)<.001 for v in mesh.data.vertices)
    assert len(mesh.data.uv_layers)==1
    if painted:
        assert [m.name for m in mesh.data.materials]==['Pelt','Cinder']
        assert len(mesh.data.color_attributes)==1
        reds=[v.color[0] for v in mesh.data.color_attributes[0].data]
        assert min(reds)<.05 and max(reds)>.5
    return rig,mesh


def bind(rig):
    return {b.name:b.matrix_local.copy() for b in rig.data.bones}


def match(rig,ref):
    now=bind(rig)
    assert now.keys()==ref.keys()
    assert max((a-b).length for k in now for a,b in zip(now[k].row,ref[k].row))<.001


def floor(mesh):
    data=mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
    return min(v.co.z for v in data.vertices)


rig,mesh=load(D/'SK_Stag02.fbx')
ref=bind(rig)
print('Stag dimensions cm',mesh.dimensions[:])
assert abs(mesh.dimensions[2]-239.358)<.01
assert abs(floor(mesh))<.002
for name,n in dict(Idle=96,Run=18,Attack=33,Charge=33,Stomp=33,Hazard=33,Death=45).items():
    rig,mesh=load(D/('AN_Stag02_'+name+'.fbx'))
    match(rig,ref)
    start,end=map(round,rig.animation_data.action.frame_range)
    assert end-start==n
    frames=[]
    heights=[]
    for i in range(start,end+1):
        scene.frame_set(i)
        frames.append({b.name:b.head.copy() for b in rig.pose.bones})
        assert frames[-1]['root'].length<.001
        heights.append(floor(mesh))
    print(name,len(frames),'floor cm',round(min(heights),3),round(max(heights),3),
          'poll XYZ @12',tuple(round(v,2) for v in frames[12]['poll']))
    assert min(heights)>-.03
    if name not in ('Run','Charge'):
        assert max(heights)<.03
    if name!='Death':
        assert max((frames[0][k]-frames[-1][k]).length for k in ref)<.002
    else:
        assert max((frames[-6][k]-frames[-1][k]).length for k in ref)<.002
        assert frames[-1]['rump'].z<55
    if name in ('Idle','Attack','Hazard'):
        assert max((frames[0][k]-f[k]).length for f in frames for k in ref if k.startswith('hoof'))<.002
    if name=='Run':
        for k in ref:
            if k.startswith('hoof'):
                planted=0
                for a,b in zip(frames,frames[1:]):
                    if abs(a[k].z-9)<.001 and abs(b[k].z-9)<.001:
                        planted+=1
                        assert abs((a[k].x-b[k].x)*30-265)<.05
                assert planted>=6
    if name=='Stomp':
        assert all(frames[7][k].z>48 and abs(frames[12][k].z-9)<.002 for k in ('hoofF_L','hoofF_R'))
    if name=='Attack':
        assert frames[12]['poll'].x>100 and frames[12]['poll'].z<110
        scene.frame_set(start+12)
        impact=max(v.co.x for v in mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()).data.vertices)
        print('Forward extension at swing impact, scaled cm',impact*1.42)
        assert 176<impact*1.42<408
    if name=='Hazard':
        assert frames[12]['poll'].z>frames[7]['poll'].z+16
base,_=load(D.parent/'TarnBeastMotion'/'SK_TarnBeast.fbx',False,False)
original=bind(base)
rig,mesh=load(D/'SK_Tarn02.fbx',False)
match(rig,original)
print('Tarn dimensions cm',mesh.dimensions[:])
print('STAG02 FBX CHECK PASS')
