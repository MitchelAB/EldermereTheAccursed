"""Original octagonal bell tower for the distant Everlight skyline. Dimensions in metres."""
from pathlib import Path
from math import pi, sin, cos
import bpy

out = Path(__file__).resolve().parents[1] / 'Assets' / 'Everlight'
out.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
vertices, faces, slots = [], [], []


def solid(lower, upper, slot):
    base = len(vertices)
    vertices.extend(lower + upper)
    n = len(lower)
    faces.extend([tuple(range(base+n-1, base-1, -1)), tuple(range(base+n, base+2*n))])
    for i in range(n):
        a, b = base+i, base+(i+1)%n
        faces.append((a,b,b+n,a+n))
    slots.extend([slot]*(n+2))


def drum(z, h, r, top, slot=0, x=0, y=0):
    def ring(radius, level):
        return [(x+radius*cos(a*pi/4), y+radius*sin(a*pi/4), level) for a in range(8)]
    solid(ring(r,z), ring(top,z+h), slot)


drum(-1, 13, 2.24, 2.18)
for z in (4, 8, 11.74):
    drum(z, .18, 2.2, 2.42)
    drum(z+.18, .12, 2.42, 2.42, 1)
drum(12, .7, 2.53, 1.91, 1)
drum(12.7, 6.7, 1.91, .075, 1)
drum(19.4, 1.2, .14, .012, 1)
for i in range(8):
    a = i*pi/4
    x,y = 2.21*cos(a),2.21*sin(a)
    drum(0,12.3,.29,.19,0,x,y)
    drum(12.3,.25,.26,.26,0,x,y)
    drum(12.55,2.1,.27,.015,1,x,y)
    a += pi/8
    for z in (5, 8.8):
        for offset in (-.355,.355):
            def lancet(rad, width, bottom):
                return [(rad*cos(a)-(offset+t)*sin(a), rad*sin(a)+(offset+t)*cos(a), z+h)
                        for t,h in [(-width,bottom),(width,bottom),(width,1.85),(0,2.48),(-width,1.85)]]
            solid(lancet(2,.307,0),lancet(2.10,.307,0),1)
            if (i+int(z)+int(offset>0))%3:
                solid(lancet(2.101,.185,.14),lancet(2.115,.185,.14),2)
mesh=bpy.data.meshes.new('SM_EverlightSpire')
mesh.from_pydata(vertices, [], faces)
for name in ('Ashlar','Slate','Glass'):
    mesh.materials.append(bpy.data.materials.new(name))
for face,slot in zip(mesh.polygons,slots):
    face.material_index=slot
ob=bpy.data.objects.new(mesh.name,mesh)
bpy.context.collection.objects.link(ob)
bpy.context.view_layer.objects.active=ob
ob.select_set(True)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Everlight.blend'))
bpy.ops.export_scene.fbx(filepath=str(out/'SM_EverlightSpire.fbx'),use_selection=True,axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
