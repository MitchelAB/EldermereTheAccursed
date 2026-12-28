"""Carved altar for dungeon interaction markers. Blender 5.3, background, -t 2.

All profile measurements are centimetres. UV0 shares the crypt font's 240 cm
stone scale. Preserve the original checkpoint hit shape when dressing the map.
"""
import sys
from pathlib import Path
from random import Random

import bpy
import bmesh
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT))
from font_study import (STONE, IRON, TRIM, LIQUID, FINISHES, material, vertex, face,
                        connect, turned, ornament, pi, sin, cos, polys, verts, slots)

NAME = 'SM_CryptAltar'


def slab(profile):
    """Cut-corner masonry courses. Localised chips only on the exposed lip."""
    rng = Random(731)
    marks = {}
    for side in (0,2,4,6):
        marks[side] = []
        for mid in (.19,.47,.79):
            centre = mid + rng.uniform(-.065,.065)
            width = rng.uniform(.008,.022) * (1 if side%4 == 0 else 1.6)
            marks[side].extend(((centre-width,0.),(centre,rng.uniform(.6,2.25)),
                                (centre+width*.42,rng.uniform(.28,1.0)),(centre+width,0.)))
    for j,(w,d,cut,z,slot,wear) in enumerate(profile):
        outline = [(-w+cut,-d),(w-cut,-d),(w,-d+cut),(w,d-cut),
                   (w-cut,d),(-w+cut,d),(-w,d-cut),(-w,-d+cut)]
        loop = []
        for side,(x,y) in enumerate(outline):
            xx,yy = outline[(side+1)%8]
            loop.append(vertex(x,y,z))
            for f,chip in marks.get(side,[]):
                a = side*pi/4
                amount = chip*wear
                loop.append(vertex(x+(xx-x)*f-sin(a)*amount,
                                   y+(yy-y)*f+cos(a)*amount,z-amount*.48))
        if j:
            connect(last,loop,profile[j-1][4])
        if j in (0,len(profile)-1):
            centre = vertex(0,0,z)
            for i in range(len(loop)):
                face((centre,loop[i-1],loop[i]),slot)
        last = loop


def masonry():
    slab([(83,50,8,0,STONE,0),(84,51,8,1,STONE,0),(84,51,8,7,STONE,.54),
          (81,48,8,10,STONE,.3),(81,48,8,11,IRON,0),(79,46,8,11.8,IRON,0),
          (79,46,8,13.3,STONE,0),(80,47,8,14.2,STONE,0),(80,47,8,16.2,STONE,.5),
          (75,42,8,19,STONE,0),(72,39,8,21,STONE,0),(72,39,8,67,STONE,0),
          (74,41,8,69,STONE,0),(77,44,8,71,STONE,0),(78,45,8,72.8,IRON,0),
          (78,45,8,74,TRIM,0),(80,47,8,74.6,STONE,0),(82,49,8,77,STONE,0),
          (85,52.5,8,78.5,IRON,0),(85,52.5,8,79.5,STONE,0),(87.5,55,8,81.2,STONE,0),
          (87.5,55,8,86.7,STONE,1),(85.5,53,8,88.8,STONE,.43),(82.5,50,8,89,STONE,0),
          (79.5,47,8,89,IRON,0),(78.6,46.1,8,88.6,TRIM,0),(78,45.5,8,88.6,IRON,0),
          (77.2,44.7,8,89,STONE,0)])
    for x in (-67,67):
        for y in (-34,34):
            turned([(9.9,16,STONE),(9.9,20,STONE),(8.8,21,IRON),(8.8,22,TRIM),
                    (8.8,22.6,STONE),(8,24,STONE),(7,26.5,IRON),(7,28,STONE),
                    (6.7,29,STONE),(6.7,61,IRON),(7,61.6,IRON),(7,63,STONE),
                    (8.6,65,STONE),(9.2,66,TRIM),(9.2,66.6,IRON),(9.5,67,STONE),
                    (9.5,69,STONE),(10.1,70,STONE),(10.1,74.4,STONE)],8,x,y)
            # A pair of supporting colonnettes on either side of each corner.
            for xx,yy in ((x*.811,y*1.13),(x*1.068,y*.60)):
                turned([(3.8,18.5,STONE),(3.8,22,IRON),(3.5,23.2,STONE),
                        (3,25,STONE),(3,64,IRON),(3.5,65,STONE),(4,68,STONE),
                        (4,72,STONE)],8,xx,yy)


def tracery():
    arch = [(-8,-20),(8,-20),(8,5),(7.55,9),(6.3,12.6),(4,16.2),
            (0,20.6),(-4,16.2),(-6.3,12.6),(-7.55,9),(-8,5)]
    # Taller central lights, deeply shadowed returns and stone cusp ribs.
    for a,depth,count in ((0,72,2),(pi,72,2),(pi/2,39,5),(-pi/2,39,5)):
        for index in range(count):
            u = (index-(count-1)/2)*18.8
            ornament(a,arch,[(1,depth-.5,STONE),(1,depth+1.35,STONE),
                     (.925,depth+2.14,STONE),(.86,depth+2.14,STONE),
                     (.79,depth+1.12,IRON),(.72,depth+.28,IRON)],44,u)
            for offset in (-2.45,2.45):
                ornament(a,[(x*.27,y*.55) for x,y in arch],
                         [(1,depth+.17,STONE),(1,depth+1.1,STONE),
                          (.86,depth+1.34,STONE),(.73,depth+.72,IRON)],41.4,u+offset)
            rose = [(cos(k*pi/16)*(2.6+.48*cos(k*pi/4)),sin(k*pi/16)*(2.6+.48*cos(k*pi/4)))
                    for k in range(32)]
            ornament(a,rose,[(1,depth+.15,IRON),(1,depth+1,TRIM),
                     (.82,depth+1.15,TRIM),(.68,depth+.6,IRON)],55,u)


def inlay(angle, path, layers, cx=0.,cy=0.):
    for i,(size,z,slot) in enumerate(layers):
        loop = [vertex(cx+(x*size)*cos(angle)-(y*size)*sin(angle),
                       cy+(x*size)*sin(angle)+(y*size)*cos(angle),z) for x,y in path]
        if i:
            connect(prev,loop,layers[i-1][2])
        else:
            face(reversed(loop),slot)
        prev = loop
    face(prev,slot)


def rosette():
    # Brass dial sunk into the cap. Four longer leaves recall the original cue.
    turned([(33.2,88.7,IRON),(33.2,89.17,TRIM),(32.6,89.38,TRIM),
            (31.35,89.38,IRON),(30.85,89.16,IRON),(29.3,89.16,TRIM),
            (28.9,89.44,TRIM),(28.45,89.44,IRON),(28,89.18,IRON)],64)
    leaf = [(-.65,1.4),(-.42,3.6),(.1,4.4),(.53,3.18),(1,0),(.53,-3.18),
            (.1,-4.4),(-.42,-3.6),(-.65,-1.4),(-1,0)]
    for k in range(12):
        a = k*pi/6
        path = [(x*(10.6 if k%3 == 0 else 8.8),y) for x,y in leaf]
        inlay(a,path,[(1,89.07,TRIM),(1,89.58,TRIM),(.83,89.73,TRIM),
                      (.73,89.52,LIQUID if k%3 == 0 else STONE)],16.8*cos(a),16.8*sin(a))
    for k in range(4):
        a = pi*k/2
        inlay(a,[(3.8,0),(-1.7,2.8),(-.9,0),(-1.7,-2.8)],
              [(1,88.84,IRON),(1,89.45,TRIM),(.68,89.57,LIQUID)],35.9*cos(a),35.9*sin(a))
    turned([(6.5,88.95,IRON),(6.5,89.55,TRIM),(5.7,90,TRIM),
            (4.7,90,IRON),(4,89.65,LIQUID)],24)
    for direction in (0,pi):
        inlay(direction,[(-13,0),(-4,2.7),(0,5.2),(4,2.7),(16,0),(4,-2.7),
                         (0,-5.2),(-4,-2.7)],[(1,88.75,IRON),(1,89.28,TRIM),
                         (.78,89.48,IRON)],55*cos(direction),0)


def export():
    mesh = bpy.data.meshes.new(NAME)
    mesh.from_pydata(verts,[],polys)
    for spec in FINISHES:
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
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'AltarStudy.blend'))


def verify():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')))
    obj, = bpy.context.scene.objects
    actual = [m.name for m in obj.data.materials]
    print('Round trip:',obj.dimensions[:],actual,len(obj.data.loop_triangles),'triangles')
    assert actual == [f[0] for f in FINISHES] and len(obj.data.uv_layers)==1
    assert (obj.dimensions-Vector((1.75,1.10,.90))).length < .0001
    assert obj.location.length < .0001 and abs(min((obj.matrix_world@v.co).z for v in obj.data.vertices))<.0001
    assert min(f.area for f in obj.data.polygons)>1e-10
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    assert all(edge.is_manifold for edge in bm.edges)
    bm.free()


def preview():
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'AltarStudy.blend'))
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 8
    scene.cycles.max_bounces = 3
    scene.render.resolution_x,scene.render.resolution_y = 960,720
    scene.render.resolution_percentage = 100
    scene.world = bpy.data.worlds.new('Study')
    scene.world.color = (.091,.102,.13)
    bpy.ops.mesh.primitive_plane_add(size=30,location=(0,0,-.001))
    bpy.context.object.data.materials.append(bpy.data.materials['FontIron'])
    for pos,power,color in [((-1.75,-1.9,2.95),210,(1,.75,.53)),((2.2,.95,2.35),310,(.6,.82,1))]:
        bpy.ops.object.light_add(type='AREA',location=pos)
        lamp = bpy.context.object
        lamp.data.energy,lamp.data.color,lamp.data.size = power,color,1.25
        lamp.rotation_euler = (Vector((0,0,.6))-lamp.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(2.45,-4.6,3.7))
    cam = scene.camera = bpy.context.object
    cam.rotation_euler = (Vector((0,0,.49))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens = 86
    scene.render.filepath = str(ROOT/'AltarReview.png')
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = 'NONE'
    bpy.context.scene.unit_settings.system = 'METRIC'
    masonry()
    tracery()
    rosette()
    export()
    verify()
    preview()
