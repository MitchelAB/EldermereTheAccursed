"""Build and reopen a reversible WarlockStory dressed-stone doorway study.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Opening runs along +X; the separate right-hand jamb stone uses +Y for depth
from the inside face. Stone UV density matches the stair study at 2.4 m/tile.
"""

from math import acos, atan2, cos, sin
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parent
ARCH = "SM_DungeonDoorwayStudy"
JAMB = "SM_DungeonDoorwayJambChipped"
COURSE = 0.364
SPRING = COURSE * 6
RADIUS = 0.988
RING = 0.310
CENTER_OFFSET = 0.28
INNER_Y = RADIUS - CENTER_OFFSET
UV_PERIOD = 2.4


def material(name, dark, light, roughness, scale=0):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*tuple((a + b) * 0.5 for a, b in zip(dark, light)), 1.0)
    if mat.node_tree is None:
        mat.use_nodes = True
    tree = mat.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = mat.diffuse_color
    shader.inputs["Roughness"].default_value = roughness
    if scale:
        coord = tree.nodes.new("ShaderNodeTexCoord")
        noise = tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = scale
        noise.inputs["Detail"].default_value = 4.0
        noise.inputs["Roughness"].default_value = 0.72
        color = tree.nodes.new("ShaderNodeValToRGB")
        color.color_ramp.elements[0].position = 0.17
        color.color_ramp.elements[0].color = (*dark, 1.0)
        color.color_ramp.elements[1].position = 0.86
        color.color_ramp.elements[1].color = (*light, 1.0)
        rough = tree.nodes.new("ShaderNodeMapRange")
        rough.inputs["To Min"].default_value = roughness - 0.08
        rough.inputs["To Max"].default_value = min(roughness + 0.085, 1)
        bump = tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.34
        bump.inputs["Distance"].default_value = 0.011
        tree.links.new(coord.outputs["Object"], noise.inputs["Vector"])
        tree.links.new(noise.outputs["Fac"], color.inputs["Fac"])
        tree.links.new(noise.outputs["Fac"], rough.inputs["Value"])
        tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(color.outputs["Color"], shader.inputs["Base Color"])
        tree.links.new(rough.outputs["Result"], shader.inputs["Roughness"])
        tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return mat


def mesh(name, vertices, faces, materials, material_indices):
    data = bpy.data.meshes.new(f"{name} mesh")
    data.from_pydata(vertices, [], faces)
    data.update()
    for mat in materials:
        data.materials.append(mat)
    for face, index in zip(data.polygons, material_indices):
        face.material_index = index
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    return obj


def loft(name, rings, materials, assign=None, bevel_width=0.0):
    count = len(rings[0])
    faces = [tuple(reversed(range(count))), tuple(range(count * (len(rings) - 1), count * len(rings)))]
    indices = [0, 0]
    for ring in range(len(rings) - 1):
        low = ring * count
        for side in range(count):
            nxt = (side + 1) % count
            faces.append((low + side, low + nxt, low + count + nxt, low + count + side))
            indices.append(assign(ring, side) if assign else 0)
    result = mesh(name, [v for ring in rings for v in ring], faces, materials, indices)
    if bevel_width:
        bpy.context.view_layer.objects.active = result
        bevel = result.modifiers.new("Dressed edge break", "BEVEL")
        bevel.width = bevel_width
        bevel.segments = 1
        bpy.ops.object.modifier_apply(modifier=bevel.name)
    return result


def ashlar(name, start, side, materials, chipped=False, grade=False):
    """One mounted jamb course. Separate module variant starts at Y=0 inward face."""
    if chipped:
        # The exposed inner arris has a local fracture at hand height when installed
        # above other courses; the rear and outer bed faces stay full for alignment.
        outline = [(0.0, 0.0), (0.333, 0.0), (0.327, COURSE - 0.005),
                   (0.009, COURSE - 0.005), (0.0, 0.27),
                   (0.024, 0.238), (0.062, 0.187), (0.016, 0.147), (0.0, 0.115)]
    else:
        outline = [(0.0, 0.0), (0.333, 0.0), (0.333, COURSE - 0.005), (0.0, COURSE - 0.005)]
    base = (0 if grade else 0.0025)
    rings = []
    for x in (-0.237, -0.177, 0.175, 0.237):
        # A narrow reveal returns toward the opening only behind the exposed edge.
        offset = 0.018 if abs(x) > 0.18 else 0.0
        rings.append([(x, side * (start + (offset if y < 0.08 else 0.0) + y), z + base)
                      for y, z in outline])
    return loft(name, rings, materials,
                assign=lambda ring, face: 1 if chipped and face in (5, 6, 7) and ring <= 1 else 0, bevel_width=0.0052)


def arc_point(radius, portion, side):
    # The true two-centred pointed arch has a different intrados/extrados cut angle
    # at the central joint. This keeps the apex key centred instead of dipping.
    angle = acos(CENTER_OFFSET / radius) * portion
    return side * (radius * cos(angle) - CENTER_OFFSET), SPRING + radius * sin(angle)


def wedge(name, start, finish, side, materials, index):
    rings = []
    for x in (-0.257, -0.184, 0.183, 0.251):
        amount = 0.018 if abs(x) > 0.20 else 0.0
        lower = RADIUS + amount
        upper = RADIUS + RING + (0.007 if index % 3 == 0 else -0.002)
        cont = [arc_point(rad, portion, side) for rad, portion in ((lower, start), (upper, start),
                                                                   (upper, finish), (lower, finish))]
        rings.append([(x + (0.005 if index % 2 == 0 else -0.004), y, z) for y, z in cont])
    return loft(name, rings, materials, bevel_width=0.0055 if index % 4 else 0.0078)


def packed_uv(obj):
    data = obj.data
    plane_uv = data.uv_layers.new(name="UV0")
    for face in data.polygons:
        normal_axis = max(range(3), key=lambda index: abs(face.normal[index]))
        u, v = ((1, 2), (0, 2), (0, 1))[normal_axis]
        for index in face.loop_indices:
            p = data.vertices[data.loops[index].vertex_index].co
            plane_uv.data[index].uv = (0.5 + p[u] / UV_PERIOD, 0.07 + p[v] / UV_PERIOD)
    data.uv_layers.active = data.uv_layers.new(name="UV1")
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=1.1345, island_margin=0.021)
    bpy.ops.object.mode_set(mode="OBJECT")
    data.uv_layers.active_index = 0
    data.uv_layers[0].active_render = True


def finalize(name, objects):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    if len(objects) > 1:
        bpy.ops.object.join()
    result = bpy.context.object
    result.name = name
    result.data.name = name
    result["purpose"] = "Original isolated WarlockStory visual candidate, no gameplay collision"
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    packed_uv(result)
    return result


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    materials = [
        material("DoorwayStudy_Ashlar", (0.105, 0.110, 0.107), (0.30, 0.297, 0.274), 0.82, 33),
        material("DoorwayStudy_FreshFracture", (0.14, 0.141, 0.128), (0.385, 0.359, 0.304), 0.86, 53),
        material("DoorwayStudy_LimeJoint", (0.052, 0.053, 0.047), (0.163, 0.158, 0.131), 0.91, 62),
    ]

    parts = []
    for side in (-1, 1):
        for course in range(6):
            block = ashlar("Square loadbearing course", INNER_Y, side, materials,
                           chipped=(course, side) in ((4, -1), (2, 1)), grade=course == 0)
            block.location.z = course * COURSE
            bpy.context.view_layer.objects.active = block
            bpy.ops.object.select_all(action="DESELECT")
            block.select_set(True)
            bpy.ops.object.transform_apply(location=True, rotation=False, scale=False)
            parts.append(block)
        for index in range(9):
            lo = index * 0.95 / 9 + 0.003
            hi = (index + 1) * 0.95 / 9 - 0.003
            parts.append(wedge("Radial voussoir with dressed reveal", lo, hi, side, materials, index))

        # A recessed lime bed closes gaps except at the actual walking aperture.
        jamb_joint = [(side * (INNER_Y + 0.017), 0), (side * (INNER_Y + 0.319), 0),
                      (side * (INNER_Y + 0.319), SPRING), (side * (INNER_Y + 0.017), SPRING)]
        parts.append(loft("Recessed jamb bedding", [[(x, y, z) for y, z in jamb_joint] for x in (-0.176, 0.176)],
                          materials, assign=lambda _r, _f: 2))
        for index in range(16):
            lo, hi = index / 16, (index + 1) / 16
            ring = [arc_point(rad, portion, side) for rad, portion in (
                (RADIUS + 0.017, lo), (RADIUS + RING - 0.017, lo),
                (RADIUS + RING - 0.017, hi), (RADIUS + 0.017, hi))]
            parts.append(loft("Recessed radial bedding", [[(x, y, z) for y, z in ring] for x in (-0.174, 0.174)],
                              materials, assign=lambda _r, _f: 2))
    # A single small crown voussoir spans the two arc halves.
    cap_rings = []
    for x in (-0.256, -0.18, 0.185, 0.251):
        radial = RADIUS + (0.018 if abs(x) > 0.20 else 0)
        cap = [arc_point(rad, portion, side) for rad, portion, side in (
            (radial, 0.951, -1), (radial, 1.0, 1), (radial, 0.951, 1), (RADIUS + RING, 0.951, 1),
            (RADIUS + RING, 1.0, 1), (RADIUS + RING, 0.951, -1))]
        cap_rings.append([(x, y, z) for y, z in cap])
    parts.append(loft("Crown voussoir", cap_rings, materials, bevel_width=0.006))

    doorway = finalize(ARCH, parts)
    jamb = finalize(JAMB, [ashlar("Separate chipped course", 0, 1, materials, chipped=True, grade=True)])
    doorway["clearance_m"] = (1.32, 2.25)
    doorway["axis"] = "+X travel, grade centered origin, +Z up"
    jamb["module_m"] = (0.474, 0.333, COURSE)
    jamb["axis"] = "Keep grade of the individual course at Z0; Y0 is opening-side line."
    originals = (doorway, jamb)
    study = bpy.data.collections.new("Interchangeable dressed-stone doorway study")
    scene.collection.children.link(study)
    for obj in originals:
        for owner in list(obj.users_collection):
            owner.objects.unlink(obj)
        study.objects.link(obj)
    jamb.location.y = 1.62
    source = ROOT / "DungeonDoorwayStudy.blend"
    bpy.ops.wm.save_as_mainfile(filepath=str(source))

    paths = []
    for obj in originals:
        obj.location = (0, 0, 0)
        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        path = ROOT / f"{obj.name}.fbx"
        bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                                apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                                axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
        paths.append(path)
    if "--preview" in sys.argv:
        review(scene, jamb)
    return source, paths


def review(scene, jamb):
    jamb.location = (-0.245, -1.8, 0.0)
    bpy.ops.mesh.primitive_plane_add(size=40)
    mat = material("Neutral review floor", (0.048, 0.056, 0.065), (0.048, 0.056, 0.065), 0.92)
    bpy.context.object.data.materials.append(mat)
    target = Vector((0, -0.34, 1.62))
    bpy.ops.object.camera_add(location=(-5.1, -2.25, 2.56))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 4.8
    scene.camera = camera
    for location, energy, size, color in [
        ((-4.6, -2.1, 4.1), 710, 3.2, (1.0, 0.86, 0.72)),
        ((-0.9, 3.7, 3.41), 420, 2.8, (0.7, 0.83, 1.0)),
        ((2.55, -1.03, 3.85), 760, 3.15, (0.77, 0.85, 1.0)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy = energy
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Material review environment")
    scene.world.color = (0.105, 0.116, 0.13)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 22
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 990, 920
    preview = ROOT.parents[1] / "Saved" / "Artifacts" / "DungeonDoorwayStudy.png"
    preview.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(preview)
    bpy.ops.render.render(write_still=True)


def verify(source, paths):
    bpy.ops.wm.open_mainfile(filepath=str(source))
    assert len(bpy.data.collections["Interchangeable dressed-stone doorway study"].objects) == 2
    print("VERIFIED editable scene containing the doorway study and separate chipped jamb course")
    for path in paths:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(path))
        obj = bpy.data.objects[path.stem]
        assert len(bpy.context.scene.objects) == 1 and len(obj.data.materials) == 3
        assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
        assert all(-0.00001 <= value <= 1.00001 for item in obj.data.uv_layers["UV1"].data for value in item.uv)
        assert obj.matrix_world.translation.length < 0.0001
        vertices = [obj.matrix_world @ part.co for part in obj.data.vertices]
        assert abs(min(vertex.z for vertex in vertices)) < 0.001
        if path.stem == ARCH:
            tree = BVHTree.FromPolygons(vertices, [tuple(face.vertices) for face in obj.data.polygons])
            for lateral in range(-12, 13):
                for vertical in range(46):
                    y, z = lateral * 0.055, 0.005 + vertical * 0.04988
                    assert tree.ray_cast((-0.8, y, z), (1, 0, 0), 1.6)[0] is None, (y, z)
        obj.data.calc_loop_triangles()
        triangles = len(obj.data.loop_triangles)
        assert triangles < (4000 if path.stem == ARCH else 550), triangles
        dims = tuple(round(value, 4) for value in obj.dimensions)
        print(f"VERIFIED {path.name}: {dims} m; {triangles} triangles; UV0/UV1; floor pivot and three material slots")
    print("VERIFIED 1.32 m wide × 2.25 m high sampled doorway aperture through the full depth, including near grade")


if __name__ == "__main__":
    verify(*build())
