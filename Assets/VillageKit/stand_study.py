"""Blender 5.3, two threads. Free-standing oak display under each hand conduit.

Center at pickup location + (10.1, 0, -102) cm, no collision. The pickup is
only read for fitting and preview. Its actor retains all interaction bounds.
"""
from pathlib import Path
import sys
import bpy
import bmesh
from mathutils import Vector
from mathutils.bvhtree import BVHTree

ROOT = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT))
from font_study import (STONE as OAK, IRON, TRIM, material, FINISHES, vertex, face,
                        connect, turned, ornament, pi, cos, sin, polys, verts, slots)

NAME = 'SM_CryptStand'
WAND = 'SM_StagingHandConduit'
SOURCE = ROOT.parent / 'StagingConduit' / (WAND+'.fbx')
SPECS = [('CryptOak',(.138,.063,.027),.69,0),*FINISHES[1:3]]
MID = 10.1
RESTS = (-1.4,13.2)


def wand():
    bpy.ops.import_scene.fbx(filepath=str(SOURCE))
    obj = bpy.data.objects[WAND]
    obj.location = (-MID*.01,0,1.02)
    bpy.context.view_layer.update()
    return obj


def fit():
    obj = wand()
    points = [(obj.matrix_world@v.co)*100 for v in obj.data.vertices]
    # Minimum triangle height within the width of each brass pad. Clipping
    # against both edges also accounts for shaft faces spanning the whole pad.
    def contact(x):
        floor = 999.
        for tri in obj.data.loop_triangles:
            path = [points[i] for i in tri.vertices]
            for edge, direction in ((x-.7,1),(x+.7,-1)):
                result = []
                for i,p in enumerate(path):
                    q = path[i-1]
                    if (p.x-edge)*(q.x-edge)<0:
                        result.append(p.lerp(q,(edge-p.x)/(q.x-p.x)))
                    if direction*(p.x-edge)>=0:
                        result.append(p)
                path = result
            if path:
                floor = min(floor,*(p.z for p in path))
        assert 99 < floor < 102
        return floor-.012
    heights = [contact(r-MID) for r in RESTS]
    assert min(p.z for p in points)>99
    print('Conduit underside',min(p.z for p in points),'cm. Cradle heights',heights)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    return heights


def plank(w,d,z,h,slot=OAK,cut=.42,x=0.,y=0.):
    w,d = w*.5,d*.5
    bevel = min(cut*.53,h*.24)
    for j,(base,inset) in enumerate(((z,bevel),(z+bevel,0),(z+h-bevel,0),(z+h,bevel))):
        a,b = w-inset,d-inset
        c = min(cut,a*.65,b*.65)
        ring = [vertex(x+u,y+v,base) for u,v in ((-a+c,-b),(a-c,-b),(a,-b+c),(a,b-c),
                    (a-c,b),(-a+c,b),(-a,b-c),(-a,-b+c))]
        if j:
            connect(prev,ring,slot)
        else:
            face(reversed(ring),slot)
        prev = ring
    face(prev,slot)


def frame():
    # Pegged stretcher shelf, octagonal turned oak feet and wrought ferrules.
    for x in (-18,18):
        for y in (-10.6,10.6):
            turned([(3.55,0,IRON),(3.8,.3,IRON),(3.8,2.1,TRIM),(3.6,2.44,OAK),
                    (3.6,6,OAK),(3.15,7.4,OAK),(3.15,11,IRON),(3.28,11.25,IRON),
                    (3.28,12.85,OAK),(3.64,13.23,OAK),(3.64,16.4,OAK),
                    (3.26,17.34,TRIM),(3.26,18,OAK),(2.62,20.5,OAK),
                    (2.36,34,OAK),(2.75,58,OAK),(2.95,61,IRON),(3,61.3,IRON),
                    (3,62.5,TRIM),(2.87,62.8,OAK),(2.87,65,OAK),(3.47,66.3,OAK),
                    (3.47,69,IRON),(3.5,69.5,OAK),(3.5,85,IRON),
                    (3.7,85.3,IRON),(3.7,88,TRIM),(3.45,88.6,OAK),(3.45,90,OAK)],8,x,y)
    plank(43.2,28.2,13.4,2.9)
    plank(43.4,28.4,15.25,.5,IRON)
    # Two long and two short carved aprons. The arch cutouts have structural
    # returns into each leg, rather than a closed box behind the tracery.
    for a,d,span in ((pi/2,10.6,18),(-pi/2,10.6,18),(0,18,10.6),(pi,18,10.6)):
        curve = [(-1,-12),(-.8,-12),(-.755,-6),(-.635,-2),(-.47,.65),
                 (-.24,2.86),(0,4.8),(.24,2.86),(.47,.65),(.635,-2),
                 (.755,-6),(.8,-12),(1,-12),(1,10),(-1,10)]
        ornament(a,[(x*span,z) for x,z in curve],
                 [(1,d-1.15,OAK),(1,d+1.72,OAK),(.975,d+2.08,OAK)],79)
        for direction in (-1,1):
            for ratio,z,size in ((.51,83.1,3.4),(.18,86.15,1.4)):
                ornament(a,[(0,-size),(.7*size,0),(0,size),(-.7*size,0)],
                         [(1,d+1.95,IRON),(1,d+2.24,IRON),(.68,d+2.45,TRIM),(.46,d+2.52,IRON)],
                         z,direction*span*ratio)
    plank(45,29,88.7,1.55)
    plank(46.3,30.4,90.15,.9,IRON)
    plank(47,31.1,91,.74,TRIM)
    for i in (-1,0,1):
        plank(49,10.94,91.68,3.6,OAK,.38,0,i*11.03)
    # Slim terminal straps. Their fasteners sit far beyond the pickup.
    for x in (-21.6,21.6):
        plank(2.2,32.96,95.19,.31,IRON,.18,x)
        for y in (-13,-6,6,13):
            turned([(.51,95.44,TRIM),(.54,95.56,TRIM),(.3,95.82,TRIM)],8,x,y)
    plank(39,12,95.2,.46,IRON,.87)
    plank(38,11,95.58,.32,TRIM,.78)
    plank(37.35,10.35,95.84,.29,OAK,.7)


def cradles(heights):
    for r,z in zip(RESTS,heights):
        x = r-MID
        turned([(2.28,96,IRON),(2.32,96.35,IRON),(1.89,96.69,TRIM),
                (1.36,96.89,IRON),(1.03,97.24,IRON),(.97,z-1.14,TRIM),
                (1.05,z-.89,IRON),(1.43,z-.6,IRON)],12,x)
        plank(1.4,5.85,z-.8,.8,TRIM,.12,x)
        for y in (-2.6,2.6):
            turned([(.385,z-.56,TRIM),(.365,z+1.66,TRIM),(.43,z+1.87,TRIM),
                    (.36,z+2.08,TRIM),(.15,z+2.18,TRIM)],8,x,y)


def export():
    mesh = bpy.data.meshes.new(NAME)
    mesh.from_pydata(verts,[],polys)
    for spec in SPECS:
        mat = material(*spec)
        if spec[0]=='CryptOak':
            nodes = mat.node_tree.nodes
            noise = next(n for n in nodes if n.type=='TEX_NOISE')
            mapping = nodes.new('ShaderNodeMapping')
            mapping.location = (-995,0)
            mapping.inputs['Scale'].default_value = (1.28,22,1)
            uv = nodes.new('ShaderNodeTexCoord')
            uv.location = (-1200,0)
            mat.node_tree.links.new(uv.outputs['UV'],mapping.inputs['Vector'])
            mat.node_tree.links.new(mapping.outputs['Vector'],noise.inputs['Vector'])
        mesh.materials.append(mat)
    mesh.polygons.foreach_set('material_index',slots)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.normal_update()
    layer = bm.loops.layers.uv.new('UV0')
    for f in bm.faces:
        axis = max(range(3),key=lambda i:abs(f.normal[i]))
        upright = axis!=2 and f.calc_center_median().z<.69
        for loop in f.loops:
            x,y,z = loop.vert.co
            u,v = ((y,z),(-x,z),(x,y))[axis]
            if upright:
                u,v = v,-u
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
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'StandStudy.blend'))


def verify():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')))
    obj, = bpy.context.scene.objects
    actual = [m.name for m in obj.data.materials]
    assert actual == [f[0] for f in SPECS] and len(obj.data.uv_layers)==1
    assert obj.location.length < .0001
    assert min(f.area for f in obj.data.polygons)>1e-10
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    assert all(edge.is_manifold for edge in bm.edges)
    bm.free()
    hand = wand()
    def tree(model):
        return BVHTree.FromPolygons([model.matrix_world@v.co for v in model.data.vertices],
                                    [p.vertices[:] for p in model.data.polygons])
    overlaps = tree(obj).overlap(tree(hand))
    print('Stand cm:',tuple(100*obj.dimensions),actual,len(obj.data.loop_triangles),'triangles')
    print('Intersections with existing hand conduit:',len(overlaps))
    assert not overlaps
    assert abs(min((obj.matrix_world@v.co).z for v in obj.data.vertices)) < .0001


def preview():
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'StandStudy.blend'))
    wand()
    for obj in bpy.context.scene.objects:
        if obj.name.startswith('UCX_'):
            obj.hide_render = True
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 8
    scene.cycles.max_bounces = 3
    scene.render.resolution_x,scene.render.resolution_y = 660,860
    scene.render.resolution_percentage = 100
    scene.world = bpy.data.worlds.new('Study')
    scene.world.color = (.11,.13,.16)
    bpy.ops.mesh.primitive_plane_add(size=30,location=(0,0,-.0003))
    bpy.context.object.data.materials.append(bpy.data.materials['FontIron'])
    for pos,power,color in [((-1.65,-1.9,2.5),295,(1,.75,.53)),((1.75,.6,2.1),245,(.6,.82,1))]:
        bpy.ops.object.light_add(type='AREA',location=pos)
        lamp = bpy.context.object
        lamp.data.energy,lamp.data.color,lamp.data.size = power,color,1.25
        lamp.rotation_euler = (Vector((0,0,.64))-lamp.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(1.3,-2.8,1.75))
    cam = scene.camera = bpy.context.object
    cam.rotation_euler = (Vector((0,0,.54))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens = 87
    scene.render.filepath = str(ROOT/'StandStudy.png')
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    heights = fit()
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = 'NONE'
    bpy.context.scene.unit_settings.system = 'METRIC'
    frame()
    cradles(heights)
    export()
    verify()
    preview()
