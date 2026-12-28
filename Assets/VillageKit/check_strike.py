"""Read-only Blender check of nearly rigid head vertices against a standing view.
Nominal peak strike, level ground, no stride or breathing. Mirrors ChapterCreatureMotion.
This is a geometric estimate, not an Unreal collision test.
"""
from pathlib import Path
from math import radians
from mathutils import Matrix, Vector
import bpy

base = Path(__file__).resolve().parent
camera = Vector((135, 0, 160))  # conservative centre gap, standing eye height in cm
for kind, setback, pitch in [('Stag',64,30),('Ram',42,40),('Spider',20,0)]:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(base / ('SK_'+kind+'.fbx')),use_anim=False)
    rig = next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
    mesh = next(o for o in bpy.context.scene.objects if o.type=='MESH')
    def pivot(name):
        return (rig.matrix_world @ rig.data.bones[name].head_local)*100
    head = pivot('Head')
    assert abs(head.x-{'Ram':68.6,'Stag':71,'Spider':17}[kind])<.1,head
    if kind=='Spider':
        tip = head + Vector((17,0,0))
        tilt = 19
    else:
        neck = pivot('Neck')
        tip = neck + Matrix.Rotation(radians(pitch),3,'Y') @ (head-neck)
        tilt = pitch + 8
    rotation = Matrix.Rotation(radians(tilt),3,'Y')
    group = mesh.vertex_groups['Head'].index
    points = [tip+rotation @ ((mesh.matrix_world @ v.co)*100-head)
              for v in mesh.data.vertices if any(g.group==group and g.weight>.95 for g in v.groups)]
    def nearest(x):
        return min((camera+Vector((x,0,0))-p).length for p in points)
    print(f'{kind} head samples {len(points)} previous {nearest(0):.1f} cm current {nearest(setback):.1f} cm',flush=True)
    assert nearest(setback)>55 and nearest(setback)>nearest(0)
