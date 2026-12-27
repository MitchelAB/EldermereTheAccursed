"""Generate the Stage 6 shared Soul Strike sweep card study and verify its FBX.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Travel is +X. UV0 U runs tail-to-leading-edge; V runs across a card.
The preview shader demonstrates alpha falloff; recreate it in Unreal if selected.
"""

from math import sin
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "Stage6SoulStrikeStudy.blend"
NAME = "SM_Stage6SoulStrikeSweep"
SLOTS = ("SoulStrike_AshSweep", "SoulStrike_SoftFalloff", "SoulStrike_EntityAccent")


def fade_card(name, color, power, density):
    """An example translucent ash surface for the Cycles review image only."""
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, density)
    if mat.node_tree is None:
        mat.use_nodes = True
    tree = mat.node_tree
    tree.nodes.clear()
    alpha = tree.nodes.new("ShaderNodeBsdfTransparent")
    emission = tree.nodes.new("ShaderNodeEmission")
    emission.inputs["Color"].default_value = (*color, 1.0)
    emission.inputs["Strength"].default_value = power
    blend = tree.nodes.new("ShaderNodeMixShader")
    output = tree.nodes.new("ShaderNodeOutputMaterial")
    uv = tree.nodes.new("ShaderNodeTexCoord")
    split = tree.nodes.new("ShaderNodeSeparateXYZ")
    tree.links.new(uv.outputs["UV"], split.inputs[0])

    def ramp(channel, stops):
        node = tree.nodes.new("ShaderNodeValToRGB")
        color_ramp = node.color_ramp
        color_ramp.interpolation = "EASE"
        for index, (position, value) in enumerate(stops):
            element = color_ramp.elements[index] if index < 2 else color_ramp.elements.new(position)
            element.position = position
            element.color = (value, value, value, 1.0)
        tree.links.new(split.outputs[channel], node.inputs[0])
        return node.outputs["Color"]

    shape = ramp("X", ((0.0, 0.01), (1.0, 0.03), (0.28, 0.68), (0.82, 1.0)))
    cross = ramp("Y", ((0.0, 0.0), (1.0, 0.0), (0.28, 0.47), (0.51, 1.0), (0.75, 0.38)))
    noise = tree.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = 11.5
    noise.inputs["Detail"].default_value = 4.5
    noise.inputs["Roughness"].default_value = 0.73
    stretch = tree.nodes.new("ShaderNodeVectorMath")
    stretch.operation = "MULTIPLY"
    stretch.inputs[1].default_value = (2.5, 0.82, 1.0)
    tree.links.new(uv.outputs["UV"], stretch.inputs[0])
    tree.links.new(stretch.outputs["Vector"], noise.inputs["Vector"])

    grain = tree.nodes.new("ShaderNodeMapRange")
    grain.inputs["To Min"].default_value = 0.21
    grain.inputs["To Max"].default_value = 1.0
    tree.links.new(noise.outputs["Fac"], grain.inputs["Value"])

    def multiply(a, b):
        node = tree.nodes.new("ShaderNodeMath")
        node.operation = "MULTIPLY"
        tree.links.new(a, node.inputs[0])
        if isinstance(b, float):
            node.inputs[1].default_value = b
        else:
            tree.links.new(b, node.inputs[1])
        return node.outputs[0]

    opacity = multiply(multiply(multiply(shape, cross), grain.outputs[0]), density)
    tree.links.new(opacity, blend.inputs[0])
    tree.links.new(alpha.outputs[0], blend.inputs[1])
    tree.links.new(emission.outputs[0], blend.inputs[2])
    tree.links.new(blend.outputs[0], output.inputs["Surface"])
    return mat


def ribbon(name, samples, materials, slot):
    vertices, quads = [], []
    for x, y, z, width, roll in samples:
        axis = Vector((0.0, sin(roll), 1.0 - 0.45 * abs(sin(roll)))).normalized()
        centre = Vector((x, y, z))
        vertices.extend((centre - axis * (width / 2), centre, centre + axis * (width / 2)))
    for row in range(len(samples) - 1):
        for column in range(2):
            index = 3 * row + column
            quads.append((index, index + 3, index + 4, index + 1))
    data = bpy.data.meshes.new(name)
    data.from_pydata(vertices, [], quads)
    data.update()
    for mat in materials:
        data.materials.append(mat)
    uv = data.uv_layers.new(name="UV0")
    tail, tip = samples[0][0], samples[-1][0]
    for polygon in data.polygons:
        polygon.material_index = slot
        for loop in polygon.loop_indices:
            row, col = divmod(data.loops[loop].vertex_index, 3)
            uv.data[loop].uv = ((samples[row][0] - tail) / (tip - tail), col / 2)
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    return obj


def cards(materials):
    paths = (
        ("Main ash-white sweep", 0, ((-0.419, 0.035, -0.106, 0.005, -.31), (-0.330, 0.030, -0.096, 0.047, -.23),
          (-0.225, 0.007, -0.072, 0.084, -.18), (-0.113, -0.009, -0.033, 0.108, -.04),
          (-0.008, -0.022, 0.016, 0.124, .22), (0.096, -0.004, 0.065, 0.127, .48),
          (0.194, 0.018, 0.095, 0.104, .67), (0.274, 0.039, 0.112, 0.055, .73),
          (0.340, 0.055, 0.103, 0.004, .85))),
        ("Cross-angle ash sweep", 0, ((-0.376, -0.071, -0.060, 0.004, .85), (-0.277, -0.060, -0.053, 0.024, 1.25),
          (-0.177, -0.037, -0.029, 0.044, 1.47), (-0.066, -0.012, 0.011, 0.073, 1.53),
          (0.045, 0.024, 0.040, 0.089, 1.37), (0.146, 0.035, 0.056, 0.068, 1.24),
          (0.233, 0.042, 0.072, 0.039, .91), (0.316, 0.050, 0.092, 0.003, .72))),
        ("Broad fading ash wake", 1, ((-0.470, 0.048, -0.116, 0.003, -.51), (-0.352, 0.052, -0.096, 0.062, -.43),
          (-0.237, 0.046, -0.059, 0.116, -.31), (-0.122, 0.038, -0.016, 0.146, -.11),
          (-0.010, 0.031, 0.027, 0.184, .17), (0.105, 0.049, 0.075, 0.159, .46),
          (0.222, 0.062, 0.101, 0.099, .78), (0.332, 0.065, 0.092, 0.004, .91))),
        ("Offset thin ash wake", 1, ((-0.392, -0.055, -0.044, 0.003, -1.0), (-0.291, -0.093, -0.049, 0.025, -1.38),
          (-0.174, -0.118, -0.039, 0.047, -1.49), (-0.081, -0.090, -0.004, 0.060, -1.27),
          (0.025, -0.050, 0.018, 0.075, -1.14), (0.119, -0.015, 0.047, 0.051, -.85),
          (0.220, 0.023, 0.065, 0.010, -.70), (0.285, 0.042, 0.083, 0.003, -.61))),
        ("Separate tint surface below", 2, ((-0.356, -0.036, -0.113, 0.0013, .48),
          (-0.247, -0.054, -0.101, 0.013, .49), (-0.139, -0.070, -0.057, 0.022, .78),
          (-0.018, -0.054, -0.013, 0.025, .96), (0.084, -0.028, 0.016, 0.023, 1.00),
          (0.169, 0.006, 0.044, 0.016, .71), (0.254, 0.035, 0.065, 0.009, .47), (0.315, 0.049, 0.090, 0.002, .44))),
        ("Separate tint surface above", 2, ((-0.267, 0.061, -0.041, 0.0013, -.51),
          (-0.175, 0.058, -0.016, 0.011, -.47), (-0.093, 0.025, 0.031, 0.015, -.34),
          (-0.007, 0.001, 0.079, 0.022, -.27), (0.079, 0.006, 0.116, 0.021, -.23),
          (0.175, 0.020, 0.138, 0.016, -.19), (0.261, 0.044, 0.137, 0.009, -.5), (0.325, 0.055, 0.112, 0.0015, -.61))),
    )
    return [ribbon(name, samples, materials, slot) for name, slot, samples in paths]


def review(scene):
    # Dark slate provides contrast for partial alpha without adding to the FBX.
    slate = bpy.data.materials.new("Review slate")
    slate.diffuse_color = (0.022, 0.026, 0.035, 1.0)
    bpy.ops.mesh.primitive_plane_add(size=30, location=(0, 0, -0.213))
    bpy.context.object.data.materials.append(slate)
    target = Vector((-0.048, 0.026, 0.016))
    bpy.ops.object.camera_add(location=(-0.022, -1.93, 0.31))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 0.943
    scene.camera = camera
    bpy.ops.object.light_add(type="AREA", location=(0.0, -0.31, 0.39))
    light = bpy.context.object
    light.data.energy, light.data.size, light.data.color = 4.4, 0.51, (0.75, 0.85, 1.0)
    light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Dark spectral study ambient")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes.get("Background").inputs[0].default_value = (0.026, 0.033, 0.048, 1.0)
    scene.world.node_tree.nodes.get("Background").inputs[1].default_value = 0.36
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 36
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1040, 720
    scene.render.filepath = str(ROOT / "Stage6SoulStrikeStudy.png")
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    materials = [fade_card(SLOTS[0], (0.77, 0.75, 0.69), 1.7, 0.83),
                 fade_card(SLOTS[1], (0.49, 0.52, 0.56), 0.92, 0.52),
                 fade_card(SLOTS[2], (0.45, 0.55, 0.57), 1.3, 0.57)]
    parts = cards(materials)
    collection = bpy.data.collections.new("Soul Strike / editable shared and tint cards")
    scene.collection.children.link(collection)
    for part in parts:
        for owner in tuple(part.users_collection):
            owner.objects.unlink(part)
        collection.objects.link(part)
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    bpy.ops.object.join()
    model = bpy.context.object
    model.name = model.data.name = NAME
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        review(scene)
    return path


def verify(path):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    source_parts = bpy.data.collections["Soul Strike / editable shared and tint cards"].objects
    assert len(source_parts) == 6 and sum(part.name.startswith("Separate tint") for part in source_parts) == 2
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    model = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1 and model.type == "MESH"
    assert tuple(mat.name for mat in model.data.materials) == SLOTS
    assert {polygon.material_index for polygon in model.data.polygons} == {0, 1, 2}
    assert model.matrix_world.translation.length < 1e-5
    uv = model.data.uv_layers["UV0"]
    assert all(-1e-5 <= value <= 1.00001 for loop in uv.data for value in loop.uv)
    points = [model.matrix_world @ v.co for v in model.data.vertices]
    assert abs(min(point.x for point in points) + 0.470) < 1e-5
    assert abs(max(point.x for point in points) - 0.340) < 1e-5
    # Each layer carries its own full 0–1 fade coordinates, with no seam in U.
    for slot in range(3):
        coordinates = [uv.data[index].uv for face in model.data.polygons if face.material_index == slot
                       for index in face.loop_indices]
        assert all(min(coord[axis] for coord in coordinates) == 0 and max(coord[axis] for coord in coordinates) == 1
                   for axis in range(2))
    model.data.calc_loop_triangles()
    triangles = len(model.data.loop_triangles)
    assert triangles < 250, triangles
    print(f"VERIFIED source reopen with six editable cards and FBX round trip at {tuple(round(v, 4) for v in model.dimensions)} m, {triangles} triangles")
    print("VERIFIED +X direction, centred pivot, one mesh, separate tint surfaces, and full fade UV bounds per material")


if __name__ == "__main__":
    verify(build())
