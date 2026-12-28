"""Freestanding landing arch. Blender 5.3, -b -t 2.

Floor pivot. X through passage, Y across. Clear rectangle 240 x 265 cm.
At (1140,630,153) it fits beyond the existing stair retaining walls.
"""
from pathlib import Path
from random import Random
from math import acos
import sys
import bpy
import bmesh
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0,str(ROOT))
from font_study import (STONE, IRON, TRIM, FINISHES, material, vertex, face,
                        connect, turned, ornament, pi, cos, sin, polys, verts, slots)

NAME = 'SM_CryptExitArch'
SPRING = 265.
rng = Random(45)


def course(points, depth, wear, slot=STONE):
    """Worn edges on both faces, full through-stone between the reveals."""
    centre = sum((Vector(p) for p in points),Vector((0,0)))/len(points)
    offsets = [(centre-Vector(p)).normalized()*wear*rng.uniform(.65,1.38) for p in points]
    for j,(x,f) in enumerate(((-depth,1),(-depth+wear,0),(depth-wear,0),(depth,1))):
        ring = [vertex(x,p[0]+f*v.x,p[1]+f*v.y) for p,v in zip(points,offsets)]
        if j:
            connect(last,ring,slot)
        else:
            face(reversed(ring),slot)
        last = ring
    face(last,slot)


def jamb(side):
    def block(inner,outer,bottom,top,depth,wear=.8,slot=STONE):
        course([(side*inner,bottom),(side*outer,bottom),
                (side*outer,top),(side*inner,top)],depth,wear,slot)
    block(120,153,0,12,26,1.35)
    block(120.5,152.5,12.2,15.2,25.5,.36,IRON)
    block(121,152,15.3,21.8,24.4)
    block(121.7,151.3,22,27,21.4)
    for i in range(9):
        block(122+rng.uniform(0,.42),151-rng.uniform(0,.42),27.2+24*i,
              50.92+24*i,rng.uniform(15.78,16.12),1.23)
    block(121,152,243.2,247.1,19.5,.8)
    block(120.7,152.3,247.3,251,22.4,.65)
    block(120,153,251.2,258.1,24.6,.93)
    block(120.4,152.6,258.2,260,24.9,.27,IRON)
    block(120,153,260.2,265,26,.85)
    for direction in (-1,1):
        x = direction*16.7
        for y,r in ((126.9,3.4),(136.5,6.7),(146.1,3.4)):
            turned([(r*1.18,26.2,STONE),(r*1.18,31,IRON),(r*1.12,32,TRIM),
                    (r*1.1,32.45,STONE),(r,34,STONE),(r,130,STONE),(r*1.06,131,IRON),
                    (r*1.08,133,TRIM),(r*1.1,133.6,STONE),(r,134.4,STONE),
                    (r,237,STONE),(r*1.08,238.6,TRIM),(r*1.08,239.3,IRON),
                    (r*1.14,240.5,STONE),(r*1.18,243,STONE),(r*1.18,251.5,STONE)],
                   8,x,side*y)
        for z in (132,254.7):
            ornament(0 if direction==1 else pi,[(0,-3.9),(3.25,0),(0,3.9),(-3.25,0)],
                     [(1,23.25,IRON),(1,25,IRON),(.72,25.3,TRIM),(.39,25.6,IRON)],
                     z,136.5*direction*side)


def arch(side,inner,outer,depth,pieces,wear,slot):
    # Two circular centres produce a true pointed arch. Each concentric
    # order terminates exactly at the same vertical joint over the opening.
    def point(r,t):
        angle = acos(44/r)*t
        return (side*(r*cos(angle)-44),SPRING+r*sin(angle))
    for i in range(pieces):
        a,b = (i+.006)/pieces,(i+.994)/pieces
        course([point(inner,a),point(outer,a),point(outer,b),point(inner,b)],
               depth+rng.uniform(-.13,.13),wear,slot)


def build():
    for side in (-1,1):
        jamb(side)
        arch(side,164,193,16,13,.96,STONE)
        arch(side,165.1,170.4,20,13,.78,STONE)
        arch(side,171.7,173.6,18.8,13,.27,IRON)
        arch(side,174.6,181.4,22.2,13,.9,STONE)
        arch(side,182.1,183.35,18,13,.2,TRIM)
        arch(side,185.4,193.6,19.5,13,.86,STONE)
    course([(-7.2,420),(7.2,420),(12.3,456),(-12.3,456)],24,1.4)
    for a in (0,pi):
        ornament(a,[(0,-13),(6.5,0),(0,13),(-6.5,0)],
                 [(1,23.7,IRON),(1,24.5,IRON),(.8,24.9,TRIM),(.61,25.4,IRON),
                  (.34,25.8,TRIM)],438)


def export():
    mesh = bpy.data.meshes.new(NAME)
    mesh.from_pydata(verts,[],polys)
    for spec in FINISHES[:3]:
        mesh.materials.append(material(*spec))
    mesh.polygons.foreach_set('material_index',slots)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.normal_update()
    layer = bm.loops.layers.uv.new('UV0')
    for f in bm.faces:
        axis = max(range(3),key=lambda k:abs(f.normal[k]))
        for loop in f.loops:
            x,y,z = loop.vert.co
            u,v = ((y,z),(-x,z),(x,y))[axis]
            loop[layer].uv = ((u if f.normal[axis]>0 else -u)/2.4,v/2.4)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(NAME,mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.context.view_layer.update()
    bpy.ops.export_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')),use_selection=True,
                             apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
                             axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'ExitArch.blend'))


def verify():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')))
    obj, = bpy.context.scene.objects
    actual = [m.name for m in obj.data.materials]
    assert actual == [f[0] for f in FINISHES[:3]] and len(obj.data.uv_layers)==1
    assert obj.location.length<.0001 and min(f.area for f in obj.data.polygons)>1e-10
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    assert all(edge.is_manifold for edge in bm.edges)
    bm.free()
    points = [100*(obj.matrix_world@v.co) for v in obj.data.vertices]
    bounds = [(min(p[i] for p in points),max(p[i] for p in points)) for i in range(3)]
    print('Verified bounds in cm:',bounds,actual,len(obj.data.loop_triangles),'triangles')
    assert abs(bounds[2][0])<.001 and max(abs(p.y) for p in points)<154
    assert min(p.x for p in points)+1140>1104
    for tri in obj.data.loop_triangles:
        xyz = [points[i] for i in tri.vertices]
        assert min(p.z for p in xyz)>=264.999 or min(p.y for p in xyz)>=119.999 or max(p.y for p in xyz)<=-119.999


def preview():
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 6
    scene.cycles.max_bounces = 2
    scene.render.resolution_x,scene.render.resolution_y = 610,800
    scene.render.resolution_percentage = 100
    scene.world = bpy.data.worlds.new('Study')
    scene.world.color = (.12,.14,.17)
    bpy.ops.mesh.primitive_plane_add(size=35,location=(0,0,-.001))
    bpy.context.object.data.materials.append(bpy.data.materials['FontIron'])
    for pos,power,color in [((-3,3,5),640,(1,.76,.54)),((1,-2,3),430,(.62,.83,1))]:
        bpy.ops.object.light_add(type='AREA',location=pos)
        lamp = bpy.context.object
        lamp.data.energy,lamp.data.color,lamp.data.size = power,color,2.
        lamp.rotation_euler = (Vector((0,0,2))-lamp.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(-9,2,2.03))
    cam = scene.camera = bpy.context.object
    cam.rotation_euler = (Vector((0,0,2.25))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens = 62
    scene.render.filepath = str(ROOT/'ExitArch.png')
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = 'NONE'
    bpy.context.scene.unit_settings.system = 'METRIC'
    build()
    export()
    verify()
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'ExitArch.blend'))
    preview()
