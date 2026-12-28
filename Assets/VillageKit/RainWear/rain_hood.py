"""Non-canon village rain hood. Run in Blender 5.3 background, metres, +X forward."""
from pathlib import Path
import runpy
from math import sin, cos, pi, tau, exp
import bpy
import bmesh
from mathutils import Vector as V

ROOT = Path(__file__).resolve().parent
kit = runpy.run_path(str(ROOT.parent / 'clothing_detail.py'))
lens, cord = kit['lens'], kit['cord']
metal, wool, thread, hide = range(4)
name = 'SM_VillageRainHood'
centre = 1.46


def hood(a, t):
    # Brow edge slopes back toward the jaw. A pair of compressed pleats
    # on each temple resolve into longer falling folds behind the ears.
    c, s = cos(a), sin(a)
    f = .002*sin(5*a + 8*t) + .0016*sin(9*a - 17*t)*sin(pi*t)
    f += .006*sin(6*a + 6*t + sin(2*a))*s*s
    f += .0026*sin(27*t + 8*s + c)*s*s
    g = (1 - .999*t**4)**.52
    x = .166 - .334*t + (.044*c + .008*sin(3*a))*(1-t)**3
    y = s*(.109 + .024*sin(pi*t) + f)*g + .011*t*t
    z = 1.623 + (.155 + .008*sin(pi*t) + f)*c*g - .038*t**3
    return V((x, y, z))


def neck(a, u):
    c, s = cos(a), sin(a)
    fold = .006*sin(15*u + 1.8*sin(a + 2*u)) + .002*sin(27*u + 3*a)
    z = 1.43 + u*.111 - .02*c + .009*sin(3*a + 1.4*u)
    return V((.025 + c*(.155 - .026*u + fold), (.124 - .014*u + fold)*s, z))


def cape(a, t):
    c, s = cos(a), sin(a)
    bend = sin(t*pi/2)
    f = (.009*sin(14*a + 2*t) + .006*cos(25*a - 2*t) + .002*sin(38*a + t))*t**1.5
    # Coat has its own pin on the chest. Leave a high cutaway at the front.
    chest = max(c, 0)**3
    d = .119 + .068*bend + f + .054*chest + .024*chest*sin(pi*t)
    d += chest*.008*sin(16*t + 1.4*s + sin(3*a + 5*t))*sin(pi*t)
    w = .117 + .198*bend + f
    z = 1.514 - .052*t - (.154 - .118*chest + .046*max(-c, 0))*t**3
    z += (.013*sin(4*a + 1.7*t) - .02*c)*t
    return V((c*d, s*w, z))


def shell(fn, height, n=96):
    # Inset return around the face opening and descending hem.
    rows = [[fn(i*tau/n, j/height) for i in range(n)] for j in range(height+1)]
    lens(rows, wool, False)


def trim(fn, t, delta, count):
    def outer(a):
        return V((0, sin(a), cos(a))) if fn is hood else V((cos(a), sin(a), 0))
    cord([fn(i*tau/128, t) + outer(i*tau/128)*.002 for i in range(129)], .003, hide)
    for i in range(count):
        pts = []
        for j in (.08, .33, .59):
            a = tau*(i+j)/count
            p = fn(a, t+delta)
            pts.append(p + outer(a)*(.0035 if j == .33 else .0025))
        cord(pts, .00069, thread, 5)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = 'NONE'
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    shell(hood, 36)
    shell(neck, 22, 64)
    shell(cape, 24)
    trim(hood, 0, .021, 97)
    trim(cape, 1, -.017, 145)
    cord([hood(i*tau/128, .042) for i in range(129)], .00115, hide)
    cord([neck(i*tau/96, 1) for i in range(97)], .0023, wool)
    # Small brass-capped fasteners holding the folded opening in place.
    for side in (-1, 1):
        for i in range(2):
            a = side*(2.06 + i*.13)
            p = hood(a, .025) + .003*V((0, sin(a), cos(a)))
            r = V((0, sin(a), cos(a)))
            tangent = V((0, cos(a), -sin(a)))
            lens([[p + r*h + w*(V((1,0,0))*cos(tau*k/12)+tangent*sin(tau*k/12))
                   for k in range(12)] for h,w in [(-.005,.003),(.0003,.004),(.002,.002)]], metal)
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([(x,y,z-centre) for x,y,z in kit['verts']], [], kit['faces'])
    for k, col in zip(kit['SLOTS'], [(.36,.17,.05),(.034,.059,.051),(.29,.20,.097),(.077,.033,.014)]):
        m = bpy.data.materials.new(k)
        m.diffuse_color = (*col, 1)
        if not m.node_tree:
            m.use_nodes = True
        graph = m.node_tree
        bs = graph.nodes.get('Principled BSDF')
        bs.inputs['Base Color'].default_value = (*col, 1)
        bs.inputs['Roughness'].default_value = .72
        if k == 'GraveBrass':
            bs.inputs['Metallic'].default_value = .88
            bs.inputs['Roughness'].default_value = .4
        if k == 'GraveCloth':
            bs.inputs['Sheen Weight'].default_value = .085
            wear = graph.nodes.new('ShaderNodeTexNoise')
            wear.inputs['Scale'].default_value = 14
            wear.inputs['Detail'].default_value = 7
            wear.inputs['Roughness'].default_value = .72
            dye = graph.nodes.new('ShaderNodeValToRGB')
            a,b = dye.color_ramp.elements
            a.position, a.color = .29, (.013,.025,.022,1)
            b.position, b.color = .71, (.054,.072,.053,1)
            graph.links.new(wear.outputs['Fac'], dye.inputs['Fac'])
            graph.links.new(dye.outputs['Color'], bs.inputs['Base Color'])
            noise = graph.nodes.new('ShaderNodeTexNoise')
            noise.inputs['Scale'].default_value = 280
            bump = graph.nodes.new('ShaderNodeBump')
            bump.inputs['Strength'].default_value = .5
            bump.inputs['Distance'].default_value = .00045
            graph.links.new(noise.outputs['Fac'], bump.inputs['Height'])
            graph.links.new(bump.outputs['Normal'], bs.inputs['Normal'])
        mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index', kit['slots'])
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    # Orient whole sections together to avoid extruding seams at sharp folds.
    cloth_faces = list(bm.faces)[:96*36+64*22+96*24]
    for start,end,axis in [(0,96*36,2),(96*36,96*36+64*22,0),(96*36+64*22,len(cloth_faces),2)]:
        if cloth_faces[start].normal[axis] < 0:
            bmesh.ops.reverse_faces(bm, faces=cloth_faces[start:end])
    bm.normal_update()
    bmesh.ops.solidify(bm, geom=cloth_faces, thickness=-.0028)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bmesh.ops.triangulate(bm, faces=list(bm.faces))
    bm.normal_update()
    uv = bm.loops.layers.uv.new('UV0')
    for f in bm.faces:
        f.smooth = True
        axis = max(range(3), key=lambda i: abs(f.normal[i]))
        for loop in f.loops:
            p = loop.vert.co
            loop[uv].uv = p[(axis+1)%3]/2.4, p[(axis+2)%3]/2.4
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(ROOT/(name+'.fbx')),use_selection=True,
        object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',bake_anim=False)
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'VillageRainHood.blend'),compress=True)
    obj.location.z = centre
    return obj


def preview(obj):
    scene = bpy.context.scene
    for key, loc in [('CoatDetail',(0,0,.9)), ('SleeveADetail',(0,-.194,1.394)), ('SleeveBDetail',(0,.194,1.394))]:
        piece = kit['import_part']('Traveller'+key)
        piece.location = loc
    scene.world = bpy.data.worlds.new('Slate')
    scene.world.color = (.055,.063,.074)
    def aim(data,p):
        ob = bpy.data.objects.new(data.name,data)
        scene.collection.objects.link(ob)
        ob.location = p
        ob.rotation_euler = (V((.036,0,1.49))-ob.location).to_track_quat('-Z','Y').to_euler()
        return ob
    scene.camera = aim(bpy.data.cameras.new('Tailor'),(1.52,-.74,1.6))
    scene.camera.data.lens = 67
    for p,energy,color in [((1.17,-.95,2.14),45,(1,.79,.55)),
                           ((.65,.87,1.49),13,(.57,.76,1)),((-.53,.42,2.1),46,(.63,.82,1))]:
        source = bpy.data.lights.new('Softbox','AREA')
        source.size, source.energy, source.color = .74, energy, color
        aim(source,p)
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 6
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 3
    scene.render.resolution_x = 800
    scene.render.resolution_y = 840
    scene.render.resolution_percentage = 100
    scene.render.filepath = str(ROOT/'RainHood.png')
    bpy.ops.render.render(write_still=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(name+'.fbx')))
    check, = bpy.context.scene.objects
    assert [m.name for m in check.data.materials] == kit['SLOTS']
    assert len(check.data.uv_layers) == 1 and check.location.length < .0001
    assert .57 < check.dimensions.y < .71
    print('Verified FBX',check.dimensions[:],len(check.data.loop_triangles),'triangles')


if __name__ == '__main__':
    preview(build())
