"""Author an original production-intent damaged medieval timber door in Blender.

Run Blender in background mode with --python-exit-code 1 --python followed by
this script. Pass -- --preview to render the review image under Saved/Artifacts.
"""

from math import cos, pi, sin, tau
from pathlib import Path
import random
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
NAME = "SM_BenchmarkTimberDoor"


def material(name, dark, light, roughness, metal=0.0, grain=None):
    asset = bpy.data.materials.new(name)
    asset.diffuse_color = (*tuple((a + b) * 0.5 for a, b in zip(dark, light)), 1.0)
    if asset.node_tree is None:
        asset.use_nodes = True
    tree = asset.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = asset.diffuse_color
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metal
    if grain:
        coord = tree.nodes.new("ShaderNodeTexCoord")
        stretch = tree.nodes.new("ShaderNodeVectorMath")
        stretch.operation = "MULTIPLY"
        stretch.inputs[1].default_value = grain
        noise = tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = 3.1
        noise.inputs["Detail"].default_value = 4.5
        noise.inputs["Roughness"].default_value = 0.68
        noise.inputs["Distortion"].default_value = 0.11
        color = tree.nodes.new("ShaderNodeValToRGB")
        color.color_ramp.elements[0].position = 0.20
        color.color_ramp.elements[0].color = (*dark, 1.0)
        color.color_ramp.elements[1].position = 0.79
        color.color_ramp.elements[1].color = (*light, 1.0)
        rough = tree.nodes.new("ShaderNodeMapRange")
        rough.inputs["To Min"].default_value = max(roughness - 0.14, 0)
        rough.inputs["To Max"].default_value = min(roughness + 0.12, 1)
        bump = tree.nodes.new("ShaderNodeBump")
        bump.inputs["Distance"].default_value = 0.0025 if metal else 0.006
        bump.inputs["Strength"].default_value = 0.31 if metal else 0.41
        tree.links.new(coord.outputs["Object"], stretch.inputs[0])
        tree.links.new(stretch.outputs["Vector"], noise.inputs["Vector"])
        tree.links.new(noise.outputs["Fac"], color.inputs["Fac"])
        tree.links.new(noise.outputs["Fac"], rough.inputs["Value"])
        tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(color.outputs["Color"], shader.inputs["Base Color"])
        tree.links.new(rough.outputs["Result"], shader.inputs["Roughness"])
        tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return asset


def mesh(name, vertices, faces, surface):
    data = bpy.data.meshes.new(f"{name} mesh")
    data.from_pydata(vertices, [], faces)
    data.update()
    data.materials.append(surface)
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    return obj


def prism(name, outline, front, back, surface, edge=0.0, inner=None):
    """Extrude a YZ polygon. The front of the door faces -X."""
    vertices = [(x, y, z) for x in (front, back) for y, z in outline]
    count = len(outline)
    faces = [tuple(reversed(range(count))), tuple(range(count, count * 2))]
    faces.extend((i, (i + 1) % count, (i + 1) % count + count, i + count) for i in range(count))
    obj = mesh(name, vertices, faces, surface)
    if inner:
        obj.data.materials.append(inner)
        for index in (2, 4, 5):
            if index < len(obj.data.polygons):
                obj.data.polygons[index].material_index = 1
    if edge:
        bpy.context.view_layer.objects.active = obj
        modifier = obj.modifiers.new("Subtle dressed edge", "BEVEL")
        modifier.width = edge
        modifier.segments = 2
        bpy.ops.object.modifier_apply(modifier=modifier.name)
    return obj


def fastener(y, z, surface, x=-0.051):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=8, ring_count=4, radius=1, location=(x, y, z))
    obj = bpy.context.object
    obj.name = "Hammered fastener"
    obj.scale = (0.003, 0.0075, 0.007)
    obj.data.materials.append(surface)
    return obj


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    dark_wood = (0.045, 0.025, 0.013)
    light_wood = (0.197, 0.121, 0.066)
    oak = material("BenchmarkDoor_Oak", dark_wood, light_wood, 0.69, grain=(65, 100, 6.5))
    end = material("BenchmarkDoor_EndGrain", (0.065, 0.042, 0.026), (0.238, 0.166, 0.105), 0.76,
                   grain=(95, 145, 14))
    iron = material("BenchmarkDoor_WroughtIron", (0.035, 0.037, 0.042), (0.131, 0.105, 0.079), 0.59, 0.76,
                    (90, 111, 100))
    check = material("BenchmarkDoor_Checks", (0.029, 0.019, 0.014), (0.061, 0.039, 0.022), 0.83)
    rng = random.Random(731)
    edges = [-0.61, -0.405, -0.225, -0.053, 0.145, 0.319, 0.494, 0.61]
    bottoms = [0.0, 0.0, 0.021, 0.006, 0.027, 0.25, 0.41]
    heights = [2.189, 2.211, 2.207, 2.193, 2.216, 2.196, 2.158]
    parts = []
    for i, (left, right) in enumerate(zip(edges, edges[1:])):
        l, r = left + 0.0026, right - 0.0026
        z, top = bottoms[i], heights[i]
        x = -0.05 + rng.uniform(-0.0029, 0.0038)
        parts.append(prism("Individually shaped riven oak board", [
            (l, z + 0.02), (l + 0.035, z + (0.119 if i == 6 else 0.0)),
            (l + (r - l) * 0.46, z + (0.055 if i >= 5 else 0.0)),
            (r - 0.013, z + (0.126 if i >= 5 else 0.012)), (r, z + 0.165 if i >= 5 else z + 0.107),
            (r + rng.uniform(-0.002, 0.002), top - 0.017), (r - 0.014, top), (l + 0.010, top - 0.006),
        ], x, x + 0.062, oak, 0.0034, inner=end))
        for j in range(5):
            pos = l + rng.uniform(0.016, max(0.018, r - l - 0.015))
            mark = z + rng.uniform(0.09, 2.0 - z)
            length = rng.uniform(0.036, 0.18)
            thickness = rng.uniform(0.00055, 0.0021)
            parts.append(prism("Fine longitudinal weather check", [
                (pos, mark), (pos + thickness * 0.6, mark + length * 0.24),
                (pos + thickness, mark + length * 0.83), (pos - thickness * 0.2, mark + length),
                (pos - thickness * 0.45, mark + length * 0.57),
            ], x - 0.0007, x + 0.002, check))

    for z in (0.636, 1.755):
        parts.append(prism("Rear structural ledge", [(-0.589, z - 0.067), (0.583, z - 0.067),
                                                      (0.57, z + 0.077), (-0.591, z + 0.071)],
                           0.005, 0.078, oak, 0.0045, inner=end))
        parts.append(prism("Tapered forged strap hinge", [(-0.605, z - 0.046), (-0.309, z - 0.035),
                                                           (0.209, z - 0.015), (0.267, z + 0.0),
                                                           (0.187, z + 0.022), (-0.234, z + 0.033),
                                                           (-0.605, z + 0.043)],
                           -0.062, -0.045, iron, 0.0025))
        bpy.ops.mesh.primitive_cylinder_add(vertices=12, radius=0.019, depth=0.122, location=(-0.052, -0.614, z))
        obj = bpy.context.object
        obj.name = "Wrought hinge barrel"
        obj.data.materials.append(iron)
        parts.append(obj)
        for y in (-0.559, -0.31, -0.02, 0.197):
            parts.append(fastener(y, z + rng.uniform(-0.008, 0.008), iron, x=-0.063))
    parts.append(prism("Rear diagonal brace", [(-0.567, 0.769), (-0.483, 0.724), (0.562, 1.585),
                                                 (0.48, 1.688)], 0.005, 0.057, oak, 0.004, inner=end))
    parts.append(prism("Rounded iron pull plate", [(0.435, 1.06), (0.459, 1.089), (0.497, 1.077),
                                                     (0.513, 1.026), (0.484, 0.993), (0.449, 0.997)],
                       -0.060, -0.045, iron, 0.002))
    bpy.ops.mesh.primitive_torus_add(major_segments=18, minor_segments=8, major_radius=0.054,
                                    minor_radius=0.0067, location=(-0.082, 0.47, 1.025), rotation=(0, pi / 2, 0))
    pull = bpy.context.object
    pull.name = "Wrought ring pull"
    pull.data.materials.append(iron)
    parts.extend((pull, fastener(0.471, 1.071, iron, x=-0.061)))

    bpy.ops.object.select_all(action="DESELECT")
    for obj in parts:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    leaf = bpy.context.object
    leaf.name = NAME
    leaf.data.name = NAME
    leaf["purpose"] = "Original WarlockStory production-intent material/lighting benchmark prop"
    leaf["orientation"] = "Blender -X front, +Z up, centered floor pivot"
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.uv.smart_project(angle_limit=1.15192, island_margin=0.005)
    bpy.ops.object.mode_set(mode="OBJECT")
    leaf.data.uv_layers.active.name = "UV0"
    source = ROOT / "BenchmarkTimberDoor.blend"
    bpy.ops.wm.save_as_mainfile(filepath=str(source))
    export = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(export), use_selection=True, object_types={"MESH"},
                            apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                            axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        preview(scene)
    return source, export


def preview(scene):
    bpy.ops.mesh.primitive_plane_add(size=30)
    ground = material("Review floor", (0.036, 0.037, 0.042), (0.045, 0.047, 0.051), 0.89)
    bpy.context.object.data.materials.append(ground)
    target = Vector((0.0, 0.0, 1.07))
    bpy.ops.object.camera_add(location=(-4.06, -1.3, 1.9))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 2.84
    scene.camera = camera
    for position, power, size, tint in [
        ((-3.2, -2.65, 3.35), 490, 2.45, (1.0, 0.856, 0.72)),
        ((-1.14, 2.35, 2.16), 230, 1.73, (0.71, 0.84, 1.0)),
        ((1.6, 0.41, 3.29), 330, 1.9, (0.77, 0.84, 1.0)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=position)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, size, tint
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Neutral backdrop")
    scene.world.color = (0.08, 0.09, 0.1)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 21
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 800, 900
    path = ROOT.parents[1] / "Saved" / "Artifacts" / "BenchmarkTimberDoor.png"
    path.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


def verify(source, export):
    bpy.ops.wm.open_mainfile(filepath=str(source))
    assert len(bpy.context.scene.objects) == 1 and bpy.data.objects.get(NAME)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(export))
    leaf = bpy.data.objects[NAME]
    assert len(leaf.data.materials) == 4 and leaf.data.uv_layers.get("UV0")
    assert leaf.matrix_world.translation.length < 0.0001
    bounds = [leaf.matrix_world @ Vector(corner) for corner in leaf.bound_box]
    assert abs(min(point.z for point in bounds)) < 0.001
    assert 2.17 < leaf.dimensions.z < 2.24 and 1.1 < leaf.dimensions.y < 1.35
    leaf.data.calc_loop_triangles()
    trigs = len(leaf.data.loop_triangles)
    assert trigs < 4200
    print(f"VERIFIED source reopen and FBX round trip: {trigs} triangles; {tuple(round(x, 3) for x in leaf.dimensions)} m; "
          "floor pivot and UV0; four material slots", flush=True)


if __name__ == "__main__":
    verify(*build())
