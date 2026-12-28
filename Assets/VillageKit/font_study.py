"""Original crypt station study, Blender 5.3. Run in background with -t 2.

Dimensions below in centimetres. One static mesh with a floor pivot and four
override slots. Use the existing invisible game station for interaction.
"""
import math
from pathlib import Path

import bpy
import bmesh
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
NAME = 'SM_CryptFont'
STONE, IRON, TRIM, LIQUID = range(4)
FINISHES = (
    ('FontStone', (.225, .195, .158), .82, 0),
    ('FontIron', (.075, .073, .071), .48, .78),
    ('FontTrim', (.32, .183, .073), .44, .74),
    ('FontLiquid', (.023, .147, .17), .17, .0),
)
verts, polys, slots = [], [], []
pi, sin, cos = math.pi, math.sin, math.cos


def material(name, color, rough, metal):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1)
    mat.metallic = metal
    mat.roughness = rough
    mat.use_nodes = True
    nodes, link = mat.node_tree.nodes, mat.node_tree.links.new
    bsdf = nodes.get('Principled BSDF')
    bsdf.inputs['Base Color'].default_value = (*color, 1)
    bsdf.inputs['Roughness'].default_value = rough
    bsdf.inputs['Metallic'].default_value = metal
    noise = nodes.new('ShaderNodeTexNoise')
    noise.location = (-750, 10)
    noise.inputs['Scale'].default_value = 38 if not metal else 82
    noise.inputs['Detail'].default_value = 4
    bump = nodes.new('ShaderNodeBump')
    bump.location = (-330, -150)
    bump.inputs['Distance'].default_value = .0015 if not metal else .00042
    bump.inputs['Strength'].default_value = .43
    link(noise.outputs['Fac'], bump.inputs['Height'])
    link(bump.outputs['Normal'], bsdf.inputs['Normal'])
    tint = nodes.new('ShaderNodeValToRGB')
    tint.location = (-420, 180)
    for stop, factor in zip(tint.color_ramp.elements, (.36, 1.32)):
        stop.color = (*(c * factor for c in color), 1)
    link(noise.outputs['Fac'], tint.inputs['Fac'])
    link(tint.outputs['Color'], bsdf.inputs['Base Color'])
    return mat


def vertex(x, y, z):
    verts.append((x * .01, y * .01, z * .01))
    return len(verts)-1


def face(points, slot):
    polys.append(tuple(points))
    slots.append(slot)


def connect(ring, other, slot):
    for i in range(len(ring)):
        face((ring[i-1], ring[i], other[i], other[i-1]), slot)


def turned(profile, sides=8, x=0., y=0.):
    """Apothems, heights, and material of each course up to the next ring."""
    for j, (radius, z, slot) in enumerate(profile):
        r = radius / cos(pi/sides)
        loop = [vertex(x+r*cos((2*i-1)*pi/sides), y+r*sin((2*i-1)*pi/sides), z)
                for i in range(sides)]
        if j:
            connect(last, loop, profile[j-1][2])
        else:
            face(reversed(loop), slot)
        last = loop
    face(last, slot)


def ornament(angle, contour, bands, z, u=0.):
    """Stepped relief built outwards from the face of the pier."""
    for j, (scale, depth, slot) in enumerate(bands):
        loop = [vertex(depth*cos(angle)-(u+a*scale)*sin(angle),
                       depth*sin(angle)+(u+a*scale)*cos(angle), z+b*scale) for a, b in contour]
        if j:
            connect(last, loop, bands[j-1][2])
        else:
            face(reversed(loop), slot)
        last = loop
    face(last, slot)


def build():
    # Heavy footing, retreating base mouldings, pier, bell, collar and hollow lip.
    turned([(40.4,0,STONE),(41,.7,STONE),(41,6.3,STONE),(39.4,8,STONE),
            (39.4,9.2,STONE),(36.5,10.4,IRON),(36.5,11.9,STONE),(37,12.4,STONE),
            (37,15.1,STONE),(32,18,STONE),(30,22,STONE),(30,24,IRON),
            (30.4,24.3,IRON),(30.4,26.7,TRIM),(28.7,27.3,STONE),(25.3,29.6,STONE),
            (24,32,STONE),(24,91,STONE),(26,94,STONE),(28.3,95,IRON),
            (28.3,97.2,TRIM),(28.6,97.7,IRON),(28.6,100,STONE),(29.6,101,STONE),
            (30.5,104,STONE),(33.3,107,STONE),(37.1,109.4,STONE),(38.7,110.5,IRON),
            (39,111.1,IRON),(39,113.6,TRIM),(39.6,114,STONE),(39.6,127,IRON),
            (39.2,127.4,IRON),(39.2,129.9,TRIM),(40.3,130.3,STONE),(41,131.1,STONE),
            (41,136.9,STONE),(39.6,139,STONE),(34.9,139,STONE),(33.7,137.8,STONE),
            (33.7,135,IRON),(32.8,133,IRON),(30.8,129,IRON),(26.1,125,IRON)])
    # Recessed water surface with a shallow meniscus.
    turned([(33.8,135.1,LIQUID),(33.8,136.1,LIQUID),(32.9,136,LIQUID)])
    diamond = [(0,-1),(1,0),(0,1),(-1,0)]
    lancet = [(-7.8,-25),(7.8,-25),(7.8,9),(7.4,13),(6.3,17),
              (4.1,21),(0,26),(-4.1,21),(-6.3,17),(-7.4,13),(-7.8,9)]
    for i in range(8):
        a = i*pi/4
        # Faceted shafts at arrises. Ends die into the capital and foot.
        edge = a+pi/8
        turned([(2.9,27,IRON),(2.9,30,STONE),(2.35,31.5,STONE),(2.35,33,TRIM),
                (1.95,33.6,STONE),(1.95,89.5,TRIM),(2.6,90,STONE),(2.6,92.4,STONE),
                (3.05,93.3,IRON),(3.05,95.2,IRON)],8,25.6*cos(edge),25.6*sin(edge))
        ornament(a,lancet,[(1,23.7,STONE),(1,24.8,STONE),(.94,25.5,STONE),
                            (.89,25.5,STONE),(.84,24.58,IRON),(.8,24.3,IRON)],61)
        for u in (-3.0,3.0):
            slim=[(x*.318,y*.56) for x,y in lancet]
            ornament(a,slim,[(1,24.2,IRON),(1,24.8,TRIM),(.88,25,IRON),
                              (.8,24.73,IRON)],56.5,u)
        ornament(a,[(x*2.9,z*4.8) for x,z in diamond],
                 [(1,24.2,IRON),(1,24.92,TRIM),(.79,25.4,TRIM),(.55,25.1,IRON)],76.3)
        # Bezel and tinted sight glass. Matches the pool without requiring a glow.
        ornament(a,[(-8,-1.7),(-6,-2.6),(6,-2.6),(8,-1.7),(8,1.7),
                    (6,2.6),(-6,2.6),(-8,1.7)],
                 [(1,39.4,IRON),(1,40.05,IRON),(.89,40.48,TRIM),
                  (.75,40.48,IRON),(.68,40.08,LIQUID)],120.5)
        for u in (-12,12):
            ornament(a,[(x*2.3,z*5.8) for x,z in diamond],
                     [(1,39.45,IRON),(1,39.97,IRON),(.82,40.35,IRON)],120.5,u)
            ornament(a,diamond,[(1,40.2,TRIM),(.77,40.73,TRIM),(.32,40.86,TRIM)],120.5,u)


def finish():
    mesh = bpy.data.meshes.new(NAME)
    mesh.from_pydata(verts, [], polys)
    for finish in FINISHES:
        mesh.materials.append(material(*finish))
    mesh.polygons.foreach_set('material_index', slots)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bmesh.ops.triangulate(bm, faces=list(bm.faces))
    bm.normal_update()
    uv = bm.loops.layers.uv.new('UV0')
    for f in bm.faces:
        axis = max(range(3), key=lambda k: abs(f.normal[k]))
        for p in f.loops:
            x,y,z = p.vert.co
            u,v = ((y,z),(-x,z),(x,y))[axis]
            p[uv].uv = ((u if f.normal[axis]>0 else -u)/2.4,v/2.4)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(NAME, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.context.view_layer.update()
    bpy.ops.export_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')),use_selection=True,
                             apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
                             axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'FontStudy.blend'))


def verify():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')))
    obj, = bpy.context.scene.objects
    actual = [m.name for m in obj.data.materials]
    print('Round trip:',obj.dimensions[:],actual,len(obj.data.loop_triangles),'triangles')
    assert actual == [f[0] for f in FINISHES] and len(obj.data.uv_layers)==1
    assert (obj.dimensions-Vector((.82,.82,1.39))).length < .0001
    assert obj.location.length < .0001 and abs(min((obj.matrix_world@v.co).z for v in obj.data.vertices))<.0001
    assert min(f.area for f in obj.data.polygons)>1e-10
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    assert all(edge.is_manifold for edge in bm.edges)
    bm.free()


def preview():
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'FontStudy.blend'))
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 8
    scene.cycles.max_bounces = 3
    scene.render.resolution_x,scene.render.resolution_y = 620,840
    scene.render.resolution_percentage = 100
    scene.world = bpy.data.worlds.new('Study')
    scene.world.color = (.091,.102,.13)
    bpy.ops.mesh.primitive_plane_add(size=30,location=(0,0,-.001))
    bpy.context.object.data.materials.append(bpy.data.materials['FontIron'])
    for pos, power, color in [((-1.65,-1.8,2.55),190,(1,.75,.53)),((1.9,.95,2.8),295,(.6,.82,1))]:
        bpy.ops.object.light_add(type='AREA',location=pos)
        lamp = bpy.context.object
        lamp.data.energy,lamp.data.color,lamp.data.size = power,color,1.25
        lamp.rotation_euler = (Vector((0,0,.8))-lamp.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(1.32,-3.8,2.5))
    cam = scene.camera = bpy.context.object
    cam.rotation_euler = (Vector((0,0,.745))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens = 81
    scene.render.filepath = str(ROOT/'FontReview.png')
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = 'NONE'
    bpy.context.scene.unit_settings.system = 'METRIC'
    build()
    finish()
    verify()
    preview()
