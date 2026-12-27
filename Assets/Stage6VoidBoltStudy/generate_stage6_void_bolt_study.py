"""Generate and verify a provisional purple-black Void Bolt visual mesh.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Body pivot at origin; travel along +X. Shear strips are solid thin silhouettes
intended for material experiments. Collision and impact effects belong to gameplay.
"""

from math import cos, pi, sin
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
NAME = "SM_Stage6VoidBoltStudy"
SOURCE = ROOT / "Stage6VoidBoltStudy.blend"


def material(name, color, roughness, metallic, emission):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1.0)
    if mat.node_tree is None:
        mat.use_nodes = True
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = mat.diffuse_color
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Emission Color"].default_value = mat.diffuse_color
    shader.inputs["Emission Strength"].default_value = emission
    return mat


def shell(name, rings, materials, assignment, smooth):
    count = len(rings[0])
    faces = [tuple(reversed(range(count)))]
    for index in range(len(rings) - 1):
        for side in range(count):
            following = (side + 1) % count
            faces.append((index * count + side, index * count + following,
                          (index + 1) * count + following, (index + 1) * count + side))
    faces.append(tuple(range((len(rings) - 1) * count, len(rings) * count)))
    data = bpy.data.meshes.new(name)
    data.from_pydata([point for ring in rings for point in ring], [], faces)
    data.update()
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    for mat in materials:
        data.materials.append(mat)

    uv = data.uv_layers.new(name="UV0")
    for polygon in data.polygons:
        is_side = 0 < polygon.index < len(faces) - 1
        edge = (polygon.index - 1) % count
        polygon.material_index = assignment(edge) if is_side else assignment(0)
        polygon.use_smooth = smooth and is_side
        for loop_index in polygon.loop_indices:
            index = data.loops[loop_index].vertex_index
            ring, sample = divmod(index, count)
            if is_side:
                u = ring / (len(rings) - 1)
                v = (count if edge == count - 1 and sample == 0 else sample) / count
            else:
                angle = 2 * pi * sample / count
                u, v = 0.5 + 0.45 * cos(angle), 0.5 + 0.45 * sin(angle)
            uv.data[loop_index].uv = (u, v)
    return obj


def core(materials):
    profile = ((-0.187, 0.004, -0.012, 0.0011, 0.0010), (-0.169, 0.005, -0.009, 0.018, 0.012),
               (-0.137, 0.008, -0.008, 0.031, 0.027), (-0.102, 0.010, -0.006, 0.045, 0.040),
               (-0.058, 0.008, -0.003, 0.061, 0.054), (-0.005, 0.004, 0.002, 0.068, 0.059),
               (0.048, 0.0, 0.006, 0.065, 0.061), (0.099, -0.002, 0.007, 0.059, 0.057),
               (0.143, -0.002, 0.005, 0.050, 0.051), (0.184, 0.0, 0.003, 0.037, 0.040),
               (0.218, 0.0, 0.001, 0.022, 0.025), (0.246, 0.0, 0.0, 0.009, 0.011),
               (0.259, 0.0, 0.0, 0.0023, 0.0027))
    rings = []
    for index, (x, y, z, radius_y, radius_z) in enumerate(profile):
        ring = []
        for angle in (2 * pi * sample / 16 for sample in range(16)):
            swirl = 1 + 0.075 * sin(3 * angle + 0.37 * index) + 0.050 * cos(5 * angle - 0.44 * index)
            ring.append((x, y + radius_y * cos(angle) * swirl, z + radius_z * sin(angle) * swirl))
        rings.append(ring)
    return shell("Compressed purple-black core", rings, materials, lambda _edge: 0, True)


def shear(name, paths, materials):
    rings = []
    for x, distance, angle, width in paths:
        centre = Vector((x, cos(angle) * distance, sin(angle) * distance))
        radial = Vector((0, cos(angle), sin(angle)))
        tangent = Vector((0, -sin(angle), cos(angle)))
        outline = ((-0.52, -0.053), (0.09, -0.17), (0.45, -0.065),
                   (0.50, 0.012), (0.10, 0.082), (-0.46, 0.046))
        ring = [tuple(centre + width * (tangent * tangential + radial * thickness))
                for tangential, thickness in outline]
        rings.append(ring)
    # The brighter material touches only one narrow edge of each turned film.
    return shell(name, rings, materials, lambda edge: 2 if edge == 2 else 1, False)


def generate_mesh(materials):
    parts = [core(materials)]
    parts.append(shear("Folded shear from the crown", (
        (-0.303, 0.016, 2.96, 0.0006), (-0.254, 0.044, 2.83, 0.0058), (-0.211, 0.062, 2.66, 0.019),
        (-0.147, 0.082, 2.23, 0.033), (-0.097, 0.096, 1.99, 0.055), (-0.065, 0.091, 1.55, 0.047),
        (0.005, 0.079, 1.27, 0.041), (0.063, 0.075, 1.09, 0.039), (0.108, 0.064, 0.79, 0.026),
        (0.153, 0.051, 0.59, 0.013), (0.197, 0.034, 0.50, 0.0020)), materials))
    parts.append(shear("Folded shear beneath core", (
        (-0.286, 0.022, 5.58, 0.0009), (-0.231, 0.047, 5.36, 0.009), (-0.181, 0.057, 5.09, 0.023),
        (-0.128, 0.086, 4.86, 0.046), (-0.073, 0.085, 4.61, 0.039), (-0.041, 0.078, 4.45, 0.017),
        (0.021, 0.069, 4.31, 0.032), (0.069, 0.067, 4.02, 0.020), (0.139, 0.050, 3.87, 0.013),
        (0.186, 0.036, 3.73, 0.0016)), materials))
    parts.append(shear("Short independent flank fold", (
        (-0.202, 0.042, 1.19, 0.0006), (-0.155, 0.065, 0.73, 0.013), (-0.109, 0.076, 0.42, 0.025),
        (-0.069, 0.081, 0.21, 0.020), (-0.015, 0.076, 0.04, 0.017), (0.062, 0.064, -0.24, 0.0016)), materials))
    for piece in parts:
        piece.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = obj.data.name = NAME
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    obj["orientation"] = "Travel +X; origin in compact core; leading tip +259 mm. Visual only, no collision."
    return obj


def preview(scene):
    slate = material("Review slate", (0.029, 0.033, 0.046), 0.80, 0.0, 0.0)
    bpy.ops.mesh.primitive_plane_add(size=30, location=(0, 0, -0.137))
    bpy.context.object.data.materials.append(slate)
    target = Vector((-0.013, 0.0, 0.0))
    bpy.ops.object.camera_add(location=(0.331, -1.16, 0.505))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 0.710
    scene.camera = camera
    for pos, power, size, color in (((-0.11, -0.47, 0.39), 13.1, 0.44, (0.82, 0.83, 1.0)),
                                    ((0.10, 0.39, 0.33), 15.7, 0.34, (0.53, 0.35, 1.0)),
                                    ((0.36, -0.066, 0.15), 6.1, 0.21, (0.84, 0.81, 1.0))):
        bpy.ops.object.light_add(type="AREA", location=pos)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, size, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Low ambient preview environment")
    scene.world.color = (0.065, 0.067, 0.079)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1040, 720
    scene.render.filepath = str(ROOT / "Stage6VoidBoltStudy.png")
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    materials = [
        material("VoidBolt_DarkCore", (0.023, 0.013, 0.047), 0.45, 0.09, 0.026),
        material("VoidBolt_ShearSurface", (0.066, 0.043, 0.122), 0.56, 0.14, 0.081),
        material("VoidBolt_FractureEdge", (0.151, 0.110, 0.225), 0.47, 0.17, 0.115),
    ]
    generate_mesh(materials)
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        preview(scene)
    return path


def verify(path):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert bpy.data.objects[NAME]["orientation"].startswith("Travel +X")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    model = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1 and model.type == "MESH"
    assert [mat.name for mat in model.data.materials] == ["VoidBolt_DarkCore", "VoidBolt_ShearSurface", "VoidBolt_FractureEdge"]
    assert {polygon.material_index for polygon in model.data.polygons} == {0, 1, 2}
    assert model.matrix_world.translation.length < 1e-5 and model.data.uv_layers.get("UV0")
    assert all(-1e-5 <= value <= 1.00001 for loop in model.data.uv_layers["UV0"].data for value in loop.uv)
    points = [model.matrix_world @ v.co for v in model.data.vertices]
    assert abs(min(point.x for point in points) + 0.303) < 1e-5
    assert abs(max(point.x for point in points) - 0.259) < 1e-5
    assert max((p.y ** 2 + p.z ** 2) ** 0.5 for p in points if p.x > 0.25) < 0.004
    model.data.calc_loop_triangles()
    triangles = len(model.data.loop_triangles)
    assert triangles < 800, triangles
    print(f"VERIFIED Blender source reopen and FBX round trip at {tuple(round(v, 4) for v in model.dimensions)} m, {triangles} triangles")
    print("VERIFIED compact +X tip, body pivot, one visual mesh, three material slots and UV0")


if __name__ == "__main__":
    verify(build())
