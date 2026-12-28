"""Modular floor apron for SM_CryptConduit. Blender 5.3, -b -t 2.

All dimensions in cm. Center on the pedestal origin at floor Z=0. Orient the
clipped back edge toward the wall (-Y in the blockout), use NoCollision.
The pedestal appears only in the preview and is never baked into the mesh.
"""
from pathlib import Path
from random import Random
import sys
import bpy
import bmesh
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT))
from font_study import (STONE, IRON, TRIM, FINISHES, material, vertex, face,
                        connect, pi, sin, cos, polys, verts, slots)

NAME = 'SM_CryptSurround'
INNER, OUTER, BACK = 47.4, 70.4, -46.15
RAND = Random(87103)


def clipped(points):
    """Keep the back two jamb stones within the foot's original depth."""
    result = []
    for i, end in enumerate(points):
        start = points[i-1]
        if (start[1] >= BACK) != (end[1] >= BACK):
            t = (BACK-start[1])/(end[1]-start[1])
            result.append((start[0]+t*(end[0]-start[0]), BACK))
        if end[1] >= BACK:
            result.append(end)
    return result


def flag(a, inner, outer, top, split=0):
    def corner(r, side):
        span = (r*sin(pi/12)-.18)/cos(pi/12)
        if split and side!=split:
            span = -.18
        return (r*cos(a)-span*side*sin(a), r*sin(a)+span*side*cos(a))

    profile = clipped([corner(inner,-1),corner(outer,-1),corner(outer,1),corner(inner,1)])
    if len(profile)<3:
        return
    c = Vector((sum(p[0] for p in profile)/len(profile),sum(p[1] for p in profile)/len(profile)))
    # A single local flake on some edges. Keep the bottom perimeter unchanged.
    outline = []
    for i,p in enumerate(profile):
        start, end = Vector(p), Vector(profile[(i+1)%len(profile)])
        outline.append((start,RAND.uniform(.03,.33)))
        length = (end-start).length
        if length>10 and RAND.random()<.69:
            t = RAND.uniform(.29,.7)
            for dt,wear in [(-1.9,0),(-.25,.78),(.52,.52),(1.25,.05)]:
                outline.append((start.lerp(end,t+dt/length),wear))
    for j,(inset,z) in enumerate(((0,0),(0,top-.42),(.54,top))):
        loop = []
        for p,wear in outline:
            q = p+(c-p).normalized()*(inset+wear if j==2 else 0)
            loop.append(vertex(q.x,q.y,z-(wear*.47 if j==1 else 0)))
        if j:
            connect(last,loop,STONE)
        if j!=1:
            centre = vertex(c.x,c.y,z)
            for i in range(len(loop)):
                face((centre,loop[i-1],loop[i]),STONE)
        last = loop


def key(a, r, z):
    """Small forged pavement cramps with a narrow brass border."""
    contour = [(-6,0),(-2,-1.36),(0,-2.75),(2,-1.36),(6,0),(2,1.36),(0,2.75),(-2,1.36)]
    for i,(size,h,slot) in enumerate(((1,-.15,IRON),(1,.06,TRIM),(.83,.14,TRIM),
                                     (.67,.14,IRON),(.55,.06,IRON))):
        ring = [vertex((r+x*size)*cos(a)-y*size*sin(a),(r+x*size)*sin(a)+y*size*cos(a),z+h)
                for x,y in contour]
        if i:
            connect(last,ring,previous)
        else:
            face(reversed(ring),slot)
        previous,last = slot,ring
    face(last,slot)


def geometry():
    for i in range(-2,9):
        a = i*pi/6
        top = 1.49+RAND.uniform(-.09,.07)
        flag(a,INNER,63.7,top)
        if -1<=i<=7:
            key(a,55.55,top)
        # Split each straight outer course down its centre to keep the inner
        # bearing parallel with the first rank and the mortar line even.
        for sign in (-1,1):
            flag(a,64.10,OUTER,.96+RAND.uniform(-.04,.04),sign)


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
        axis = max(range(3),key=lambda i:abs(f.normal[i]))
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
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'SurroundStudy.blend'))


def verify():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')))
    obj, = bpy.context.scene.objects
    actual = [m.name for m in obj.data.materials]
    assert actual == [f[0] for f in FINISHES[:3]] and len(obj.data.uv_layers)==1
    assert obj.location.length < .0001
    assert min(f.area for f in obj.data.polygons)>1e-10
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    assert all(edge.is_manifold for edge in bm.edges)
    bm.free()
    points = [100*(obj.matrix_world@v.co) for v in obj.data.vertices]
    bounds = [(min(p[i] for p in points),max(p[i] for p in points)) for i in range(3)]
    assert abs(bounds[2][0]) < .001 and bounds[2][1]<1.71
    # Compare every triangle against the real base profile using its 12 face planes.
    bpy.ops.import_scene.fbx(filepath=str(ROOT/'SM_CryptConduit.fbx'))
    pedestal = bpy.data.objects['SM_CryptConduit']
    normals = [Vector((cos(i*pi/6),sin(i*pi/6),0)) for i in range(12)]
    footprint = [100*(pedestal.matrix_world@v.co) for v in pedestal.data.vertices]
    supports = [max(n.dot(v) for v in footprint) for n in normals]
    clearance = min(max(min(n.dot(points[i])-d for i in tri.vertices)
                        for n,d in zip(normals,supports)) for tri in obj.data.loop_triangles)
    wall_gap = -286.152596+bounds[1][0]-(-341)
    print('Round trip bounds cm:',bounds,actual,len(obj.data.loop_triangles),'triangles')
    print('Pedestal clearance lower bound:',clearance,'cm. Back wall:',wall_gap,'cm.')
    assert clearance>.53 and wall_gap>8 and bounds[0][0]-35 > -155


def preview():
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'SurroundStudy.blend'))
    with bpy.data.libraries.load(str(ROOT/'ConduitStudy.blend')) as (_, data):
        data.objects = ['SM_CryptConduit']
    bpy.context.collection.objects.link(data.objects[0])
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 7
    scene.cycles.max_bounces = 3
    scene.render.resolution_x,scene.render.resolution_y = 880,720
    scene.render.resolution_percentage = 100
    scene.world = bpy.data.worlds.new('Study')
    scene.world.color = (.091,.102,.13)
    bpy.ops.mesh.primitive_plane_add(size=30,location=(0,0,-.0003))
    bpy.context.object.data.materials.append(bpy.data.materials['FontIron'])
    for pos,power,color in [((-1.65,1.9,2.5),215,(1,.75,.53)),((1.75,-.6,2.1),185,(.6,.82,1))]:
        bpy.ops.object.light_add(type='AREA',location=pos)
        lamp = bpy.context.object
        lamp.data.energy,lamp.data.color,lamp.data.size = power,color,1.25
        lamp.rotation_euler = (Vector((0,0,.24))-lamp.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(1.08,2.3,2.45))
    cam = scene.camera = bpy.context.object
    cam.rotation_euler = (Vector((0,.09,.09))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens = 67
    scene.render.filepath = str(ROOT/'SurroundStudy.png')
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = 'NONE'
    bpy.context.scene.unit_settings.system = 'METRIC'
    geometry()
    export()
    verify()
    preview()
