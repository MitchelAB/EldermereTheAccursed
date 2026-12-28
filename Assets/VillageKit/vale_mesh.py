import bpy as b,sys,random
from pathlib import Path
from math import pi,sin,cos
dst=Path(__file__).resolve().parent
sys.path.insert(0,str(dst))
from vale_field import height,path
b.ops.wm.read_factory_settings(use_empty=True)
rng=random.Random(734)
def mesh(name,vertices,faces):
    data=b.data.meshes.new(name)
    data.from_pydata(vertices,[],faces)
    data.update()
    for p in data.polygons:p.use_smooth=True
    obj=b.data.objects.new(name,data)
    b.context.collection.objects.link(obj)
    uv=data.uv_layers.new()
    for loop in data.loops:
        v=data.vertices[loop.vertex_index].co
        uv.data[loop.index].uv=(v.x*.33,v.y*.33)
    b.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    b.context.view_layer.objects.active=obj
    b.ops.export_scene.fbx(filepath=str(dst/(name+'.fbx')),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
    print(name,len(data.polygons))
v=[(x,y,height(x,-y)) for x in range(221) for y in range(-116,117)]
mesh('SM_ValeApproachGraded',v,[(i,i+233,i+234,i+1) for i in range(220*233) if i%233<232])
v=[]; f=[]
for j in range(26000):
    x=rng.uniform(.6,69); y=rng.uniform(-38,38)
    if abs(y-path(x))<rng.uniform(1.45,2.5) or (x<3 and abs(y)<2): continue
    z=height(x,y)-.095
    for k in range(3):
        i=len(v); a=rng.random()*pi; w=rng.uniform(.014,.05)
        dx=w*cos(a);dy=w*sin(a)
        v.extend([(x-dx,-y-dy,z),(x+dx,-y+dy,z),(x+.06,-y+.08,z+rng.uniform(.21,.59))])
        f.append((i,i+1,i+2))
mesh('SM_ValeGrassesGraded',v,f)
b.ops.wm.save_as_mainfile(filepath=str(dst/'ValeApproachGraded.blend'))
