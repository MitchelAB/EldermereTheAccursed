"""Original upland oak meshes. Run in Blender 5.3 background mode."""
from math import cos, sin, tau
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector as V


ROOT = Path(__file__).resolve().parent
UP = V((0, 0, 1))
WIND = V((1, .16, 0))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
bpy.context.scene.unit_settings.system = 'METRIC'
bark = bpy.data.materials.new('Bark')
bark.diffuse_color = (.095, .069, .053, 1)
bark.roughness = .91


def oak(variant):
    rand = Random(768 if variant == 'A' else 301)
    r = rand.uniform
    verts, faces, coords, colors = [], [], [], []

    def tube(points, widths, sides):
        # Parallel transport keeps the grain running along the bough through bends.
        normal = V((0, 1, 0))
        ridges = [r(.79, 1.17) for _ in range(sides)]
        v = r(0, 3)
        offset = len(verts)
        repeats = max(1, round(tau * widths[0] / 1.25))
        for i, (point, radius) in enumerate(zip(points, widths)):
            tangent = (points[min(len(points)-1, i+1)] - points[max(i-1, 0)]).normalized()
            side = tangent.cross(normal).normalized()
            normal = side.cross(tangent)
            oldv = v
            if i:
                v += (points[i]-points[i-1]).length / 1.65
            start = len(verts)
            for k in range(sides):
                a = tau*k/sides + .075*sin(i*.85+k*.42)
                radial = normal*cos(a) + side*sin(a)
                verts.append(point + radial * (radius*ridges[k]*r(.95, 1.05)))
                light = (.53+1.7*(ridges[k]-.78))*r(.8, 1.15)*(.63 if point.z < .38 else 1)
                colors.append((.49*light, .45*light, .4*light, 1))
                if i:
                    j, n = start+k, start+(k+1)%sides
                    faces.append((j-sides, n-sides, n, j))
                    u0, u1 = repeats*k/sides, repeats*(k+1)/sides
                    coords.extend(((u0, oldv), (u1, oldv), (u1, v), (u0, v)))
        for base, order in ((offset, reversed(range(sides))), (start, range(sides))):
            ids = list(order)
            faces.append(tuple(base+k for k in ids))
            coords.extend((.5+.42*cos(tau*k/sides), .5+.42*sin(tau*k/sides)) for k in ids)

    def branch(at, direction, span, radius, depth):
        count = (3, 4, 6, 8)[depth]
        path, widths = [at], [radius*1.16]
        d = direction.normalized()
        for j in range(count):
            kick = V((r(-.33,.33), r(-.41,.41), r(-.34,.38)))
            d = (d + kick + WIND*(.055 if depth > 1 else .14) + UP*.059).normalized()
            if path[-1].z < 2.2:
                d.z = max(d.z, .25)
            path.append(path[-1]+d*(span/count*r(.73,1.29)))
            widths.append(radius*(1-(j+1)/count)**.89 + radius*.068)
        tube(path, widths, (3, 4, 6, 9)[depth])
        if depth == 0:
            return
        turn = r(0, tau)
        for j in range(2 if depth == 1 else 3):
            idx = (1, 3)[j] if depth == 1 else (2, count//2+1, count-1)[j]
            main = (path[idx+1]-path[idx-1]).normalized()
            turn += r(1.9, 3.8)
            axis = main.orthogonal().normalized()
            away = axis*cos(turn)+main.cross(axis)*sin(turn)
            child = main*r(.3, .92)+away*r(.61,1.18)+UP*.15+WIND*.14
            branch(path[idx], child, span*r(.35,.6), widths[idx]*r(.49,.78), depth-1)

    # A has a high split trunk. B has a lower, strongly wind-sheared crown.
    if variant == 'A':
        path = [(0,0,-.33),(0,0,.1),(.08,.04,.55),(.17,.13,1.38),(.09,.22,2.21),
                (.37,.14,2.96),(.63,.08,3.72),(.51,-.08,4.29),(.88,-.21,5.16),
                (1.32,-.24,5.69),(1.21,-.14,6.35),(1.63,-.07,7.12)]
    else:
        path = [(0,0,-.37),(0,0,.08),(-.05,.12,.43),(.18,.23,1.13),(.56,.13,1.84),
                (1.09,.02,2.45),(1.31,.09,3.11),(1.18,.19,3.87),(1.59,.27,4.35),
                (2.29,.25,4.73),(2.68,.12,5.26),(2.98,.22,5.73)]
    trunk = list(map(V, path))
    tube(trunk, [.79,.81,.59,.49,.46,.48,.39,.32,.34,.28,.22,.15], 26)
    for i in range(10):
        a = (i+r(-.24,.24))*tau/10
        ray = V((cos(a),sin(a),0))
        reach = r(1.35,2.52)
        root = [ray*.22 + UP*r(.62,1.18), ray*.51 + UP*.36, ray*.85 + UP*.13,
                ray*reach*.79 + ray.cross(UP)*r(-.35,.35) + UP*.025, ray*reach-UP*.22]
        tube(root, [.19,.32,.22,.106,.023], 9)
    for idx, direction, span, rad in [
            (4,(-1,.14,.32),3.24,.24),(5,(.64,-.88,.13),3.65,.24),
            (5,(-.24,.78,.16),3.31,.22),(6,(.93,.31,.27),4.26,.26),
            (7,(-.69,-.6,.55),3.56,.21),(8,(.4,.78,.75),3.3,.21),
            (8,(-.57,.37,.9),3.75,.21),(9,(.8,-.39,.49),3.22,.185),
            (10,(-.41,-.87,.7),2.51,.14),(11,(.46,.17,1.),3.23,.145)]:
        axis = V(direction)
        if variant == 'B':
            axis.y *= -1
            axis.x += .27
        branch(trunk[idx], axis, span, rad, 3)
    for idx in (3, 5, 7, 9):
        ray = V((r(-1,1),r(-1,1),r(.11,.52))).normalized()
        tube([trunk[idx],trunk[idx]+ray*.48,trunk[idx]+ray*r(.59,.88)], [.19,.113,.068], 7)
    name = 'SM_WindOak'+variant
    mesh = bpy.data.meshes.new(name)
    scale = (11.8 if variant == 'A' else 9.5)/max(v.z for v in verts)
    mesh.from_pydata([tuple(v*scale) for v in verts], [], faces)
    mesh.update()
    assert not mesh.validate()
    uv = mesh.uv_layers.new(name='BarkUV')
    for item, xy in zip(uv.data, coords, strict=True):
        item.uv = xy
    color = mesh.color_attributes.new(name='BarkTint', type='BYTE_COLOR', domain='POINT')
    for item, tint in zip(color.data, colors, strict=True):
        item.color = tint
    for poly in mesh.polygons:
        poly.use_smooth = len(poly.vertices)==4
    mesh.materials.append(bark)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(ROOT/(name+'.fbx')), use_selection=True,
        object_types={'MESH'}, apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', bake_anim=False)
    return obj


trees = [oak('A'), oak('B')]
for tree, x in zip(trees, (-7,7)):
    tree.location.x=x
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'WindOaks.blend'))
for tree in trees:
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(tree.name+'.fbx')))
    obj, = bpy.context.selected_objects
    assert obj.location.length < .001 and obj.type=='MESH'
    assert obj.data.uv_layers and len(obj.data.materials)==1
    print(tree.name, 'FBX round trip', tuple(round(n,3) for n in obj.dimensions),
          'tris', len(obj.data.loop_triangles), 'UV', obj.data.uv_layers[0].name,
          'material',obj.data.materials[0].name, 'lowest', min(v.co.z for v in obj.data.vertices))
