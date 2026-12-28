"""Blender 5.3 -b -t 2 --python-exit-code 1 -P face_lod.py. Standalone LOD1 candidates."""
from pathlib import Path
import bpy as b
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from math import sqrt

folder = Path(__file__).resolve().parent
source = folder.parent

def load(path):
    existing=set(b.context.scene.objects)
    b.ops.import_scene.fbx(filepath=str(path),use_custom_normals=False)
    obj,=set(b.context.scene.objects)-existing
    b.context.view_layer.objects.active=obj
    return obj

def slots(ob):
    return [m.name.split('.')[0] for m in ob.data.materials]

def eye_indices(obj):
    return {i for p in obj.data.polygons if p.material_index in (4,5,6)
            and .165 < p.center.z < .176 for i in p.vertices}

def blink(obj,lids):
    depths=[]
    for i in eye_indices(obj):
        p = obj.data.vertices[i].co
        hit,loc,_,_ = lids.ray_cast(Vector((.4,p.y,p.z-.1762)),Vector((-1,0,0)))
        assert hit and loc.x > p.x,(obj.name,i,p,loc)
        depths.append((loc.x-p.x)*1000)
    return len(depths),min(depths)

def reduce(role):
    b.ops.wm.read_factory_settings(use_empty=True)
    name = 'SM_'+role+'HeadDetail'
    obj = load(source/(name+'.fbx'))
    b.ops.object.transform_apply(location=False,rotation=True,scale=True)
    mesh = obj.data
    obj.name = mesh.name = name+'_LOD1'
    count = len(mesh.loop_triangles)
    # Preserve the eyes, lid rims and extrema exactly. Preserve adjacent faces
    # in projection so that the very small clearances survive the LOD switch.
    locked = eye_indices(obj)
    for axis in range(3):
        for op in (min,max):
            locked.add(op(mesh.vertices,key=lambda v:v.co[axis]).index)
    locked.update(v.index for v in mesh.vertices if v.co.x>.11
                  and .011<abs(v.co.y)<.052 and .163<v.co.z<.179)
    weights = obj.vertex_groups.new(name='Simplifiable')
    weights.add([v.index for v in mesh.vertices if v.index not in locked],1.,'REPLACE')
    mod = obj.modifiers.new('Mid distance','DECIMATE')
    mod.ratio = .30
    mod.vertex_group = weights.name
    mod.vertex_group_factor = 1.
    mod.use_collapse_triangulate = True
    b.ops.object.modifier_apply(modifier=mod.name)
    obj.vertex_groups.clear()
    path = folder/(obj.name+'.fbx')
    print(role,count,'->',len(obj.data.loop_triangles),'faces',len(locked),'protected')
    assert not obj.data.validate()
    b.ops.export_scene.fbx(filepath=str(path),use_selection=True,object_types={'MESH'},
        apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',
        axis_up='Z',mesh_smooth_type='FACE',bake_anim=False)

def compare(role):
    b.ops.wm.read_factory_settings(use_empty=True)
    name='SM_'+role+'HeadDetail'
    high=load(source/(name+'.fbx'))
    low=load(folder/(name+'_LOD1.fbx'))
    lids=load(source/('SM_'+role+'Lids.fbx'))
    assert slots(high)==slots(low) and len(slots(low))==8
    assert high.data.uv_layers.keys()==low.data.uv_layers.keys()
    assert (high.location-low.location).length<1e-6
    assert high.rotation_euler.to_matrix()==low.rotation_euler.to_matrix()
    assert (high.dimensions-low.dimensions).length<.001
    assert set(p.material_index for p in low.data.polygons)==set(range(8))
    assert len(low.data.loop_triangles)<.36*len(high.data.loop_triangles)
    print('Reimport',role,high.dimensions[:],low.dimensions[:],slots(low))
    a,c=blink(high,lids),blink(low,lids)
    print('Eye samples and minimum lid clearance mm',a,c)
    assert a[0]==c[0] and abs(a[1]-c[1])<.001
    for original,candidate in ((high,low),(low,high)):
        tree=BVHTree.FromPolygons([v.co for v in candidate.data.vertices],
                                  [p.vertices[:] for p in candidate.data.polygons],all_triangles=True)
        distances=sorted(tree.find_nearest(v.co)[3]*1000 for v in original.data.vertices)
        print(original.name,'to',candidate.name,'mm RMS, p99, max',
              sqrt(sum(d*d for d in distances)/len(distances)),distances[int(len(distances)*.99)],max(distances))

for role in ('Guide','Outlaw'):
    reduce(role)
    compare(role)
