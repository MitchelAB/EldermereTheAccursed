"""Rig the original stag with blended shoulder, fetlock and neck weights."""
import bpy as b
from pathlib import Path
from mathutils import Vector
p=Path(__file__).resolve().parent
b.ops.wm.open_mainfile(filepath=str(p/'StagStudy.blend'))
b.context.preferences.filepaths.save_version=0
body=next(o for o in b.context.scene.objects if o.type=='MESH')
body.name='SK_Stag'
b.ops.object.select_all(action='DESELECT')
arm=b.data.armatures.new('StagBones')
rig=b.data.objects.new('StagRig',arm)
b.context.collection.objects.link(rig)
rig.select_set(True)
b.context.view_layer.objects.active=rig
b.ops.object.mode_set(mode='EDIT')
def bone(key,v):
    j=arm.edit_bones.new(key)
    j.head=Vector(v)
    j.tail=j.head+Vector((0,0,.13))
    if key!='Root':
        j.parent=arm.edit_bones['Root']
bone('Root',(0,0,0))
bone('Spine',(0,0,1.11))
bone('Neck',(.36,0,1.31))
bone('Head',(.71,0,1.69))
for s,k in [(-1,'L'),(1,'R')]:
    for key,v in [('Fore',(.34,.16*s,1.02)),('Knee',(.409+.082*s,.185*s,.46)),
                  ('Hoof',(.39+.108*s,.186*s,.16)),('Hind',(-.60,.16*s,1.06)),
                  ('Hock',(-.737-.108*s,.20*s,.46)),('Heel',(-.66-.108*s,.20*s,.16))]:
        bone(key+k,v)
b.ops.object.mode_set(mode='OBJECT')
groups={j.name:body.vertex_groups.new(name=j.name) for j in arm.bones}
def smooth(v,lo,hi):
    t=max(0,min(1,(v-lo)/(hi-lo)))
    return t*t*(3-2*t)
for v in body.data.vertices:
    x,y,z=v.co
    s='L' if y<0 else 'R'
    head=smooth(z+.56*x,1.89,2.075)
    neck=smooth(z+.6*x,1.41,1.83)*smooth(x,.04,.38)
    fore=x>0
    limb=(1-smooth(z,.73,1.13))*smooth(abs(y),.048,.144)*smooth(x if fore else -x,.12,.24)
    if z<.65: limb=1.
    lower=1-smooth(z,.387,.529)
    toe=1-smooth(z,.13,.214)
    weights={'Head':head,'Neck':(1-head)*neck,'Spine':(1-head)*(1-neck)*(1-limb)}
    w=(1-head)*(1-neck)*limb
    weights.update({('Fore' if fore else 'Hind')+s:w*(1-lower),('Knee' if fore else 'Hock')+s:w*lower*(1-toe),('Hoof' if fore else 'Heel')+s:w*lower*toe})
    for key,value in weights.items():
        if value>.00001: groups[key].add([v.index],value,'REPLACE')
mod=body.modifiers.new('Deform','ARMATURE')
mod.object=rig
body.parent=rig
body.select_set(True)
assert all(abs(sum(g.weight for g in v.groups)-1)<.001 for v in body.data.vertices)
print('WEIGHT CHECK',len(body.data.vertices),len(arm.bones),body.dimensions)
b.ops.wm.save_as_mainfile(filepath=str(p/'StagRig.blend'),compress=True)
b.ops.export_scene.fbx(filepath=str(p/'SK_Stag.fbx'),use_selection=True,object_types={'ARMATURE','MESH'},
    use_mesh_modifiers=False,add_leaf_bones=False,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
