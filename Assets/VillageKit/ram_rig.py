"""Weight the provisional ram and verify the exported FBX. Blender 5.3 -b -t 2 -P ram_rig.py"""
from pathlib import Path
from math import radians
import bpy as b
from mathutils import Vector, Matrix

folder = Path(__file__).resolve().parent
b.ops.wm.open_mainfile(filepath=str(folder / 'RamStudy.blend'))
b.context.preferences.filepaths.save_version = 0
scene = b.context.scene
scene.render.threads_mode = 'FIXED'
scene.render.threads = 2
body, = (o for o in scene.objects if o.type == 'MESH')
body.name = 'SK_Ram'
b.ops.object.select_all(action='DESELECT')
arm = b.data.armatures.new('RamBones')
rig = b.data.objects.new('RamRig', arm)
b.context.collection.objects.link(rig)
rig.select_set(True)
b.context.view_layer.objects.active = rig

# All joints are component-space siblings under Root, with local Y up at rest.
rest = {'Root': (0,0,0), 'Spine': (0,0,.79), 'Neck': (.33,0,.93), 'Head': (.686,0,1.068)}
legs = []
for s,side in [(-1,'L'),(1,'R')]:
    for key,v in [('Fore',(.326,.18*s,.802)),('Knee',(.411+.071*s,.213*s,.344)),
                  ('Hoof',(.38+.088*s,.214*s,.159)),('Hind',(-.61,.164*s,.832)),
                  ('Hock',(-.691-.088*s,.228*s,.34)),('Heel',(-.628-.088*s,.228*s,.17))]:
        rest[key+side] = v
    legs += [('Fore'+side,'Knee'+side,'Hoof'+side), ('Hind'+side,'Hock'+side,'Heel'+side)]
b.ops.object.mode_set(mode='EDIT')
for key,xyz in rest.items():
    bone = arm.edit_bones.new(key)
    bone.head = Vector(xyz)
    bone.tail = bone.head + Vector((0,0,.13))
    if key != 'Root':
        bone.parent = arm.edit_bones['Root']
b.ops.object.mode_set(mode='OBJECT')
groups = {j.name:body.vertex_groups.new(name=j.name) for j in arm.bones}

# Connected shells let each lock follow its root rather than the leg behind
# its tip. The curled keratin, ear, eye and beard shells stay rigid on Head.
mesh = body.data
parent = list(range(len(mesh.vertices)))
def root(i):
    while parent[i] != i:
        parent[i] = parent[parent[i]]
        i = parent[i]
    return i

for e in mesh.edges:
    a,c = map(root,e.vertices)
    parent[max(a,c)] = min(a,c)
shells = {}
for v in mesh.vertices:
    shells.setdefault(root(v.index),[]).append(v.index)
trunk = max(shells,key=lambda i:len(shells[i]))
materials = {root(p.vertices[0]):p.material_index for p in mesh.polygons}

def smooth(x,lo,hi):
    t = min(1.,max(0.,(x-lo)/(hi-lo)))
    return t*t*(3.-2.*t)

def blend(x,y,z):
    side = 'L' if y<0 else 'R'
    front = x>0
    # Keep the lowered muzzle attached to the poll through a charging motion.
    head = smooth(x,.517,.702)*smooth(z,.638,.823)
    neck = smooth(x,.11,.53)*smooth(z+.22*x,.721,.995)
    limb = (1.-smooth(z,.527,.885))*smooth(abs(y),.068,.164)*smooth(abs(x),.14,.275)
    if z<.405:
        limb = 1.
    lower = 1.-smooth(z,.293,.394)
    toe = 1.-smooth(z,.126,.208)
    w = (1.-head)*(1.-neck)
    return {'Head':head,'Neck':(1.-head)*neck,'Spine':w*(1.-limb),
            ('Fore' if front else 'Hind')+side:w*limb*(1.-lower),
            ('Knee' if front else 'Hock')+side:w*limb*lower*(1.-toe),
            ('Hoof' if front else 'Heel')+side:w*limb*lower*toe}

def apply(indices,weights):
    keep = {k:w for k,w in weights.items() if w>1.e-5}
    total = sum(keep.values())
    for key,weight in keep.items():
        groups[key].add(indices,weight/total,'REPLACE')

for i,indices in shells.items():
    if i == trunk:
        for index in indices:
            apply([index],blend(*mesh.vertices[index].co))
        continue
    center = sum((mesh.vertices[k].co for k in indices),Vector())/len(indices)
    if materials[i] in (1,3) or (center.x>.648 and center.z>.57):
        apply(indices,{'Head':1.})
    elif len(indices)==18 and center.z>.35:
        anchor = sum((mesh.vertices[k].co for k in indices[:6]),Vector())/6.
        apply(indices,blend(*anchor))
    elif center.z>.88:
        apply(indices,{'Spine':1.})
    else:
        for index in indices:
            apply([index],blend(*mesh.vertices[index].co))
mod = body.modifiers.new('Deform','ARMATURE')
mod.object = rig
body.parent = rig
body.select_set(True)
b.context.view_layer.update()

def validate(body,rig):
    assert set(rig.data.bones.keys())==set(rest)
    for key,v in rest.items():
        j = rig.data.bones[key]
        assert key=='Root' or j.parent.name=='Root'
        assert (rig.matrix_world@j.head_local-Vector(v)).length<.0001, key
    assert [m.name for m in body.data.materials]==['IntroHide','IntroKeratin','IntroShadow','IntroEyes']
    assert len(body.data.uv_layers)==1
    assert abs(min((body.matrix_world@v.co).z for v in body.data.vertices))<.0001
    used = set()
    for v in body.data.vertices:
        assert abs(sum(g.weight for g in v.groups)-1)<.0001
        assert len(v.groups)<=4
        used.update(body.vertex_groups[g.group].name for g in v.groups)
    assert used==set(rest)-{'Root'}
    print('Weights OK',len(body.data.vertices),len(used),max(len(v.groups) for v in body.data.vertices),body.dimensions[:])

validate(body,rig)
fbx = str(folder/'SK_Ram.fbx')
b.ops.wm.save_as_mainfile(filepath=str(folder/'RamRig.blend'),compress=True)
b.ops.export_scene.fbx(filepath=fbx,use_selection=True,object_types={'ARMATURE','MESH'},
    use_mesh_modifiers=False,add_leaf_bones=False,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')

# Exercise independent diagonal lifts and a neck pivot on the evaluated skin.
# Keep the saved .blend and FBX in their unposed bind state.
def set_pose(key,point,rot):
    bind = arm.bones[key].matrix_local
    rig.pose.bones[key].matrix = Matrix.Translation(point) @ rot.to_4x4() @ bind.to_3x3().to_4x4()

def pose(phase):
    neck = Vector(rest['Neck'])
    pitch = Matrix.Rotation(radians(17),3,'Y')
    set_pose('Neck',neck,pitch)
    set_pose('Head',neck+pitch@(Vector(rest['Head'])-neck),pitch)
    for i,(top,mid,foot) in enumerate(legs):
        h,k,f = (Vector(rest[key]) for key in (top,mid,foot))
        lift = (i in (0,3))==phase
        target = f+Vector((.074,0,.094)) if lift else f
        axis = (target-h).normalized()
        a,bone_b,reach = (k-h).length,(f-k).length,(target-h).length
        d = (a*a-bone_b*bone_b+reach*reach)/(2*reach)
        pole = Vector((1 if i%2==0 else -1,0,0))
        joint = h+axis*d+(pole-axis*pole.dot(axis)).normalized()*max(0,a*a-d*d)**.5 if lift else k
        set_pose(top,h,(k-h).rotation_difference(joint-h).to_matrix())
        set_pose(mid,joint,(f-k).rotation_difference(target-joint).to_matrix())
        set_pose(foot,target,Matrix.Identity(3))
    b.context.view_layer.update()
    skin = body.evaluated_get(b.context.evaluated_depsgraph_get()).data
    for i,(_,_,foot) in enumerate(legs):
        group = groups[foot].index
        points = [v.index for v in mesh.vertices if v.co.z<.001 and any(g.group==group for g in v.groups)]
        expected = .094 if (i in (0,3))==phase else 0.
        assert points and max(abs(skin.vertices[k].co.z-expected) for k in points)<.0001
    horns = {index for p in mesh.polygons if p.material_index==1 for index in p.vertices}
    error = max((skin.vertices[k].co-(neck+pitch@(mesh.vertices[k].co-neck))).length for k in horns)
    assert error<.0001
    print('Diagonal sole heights and rigid horn check',phase,len(horns),error)

pose(True)
pose(False)
scene.render.filepath = str(folder/'RamRig.png')
b.ops.render.render(write_still=True)
b.ops.wm.read_factory_settings(use_empty=True)
b.ops.import_scene.fbx(filepath=fbx)
body, = (o for o in b.context.scene.objects if o.type=='MESH')
rig, = (o for o in b.context.scene.objects if o.type=='ARMATURE')
validate(body,rig)
print('Ram rig round trip OK')
