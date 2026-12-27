"""Original highland slate studies. Run with blender -b -t 4 -P generate_slate.py."""
from pathlib import Path
from random import Random
from math import sin, cos, pi

import bpy
import bmesh
from mathutils import Vector, noise

ROOT = Path(__file__).resolve().parent
SPECS = {"SM_SlateCrag": (12, 7, 8), "SM_SlateOutcrop": (4, 3, 2)}


def formation(name, size, mat, small):
    rng = Random(9753 if small else 783)
    rand = rng.uniform
    bm = bmesh.new()

    def plate(x, y, base, w, d, h, yaw):
        # Break the edges between two independently fractured bedding planes.
        pts = []
        lean = rand(-.27, .29)
        rake = rand(-.14, .14)
        for i in range(11):
            angle = (i + rand(-.32, .32))*2*pi/11
            a, b = cos(angle), sin(angle)
            radius = (abs(a)**4+abs(b)**4)**(-.25)
            for level in (0, 1):
                u = w*.5*a*radius*rand(.73, 1.08)+lean*level*h
                v = d*.5*b*radius*rand(.78, 1.07)+rake*level*h
                px, py = x+u*cos(yaw)-v*sin(yaw), y+v*cos(yaw)+u*sin(yaw)
                z = base+h*(level+rand(-.16, .12))+.045*u-.053*v
                # Dip and shear all seams together, falling left to right.
                pts.append(bm.verts.new((px-.19*z, py+.068*z, z+.25*px+.11*py)))
        hull = bmesh.ops.convex_hull(bm, input=pts, use_existing_faces=False)
        unused = [v for v in pts if v.is_valid and not v.link_faces]
        bmesh.ops.delete(bm, geom=unused, context='VERTS')

    # Broken buttresses, a high asymmetric crown, and smaller detached ledges.
    ridges = [(-3, .32, 4.5, 5, 5.1), (.15, .65, 4.55, 5.3, 7.4),
              (3.36, .45, 4.1, 4.8, 5.6), (-1.46, -1.8, 3.4, 3.2, 4.75),
              (2.24, -2.07, 3.1, 2.4, 3.7), (-3.9, -1.92, 2.7, 2.4, 2.9),
              (4.55, -1.14, 2.35, 3.1, 2.8), (-1.8, 2.31, 3.7, 2.6, 4.8)]
    if small:
        ridges = [(-2, .7, 6, 5, 4.3), (1.3, -.05, 5.4, 4.9, 5.1),
                  (-1.4, -1.9, 4.6, 3, 2.4), (3.7, .3, 3.2, 4, 2.6)]
    for x, y, w, d, height in ridges:
        z = -1.6
        yaw = rand(-.48, .48)
        while z < height-.08:
            h = min(height-z, rand(.4, 2.85))
            factor = rand(.89, 1.23)-.21*z/height
            plate(x, y, z-.13, w*factor, d*factor, h+.2, yaw+rand(-.17, .17))
            if rng.random() < .74:
                plate(x+rand(-.4, .45), y-.18, z-.19, w*factor*1.14,
                      d*factor*1.15, rand(.19, .47), yaw)
            z += h
    bmesh.ops.bisect_plane(bm, geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
                           plane_co=(0, 0, 0), plane_no=(0, 0, 1),
                           clear_inner=True, dist=.0001)
    bmesh.ops.holes_fill(bm, edges=[e for e in bm.edges if e.is_boundary])
    bmesh.ops.dissolve_limit(bm, angle_limit=.085, verts=list(bm.verts), edges=list(bm.edges))
    bmesh.ops.triangulate(bm, faces=list(bm.faces))
    bmesh.ops.subdivide_edges(bm, edges=list(bm.edges), cuts=2, use_grid_fill=True)
    # Short, anisotropic erosion follows the dip and breaks the planar facets.
    for v in bm.verts:
        p = v.co
        if p.z < .001:
            p.z = 0
            continue
        q = Vector((p.x, p.y, (p.z-.25*p.x-.11*p.y)*2.4))
        p += (noise.noise_vector(q*.92)*.136+noise.noise_vector(q*3.8)*.064)*min(1., p.z)
    for i, extent in enumerate(size):
        low, high = min(v.co[i] for v in bm.verts), max(v.co[i] for v in bm.verts)
        for v in bm.verts:
            v.co[i] = (v.co[i]-low)*extent/(high-low)-(extent*.5 if i < 2 else 0)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.normal_update()
    for e in bm.edges:
        e.smooth = e.calc_face_angle(pi) < .55
    tiled = bm.loops.layers.uv.new("UV0")
    for f in bm.faces:
        f.smooth = True
        nx, ny, nz = f.normal
        axis = max(range(3), key=lambda i: abs(f.normal[i]))
        for loop in f.loops:
            x, y, z = loop.vert.co
            u, v = ((y if nx > 0 else -y, z), (-x if ny > 0 else x, z),
                    (x if nz > 0 else -x, y))[axis]
            loop[tiled].uv = (u/2.4, v/2.4)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(mat)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    mesh.uv_layers.new(name="UV1")
    mesh.uv_layers.active_index = 1
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=.99, island_margin=.002, margin_method='FRACTION')
    bpy.ops.object.mode_set(mode="OBJECT")
    mesh.uv_layers.active_index = 0
    bpy.ops.export_scene.fbx(filepath=str(ROOT / (name+".fbx")), use_selection=True,
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="EDGE")
    return obj


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.scene.unit_settings.system = 'METRIC'
    mat = bpy.data.materials.new("HighlandSlate")
    mat.diffuse_color = (.116, .127, .135, 1.)
    mat.roughness = .86
    for i, (name, size) in enumerate(SPECS.items()):
        obj = formation(name, size, mat, i)
        obj.location.x = i*9
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / "HighlandSlate.blend"))
    for name, size in SPECS.items():
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(ROOT / (name+".fbx")))
        obj, = bpy.context.scene.objects
        assert obj.data.materials[0].name == 'HighlandSlate'
        assert obj.location.length < .001 and len(obj.data.uv_layers) == 2
        assert all(abs(v-n) < .001 for v, n in zip(obj.dimensions, size))
        pts = [obj.matrix_world @ v.co for v in obj.data.vertices]
        assert abs(min(p.z for p in pts)) < .001
        assert all(abs(min(p[i] for p in pts)+max(p[i] for p in pts)) < .001 for i in (0, 1))
        print('VERIFIED', name, obj.dimensions[:], len(obj.data.loop_triangles), 'triangles')


if __name__ == '__main__':
    build()
