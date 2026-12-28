"""Standalone one-shot collapse for BeastRevision. Run in background Blender 5.3."""
import sys
from pathlib import Path
import bpy
from mathutils import Vector

DIR=Path(__file__).resolve().parent
sys.path.insert(0,str(DIR))
sys.dont_write_bytecode=True
from generate_motion import P, LINKS, SIDES, arc, make_rig, pose, export
from check_motion import load

NAME='AN_TarnBeast_Death'
COUNT=45


def smooth(t,start,end):
    u=max(0.,min(1.,(t-start)/(end-start)))
    return u*u*(3.-2.*u)


def collapse(t):
    r={k:q for k,(_,q) in pose('Idle',0).items()}
    recoil=smooth(t,0,4)-smooth(t,4,11)
    knees=smooth(t,3,18)
    fold=smooth(t,9,25)
    fall=smooth(t,12,27)
    settle=smooth(t,27,38)
    impact=smooth(t,22,27)-smooth(t,27,32)
    slump=smooth(t,15,28)
    r['pelvis']=arc(.06*fold,.88*knees+.24*fold,-.12*fold)
    r['spine']=arc(.08*fold,1.13*fold-.13*recoil,-.09*fold)
    r['chest']=arc(.03*fall,1.20*fall+.08*impact-.18*recoil+.06*settle,.13*fall)
    r['neck']=arc(-.16*fall,.32*fall+.12*impact+.05*settle-.26*recoil,.10*fall)
    r['head']=arc(.93*slump,.02*slump-.19*recoil-.055*settle,-.50*slump-.15*settle)
    r['jaw']=r['head']@arc(y=.21*recoil+.08*fall-.11*impact)
    for s,side in SIDES:
        # Upper legs fold first, with staggered ankle release and outward toes.
        bend=smooth(t,3+s,18+s)
        slide=smooth(t,9+s,24+s)
        r['thigh'+side]=r['thigh'+side].slerp(arc(s*.98,.49-s*.04,s*.25),bend)
        r['shin'+side]=r['shin'+side].slerp(arc(s*.07,.58+s*.01,s*.08),bend)
        r['hock'+side]=arc(0,(1.815+.13*s)*slide,s*.04*slide)
        r['foot'+side]=arc(0,0,s*1.78*slide)
        # First the forearms attempt to catch the body, then the grip gives.
        brace=smooth(t,7+s,21+s)
        slip=smooth(t,21+s,31+s)
        r['arm'+side]=arc(s*(.6*brace-.06*slip),.26*recoil-.36*brace+.06*slip,s*.08*slip)
        r['forearm'+side]=arc(0,-.39*brace-(.28-.10*s)*slip,-s*(.13*brace+.06*slip))
        r['hand'+side]=arc(s*.2*slip,-1.1*brace-.22*slip,-s*.17*slip)
    return r,Vector((.10*knees+.12*fall,.06*fall,0.))


def floor(mesh):
    data=mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
    return min(v.co.z for v in data.vertices)


def bake():
    mesh,rig=make_rig()
    scene=bpy.context.scene
    scene.frame_start=1
    scene.frame_end=COUNT+1
    rig.animation_data_create().action=bpy.data.actions.new(NAME)
    hip=rig.pose.bones['pelvis']
    for t in range(COUNT+1):
        scene.frame_set(t+1)
        rotation,drift=collapse(t)
        for name,q in rotation.items():
            bone=rig.pose.bones[name]
            bind=bone.bone.matrix_local.to_quaternion()
            local=rotation[LINKS[name]].inverted() @ q if LINKS[name] else q
            bone.rotation_quaternion=bind.inverted() @ local @ bind
            bone.keyframe_insert('rotation_quaternion',frame=t+1,group=name)
        # Contact follows the lowest skinned point, including talons and jaw.
        inv=hip.bone.matrix_local.to_quaternion().inverted()
        hip.location=inv@(drift*100)
        bpy.context.view_layer.update()
        hip.location+=inv@Vector((0.,0.,-floor(mesh)))
        hip.keyframe_insert('location',frame=t+1,group='pelvis')
    scene.frame_set(1)
    mesh.select_set(True)
    export(NAME,True)
    bpy.ops.wm.save_as_mainfile(filepath=str(DIR/'TarnBeastDeath.blend'),compress=True)


def verify():
    bind=load('SK_TarnBeast')
    rest={b.name:b.matrix_local.copy() for b in bind.data.bones}
    rig=load(NAME)
    for bone in rig.data.bones:
        assert all((a-b).length<.001 for a,b in zip(rest[bone.name].row,bone.matrix_local.row))
    mesh,=[o for o in bpy.context.scene.objects if o.type=='MESH']
    scene=bpy.context.scene
    start,end=map(round,rig.animation_data.action.frame_range)
    assert end-start==COUNT
    heights=[]
    frames=[]
    for t in range(COUNT+1):
        scene.frame_set(t+start)
        heights.append(floor(mesh))
        frames.append({b.name:b.head.copy() for b in rig.pose.bones})
        assert frames[-1]['root'].length<.001
    print('Floor error cm',min(heights),max(heights),'Final joint heights cm',
          {k:round(v.z,2) for k,v in frames[-1].items()})
    print('Pelvis height cm', [round(f['pelvis'].z) for f in frames])
    deformed=mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
    print('Lowest skinned points by group cm',
          {g.name:round(min(deformed.vertices[v.index].co.z for v in mesh.data.vertices
                           if any(w.group==g.index and w.weight>.4 for w in v.groups)),2)
           for g in mesh.vertex_groups if g.name!='root'})
    assert max(map(abs,heights))<.02
    assert max((frames[-1][k]-frames[-6][k]).length for k in rest)<.001
    return rig,mesh,start


def preview(rig,mesh,start):
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=4
    scene.cycles.max_bounces=2
    scene.render.resolution_x=1240
    scene.render.resolution_y=368
    scene.render.resolution_percentage=100
    scene.world=bpy.data.worlds.new('Grey')
    scene.world.color=(.27,.31,.35)
    bpy.ops.object.light_add(type='SUN',rotation=(.65,.56,.45))
    bpy.context.object.data.energy=4
    bpy.ops.mesh.primitive_plane_add(size=6000)
    bpy.ops.object.camera_add(location=(260,-1900,572))
    scene.camera=cam=bpy.context.object
    cam.rotation_euler=(Vector((30,0,88))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO'
    cam.data.ortho_scale=975
    cam.data.clip_end=5000
    for i,t in enumerate((0,16,23,45)):
        scene.frame_set(start+t)
        data=bpy.data.meshes.new_from_object(mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()))
        obj=bpy.data.objects.new('Sample',data)
        scene.collection.objects.link(obj)
        obj.location.x=(-342,-137,81,336)[i]
    mesh.hide_render=True
    scene.render.filepath=str(DIR/'DeathProof.png')
    bpy.ops.render.render(write_still=True)


if __name__=='__main__':
    bake()
    checked=verify()
    if 'preview' in sys.argv:
        preview(*checked)
