"""Independent Blender FBX round trip and pose checks. Pass -- preview for a CPU proof."""
from pathlib import Path
import sys
import bpy
from mathutils import Vector

DIR=Path(__file__).resolve().parent
CLIPS={'Idle':96,'Run':18,'Attack':33}


def load(file):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.render.fps=30
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    bpy.ops.import_scene.fbx(filepath=str(DIR/(file+'.fbx')),anim_offset=0.)
    rig,=[o for o in scene.objects if o.type=='ARMATURE']
    assert len(rig.data.bones)==21
    return rig


def check():
    rig=load('SK_TarnBeast')
    mesh,=[o for o in bpy.context.scene.objects if o.type=='MESH']
    print('Rest',mesh.dimensions[:],len(mesh.data.loop_triangles),[m.name for m in mesh.data.materials])
    assert abs(mesh.dimensions.z-185.77)<.01
    assert len(mesh.data.loop_triangles)==20600 and len(mesh.data.uv_layers)==1
    assert [m.name for m in mesh.data.materials]==['GraveHide','GraveShadow','GraveBone','GraveEyes']
    assert all(1<=len(v.groups)<=2 and abs(sum(g.weight for g in v.groups)-1)<1e-5 for v in mesh.data.vertices)
    rest={b.name:b.head_local.copy() for b in rig.data.bones}
    for clip,n in CLIPS.items():
        rig=load('AN_TarnBeast_'+clip)
        deviation=max(((rest[b.name]-b.head_local).length,b.name) for b in rig.data.bones)
        print('Bind offset',deviation)
        assert deviation[0]<.001
        action=rig.animation_data.action
        start,end=map(round,action.frame_range)
        assert end-start==n,(clip,start,end)
        frames=[]
        for frame in range(start,end+1):
            bpy.context.scene.frame_set(frame)
            frames.append({b.name:(rig.matrix_world@b.head).copy() for b in rig.pose.bones})
        assert max((f['root']-frames[0]['root']).length for f in frames)<.001
        assert max((frames[-1][k]-frames[0][k]).length for k in rest)<.01
        assert max((f['head']-frames[0]['head']).length for f in frames)>1
        for side in ('_L','_R'):
            feet=[f['foot'+side] for f in frames]
            assert abs(min(p.z for p in feet)-6.7)<.01
            if clip=='Run':
                assert max(p.z for p in feet)>21
                phase=0 if side=='_L' else 9
                assert all(abs((feet[i].x-feet[i+1].x)*30-265)<.04 for i in range(phase,phase+6))
            else:
                assert max((p-feet[0]).length for p in feet)<.01
        print('Verified',clip,n/30,'s',len(frames),'samples, peak hand X cm',
              max(round(f['hand_R'].x,2) for f in frames))


def preview():
    bpy.ops.wm.open_mainfile(filepath=str(DIR/'TarnBeastMotion.blend'))
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=4
    scene.cycles.max_bounces=2
    scene.render.resolution_x=1050
    scene.render.resolution_y=390
    scene.render.resolution_percentage=100
    scene.world=bpy.data.worlds.new('Grey')
    scene.world.color=(.27,.31,.35)
    bpy.ops.object.light_add(type='SUN',rotation=(.65,.56,.45))
    bpy.context.object.data.energy=4
    bpy.ops.object.camera_add(location=(720,-1900,344))
    scene.camera=cam=bpy.context.object
    cam.rotation_euler=(Vector((18,0,98))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO'
    cam.data.ortho_scale=682
    cam.data.clip_end=5000
    rig=bpy.data.objects['Armature']
    mesh=bpy.data.objects['SK_TarnBeast']
    for i,(clip,frame) in enumerate((('Idle',24),('Run',3),('Attack',13))):
        rig.animation_data.action=bpy.data.actions['AN_TarnBeast_'+clip]
        scene.frame_set(frame)
        data=bpy.data.meshes.new_from_object(mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()))
        obj=bpy.data.objects.new(clip,data)
        scene.collection.objects.link(obj)
        obj.location.x=(i-1)*233
    mesh.hide_render=True
    scene.render.filepath=str(DIR/'PoseProof.png')
    bpy.ops.render.render(write_still=True)


if __name__=='__main__':
    check()
    if 'preview' in sys.argv:
        preview()
