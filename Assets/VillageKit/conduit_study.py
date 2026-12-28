"""Crypt pedestal, Blender 5.3 -b -t 2 --python-exit-code 1 -P conduit_study.py.

The original project pedestal is a read-only source. Retain the body, stone
footprint and rim. Replace only its quartz with a caged violet mineral. This
is a decorative mesh, separate from the two hand-conduit pickup actors.
"""
import sys
from pathlib import Path
import bpy
import bmesh
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT))
from font_study import (STONE, IRON, TRIM, LIQUID, FINISHES, material, vertex, face,
                        connect, turned, pi, sin, cos, polys, verts, slots)

NAME = 'SM_CryptConduit'
SOURCE = ROOT.parent / 'StagingPedestal' / 'SM_StagingConduitPedestal.fbx'


def body():
    bpy.ops.import_scene.fbx(filepath=str(SOURCE))
    old = bpy.data.objects[SOURCE.stem]
    mapping = {'Pedestal_Granite':STONE, 'Pedestal_Recess':IRON,
               'Pedestal_OxidizedBronze':TRIM, 'Pedestal_SmokedQuartz':LIQUID}
    ids = [mapping[m.name] for m in old.data.materials]
    indices = {}
    for polygon in old.data.polygons:
        slot = ids[polygon.material_index]
        if slot == LIQUID:
            continue
        for i in polygon.vertices:
            if i not in indices:
                p = old.matrix_world @ old.data.vertices[i].co
                indices[i] = vertex(*(100*p))
        face([indices[i] for i in polygon.vertices],slot)
    assert abs(max(p[2] for p in verts)-1.045)<.0001
    bpy.ops.wm.read_factory_settings(use_empty=True)


def strap(points, width, depth, slot, closed=False):
    """Sweep a chamfered iron strap in a plane or along a curved stave."""
    path = list(map(Vector,points))
    normal = (path[1]-path[0]).cross(path[2]-path[1]).normalized()
    assert normal.length>.99
    rings = []
    for i,p in enumerate(path):
        prev = path[i-1] if i or closed else path[0]
        nxt = path[(i+1)%len(path)] if closed else path[min(i+1,len(path)-1)]
        side = normal.cross((nxt-prev).normalized())
        profile = [(-.7,-1),(.7,-1),(1,-.7),(1,.7),(.7,1),(-.7,1),(-1,.7),(-1,-.7)]
        ring = [vertex(*(p+side*(a*width*.5)+normal*(b*depth*.5))) for a,b in profile]
        if rings:
            connect(rings[-1],ring,slot)
        rings.append(ring)
    if closed:
        connect(rings[-1],rings[0],slot)
    else:
        face(reversed(rings[0]),slot)
        face(rings[-1],slot)


def mineral():
    # Asymmetric termination, rotated ridges and a small off-centre apex. The
    # blue-violet values come from the crystal's facets, not a large bloom.
    for j,(radius,z,dx,dy,twist) in enumerate(((5.4,102,0,0,0),(6.6,106,0,0,.06),
            (6.05,116,.15,.05,.04),(4.8,119.5,-.25,.26,.08),(.23,124,-.67,.47,.15))):
        ring = []
        for k in range(7):
            a = k*2*pi/7+twist
            r = radius*(1+.095*sin(k*2.12))
            ring.append(vertex(dx+r*cos(a),dy+r*sin(a),z+(.83*sin(k*3.1+.7) if j in (2,3) else 0)))
        if j:
            connect(last,ring,LIQUID)
        else:
            face(reversed(ring),LIQUID)
        last = ring
    face(last,LIQUID)


def reliquary():
    turned([(19.5,97.1,IRON),(19.5,99.7,TRIM),(18.7,100.2,IRON),
            (16.9,100.2,IRON),(16.45,101.25,TRIM),(16,101.7,IRON),(14,101.7,IRON),
            (13.5,101,IRON),(9,101,TRIM),(8.4,102.3,IRON),(7.6,103.5,TRIM),
            (7.3,104.3,IRON),(6.1,104.3,IRON)],24)
    mineral()
    # Six tapered gores with ridged brass along the upper forge seam.
    for i in range(6):
        a = i*pi/3+pi/6
        def radial(r,z):
            return r*cos(a),r*sin(a),z
        x,y,_ = radial(14.55,0)
        turned([(1.83,100.95,IRON),(1.85,102.64,TRIM),(1.58,103.03,IRON),
                (1.4,104,IRON),(1.26,104.7,TRIM),(1.21,105,IRON)],8,x,y)
        strap([radial(r,z) for r,z in [(14.55,104.1),(14.55,109),(14.3,113),
               (13.7,117),(12.4,120.4),(10.6,123),(8.2,125),(5.1,126.4),
               (2.1,127.12)]],1.72,1.25,IRON)
        strap([radial(r,z) for r,z in [(15.15,113.6),(14.6,117.25),(13.22,120.85),
               (11.27,123.66),(8.68,125.82),(5.38,127.3),(2.12,128.04)]],.33,.47,TRIM)
        turned([(1.13,109.05,IRON),(1.2,109.5,TRIM),(1.2,110.23,IRON),
                (1.05,110.5,IRON)],8,x-.07*cos(a),y-.07*sin(a))
        # Three-sided clamps bed the crystal into its forged shoe.
        if i%2 == 0:
            strap([radial(r,z) for r,z in [(7.6,102.3),(7.45,104.76),(7.1,106.3),
                   (6.35,107.4)]],.83,1.28,TRIM)
        # Recessed lancets join adjacent staves. The sightline stays open.
        mid = a+pi/6
        def panel(t,z):
            d = 12.47-(max(z-112,0)**2)*.034
            return d*cos(mid)-t*sin(mid), d*sin(mid)+t*cos(mid), z
        for side in (-1,1):
            strap([panel(side*t,z) for t,z in ((7.15,109.95),(6.7,113.2),
                   (5.65,115.4),(4.2,117.25),(2.23,118.72),(0,120.36))],.83,.9,IRON)
        strap([panel(1.03*cos(k*pi/8),120.7+1.15*sin(k*pi/8)) for k in range(16)],
              .35,.41,TRIM,True)
    turned([(2.55,125.45,IRON),(3.14,126.35,IRON),(3.14,127.78,TRIM),
            (2.8,128.2,TRIM),(2.1,128.35,IRON),(1.4,129,IRON),
            (1.4,129.8,TRIM),(1.9,130.5,IRON),(.18,133.4,IRON)],12)


def export():
    mesh = bpy.data.meshes.new(NAME)
    mesh.from_pydata(verts,[],polys)
    for spec in FINISHES[:3]:
        mesh.materials.append(material(*spec))
    stone = material('FontLiquid',(.14,.056,.24),.225,.22)
    shader = stone.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Emission Color'].default_value = (.2,.048,.33,1)
    shader.inputs['Emission Strength'].default_value = .4
    mesh.materials.append(stone)
    mesh.polygons.foreach_set('material_index',slots)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.normal_update()
    uv = bm.loops.layers.uv.new('UV0')
    for f in bm.faces:
        axis = max(range(3),key=lambda i:abs(f.normal[i]))
        for loop in f.loops:
            x,y,z = loop.vert.co
            u,v = ((y,z),(-x,z),(x,y))[axis]
            loop[uv].uv = ((u if f.normal[axis]>0 else -u)/2.4,v/2.4)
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
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'ConduitStudy.blend'))


def verify():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')))
    obj, = bpy.context.scene.objects
    actual = [m.name for m in obj.data.materials]
    print('Round trip:',obj.dimensions[:],actual,len(obj.data.loop_triangles),'triangles')
    assert actual == [f[0] for f in FINISHES] and len(obj.data.uv_layers)==1
    span = .97*cos(pi/12)
    assert (obj.dimensions-Vector((span,span,1.334))).length < .0001
    assert obj.location.length < .0001 and abs(min((obj.matrix_world@v.co).z for v in obj.data.vertices))<.0001
    assert min(f.area for f in obj.data.polygons)>1e-10
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    assert all(edge.is_manifold for edge in bm.edges)
    bm.free()


def preview():
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'ConduitStudy.blend'))
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 8
    scene.cycles.max_bounces = 3
    scene.render.resolution_x,scene.render.resolution_y = 660,880
    scene.render.resolution_percentage = 100
    scene.world = bpy.data.worlds.new('Study')
    scene.world.color = (.091,.102,.13)
    bpy.ops.mesh.primitive_plane_add(size=30,location=(0,0,-.001))
    bpy.context.object.data.materials.append(bpy.data.materials['FontIron'])
    for pos,power,color in [((-1.6,-2,2.5),210,(1,.75,.53)),((1.75,.6,2.1),235,(.6,.82,1))]:
        bpy.ops.object.light_add(type='AREA',location=pos)
        lamp = bpy.context.object
        lamp.data.energy,lamp.data.color,lamp.data.size = power,color,1.25
        lamp.rotation_euler = (Vector((0,0,.8))-lamp.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(1.65,-3.9,2.11))
    cam = scene.camera = bpy.context.object
    cam.rotation_euler = (Vector((0,0,.67))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens = 88
    scene.render.filepath = str(ROOT/'ConduitStudy.png')
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    body()
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = 'NONE'
    bpy.context.scene.unit_settings.system = 'METRIC'
    reliquary()
    export()
    verify()
    preview()
