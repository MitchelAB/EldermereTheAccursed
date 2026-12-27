"""Generate one provisional Stage 6 Blood Lance visual mesh and verify its FBX.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Local +X is travel. The pivot is at the main body, well behind the leading tip.
No runtime hit geometry, impact shards, or spell tuning are authored here.
"""

from math import cos, pi, sin
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
NAME = "SM_Stage6BloodLanceStudy"
SOURCE = ROOT / "Stage6BloodLanceStudy.blend"


def material(name, color, roughness, metallic, emission):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1)
    if mat.node_tree is None:
        mat.use_nodes = True
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = mat.diffuse_color
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Emission Color"].default_value = mat.diffuse_color
    shader.inputs["Emission Strength"].default_value = emission
    return mat


def fluid_shape(name, path, materials, slot, samples, asymmetry=0):
    points = []
    faces = [tuple(reversed(range(samples)))]
    for index, (x, y, z, radius_y, radius_z, roll) in enumerate(path):
        for sample in range(samples):
            angle = sample * 2 * pi / samples
            variation = 1 + asymmetry * (0.78 * sin(angle * 3 + index * 0.69) + 0.22 * cos(angle * 5 - index * 0.37))
            lateral, height = radius_y * cos(angle) * variation, radius_z * sin(angle) * variation
            points.append((x, y + lateral * cos(roll) - height * sin(roll), z + lateral * sin(roll) + height * cos(roll)))
    ring_total = len(path)
    for index in range(ring_total - 1):
        for sample in range(samples):
            nxt = (sample + 1) % samples
            a, b = index * samples + sample, index * samples + nxt
            faces.append((a, b, b + samples, a + samples))
    faces.append(tuple(range((ring_total - 1) * samples, ring_total * samples)))
    data = bpy.data.meshes.new(name)
    data.from_pydata(points, [], faces)
    data.update()
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    for mat in materials:
        data.materials.append(mat)

    uv = data.uv_layers.new(name="UV0")
    for face in data.polygons:
        face.material_index = slot
        face.use_smooth = 0 < face.index < len(data.polygons) - 1
        seam = 0 < face.index < len(data.polygons) - 1 and (face.index - 1) % samples == samples - 1
        for loop_index in face.loop_indices:
            point = data.loops[loop_index].vertex_index
            ring, sample = divmod(point, samples)
            if face.use_smooth:
                u = (path[ring][0] + 0.41) / 0.94
                v = (samples if seam and sample == 0 else sample) / samples
            else:
                angle = sample * 2 * pi / samples
                u, v = 0.5 + 0.45 * cos(angle), 0.5 + 0.45 * sin(angle)
            uv.data[loop_index].uv = (u, v)
    return obj


def assembled_parts(materials):
    core = [(-0.395, -0.016, 0.022, 0.0006, 0.0006, 0.0), (-0.347, -0.015, 0.018, 0.004, 0.003, 0.0),
            (-0.281, -0.019, 0.016, 0.012, 0.009, -0.18), (-0.207, -0.018, 0.010, 0.022, 0.015, -0.12),
            (-0.119, -0.009, 0.004, 0.036, 0.027, 0.13), (-0.039, 0.0, 0.0, 0.054, 0.040, 0.27),
            (0.047, -0.005, 0.0, 0.056, 0.047, 0.49), (0.138, 0.0, -0.003, 0.051, 0.042, 0.64),
            (0.231, 0.004, -0.002, 0.039, 0.034, 0.82), (0.314, 0.003, 0.0, 0.026, 0.024, 0.95),
            (0.388, 0.001, 0.002, 0.014, 0.014, 1.07), (0.460, 0.0, 0.0, 0.0055, 0.005, 1.12),
            (0.521, 0.0, 0.0, 0.00045, 0.00045, 1.23)]
    parts = [fluid_shape("Concentrated fluid lance", core, materials, 0, 18, 0.13)]
    # The two trailing surfaces are connected to the dense head. They suggest
    # fluid shear rather than separate or corruption-amplified projectiles.
    crest_a = [(-0.369, 0.041, -0.029, 0.0004, 0.0005, 0.0), (-0.289, 0.049, -0.025, 0.004, 0.003, 0.25),
               (-0.206, 0.043, -0.005, 0.010, 0.004, 0.51), (-0.124, 0.031, 0.023, 0.015, 0.005, 0.95),
               (-0.028, 0.010, 0.048, 0.017, 0.007, 1.22), (0.071, -0.026, 0.047, 0.015, 0.008, 1.58),
               (0.151, -0.047, 0.021, 0.012, 0.008, 1.71), (0.232, -0.035, 0.002, 0.009, 0.006, 2.1),
               (0.326, -0.017, -0.004, 0.004, 0.004, 2.34), (0.405, -0.005, -0.002, 0.0006, 0.001, 2.5)]
    crest_b = [(-0.309, -0.039, 0.035, 0.0005, 0.0005, 0.0), (-0.237, -0.040, 0.036, 0.004, 0.003, -0.4),
               (-0.167, -0.042, 0.022, 0.006, 0.004, -0.67), (-0.091, -0.044, 0.002, 0.010, 0.005, -0.89),
               (-0.016, -0.035, -0.028, 0.011, 0.006, -1.1), (0.071, -0.002, -0.046, 0.012, 0.006, -1.31),
               (0.152, 0.019, -0.041, 0.009, 0.004, -1.48), (0.258, 0.028, -0.017, 0.006, 0.003, -1.72),
               (0.356, 0.013, -0.007, 0.0006, 0.0005, -2.05)]
    parts.append(fluid_shape("Upper crimson shear crest", crest_a, materials, 1, 9, 0.18))
    parts.append(fluid_shape("Lower crimson shear crest", crest_b, materials, 1, 9, 0.15))
    thin_gold = [(-0.233, 0.044, -0.015), (-0.178, 0.039, 0.003), (-0.126, 0.030, 0.025),
                 (-0.064, 0.018, 0.048), (-0.014, 0.003, 0.058), (0.060, -0.025, 0.059),
                 (0.124, -0.051, 0.041), (0.167, -0.057, 0.024), (0.218, -0.049, 0.009),
                 (0.270, -0.034, 0.000), (0.323, -0.021, -0.002), (0.380, -0.012, -0.002)]
    path = [(x, y, z, r, r * 0.72, 0.0) for (x, y, z), r in zip(thin_gold,
            (0.00038, 0.0010, 0.0014, 0.0019, 0.0023, 0.00258, 0.00244, 0.0019, 0.0015, 0.0012, 0.0008, 0.0002))]
    parts.append(fluid_shape("Faint muted-gold surface filament", path, materials, 2, 7, 0.06))
    return parts


def draw_preview(scene):
    slate = material("Review slate", (0.022, 0.025, 0.031), 0.80, 0.0, 0.0)
    bpy.ops.mesh.primitive_plane_add(size=40, location=(0, 0, -0.123))
    bpy.context.object.data.materials.append(slate)
    focus = Vector((0.054, 0.0, 0.003))
    bpy.ops.object.camera_add(location=(0.36, -1.45, 0.47))
    camera = bpy.context.object
    camera.rotation_euler = (focus - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 1.04
    scene.camera = camera
    for placement, power, width, color in (((0.03, -0.54, 0.52), 17, 0.37, (1.0, 0.82, 0.74)),
                                          ((0.15, 0.49, 0.33), 26, 0.36, (1.0, 0.31, 0.34)),
                                          ((-0.35, 0.016, 0.20), 8, 0.24, (0.65, 0.76, 1.0))):
        bpy.ops.object.light_add(type="AREA", location=placement)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, width, color
        light.rotation_euler = (focus - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Low ambient preview environment")
    scene.world.color = (0.071, 0.078, 0.094)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1060, 680
    scene.render.filepath = str(ROOT / "Stage6BloodLanceStudy.png")
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    materials = [
        material("BloodLance_DarkFluid", (0.093, 0.0042, 0.013), 0.43, 0.06, 0.08),
        material("BloodLance_CrimsonCrest", (0.195, 0.008, 0.025), 0.43, 0.07, 0.23),
        material("BloodLance_GoldFilament", (0.32, 0.174, 0.053), 0.39, 0.32, 0.35),
    ]
    parts = assembled_parts(materials)
    for obj in parts:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    model = bpy.context.object
    model.name = model.data.name = NAME
    model["orientation"] = "Travel +X, body pivot at origin, no collision. Provisional effects study."
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        draw_preview(scene)
    return path


def verify(path):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert bpy.data.objects[NAME]["orientation"].startswith("Travel +X")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    model = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1 and model.type == "MESH"
    assert [mat.name for mat in model.data.materials] == ["BloodLance_DarkFluid", "BloodLance_CrimsonCrest", "BloodLance_GoldFilament"]
    assert {polygon.material_index for polygon in model.data.polygons} == {0, 1, 2}
    assert model.data.uv_layers.get("UV0") and model.matrix_world.translation.length < 1e-5
    assert all(-1e-5 <= value <= 1.00001 for loop in model.data.uv_layers["UV0"].data for value in loop.uv)
    points = [model.matrix_world @ v.co for v in model.data.vertices]
    assert abs(min(point.x for point in points) - (-0.395)) < 1e-5
    assert abs(max(point.x for point in points) - 0.521) < 1e-5
    assert max((p.y ** 2 + p.z ** 2) ** 0.5 for p in points if p.x > 0.5) < 0.001
    model.data.calc_loop_triangles()
    triangles = len(model.data.loop_triangles)
    assert triangles <= 1000, triangles
    print(f"VERIFIED Blender source reopen and FBX round trip at {tuple(round(v, 4) for v in model.dimensions)} m, {triangles} triangles")
    print("VERIFIED taper to +X, body-centred pivot, one visual mesh, three material slots, and UV0")


if __name__ == "__main__":
    verify(build())
