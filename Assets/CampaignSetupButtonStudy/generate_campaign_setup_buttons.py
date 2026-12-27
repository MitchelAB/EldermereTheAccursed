"""Render four text-free, transparent WarlockStory Campaign Setup buttons.

Blender -b --python-exit-code 1 --python generate_campaign_setup_buttons.py
Each scene is editable. Targets are 768 x 128 RGBA; review samples are 160 x 36.
"""

from array import array
from math import cos, pi, sin
from pathlib import Path

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "CampaignSetupButtonStudy.blend"
SIZE = (768, 128)
REVIEW_SIZE = (160, 36)
STATES = (
    ("Primary", True, False), ("PrimaryHover", True, True),
    ("Secondary", False, False), ("SecondaryHover", False, True),
)


def surface(name, low, high, metallic, roughness, scale):
    material = bpy.data.materials.new(name)
    material.diffuse_color = (*(0.5 * (a + b) for a, b in zip(low, high)), 1.0)
    if material.node_tree is None:
        material.use_nodes = True
    tree = material.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    coordinate = tree.nodes.new("ShaderNodeTexCoord")
    grain = tree.nodes.new("ShaderNodeTexNoise")
    grain.inputs["Scale"].default_value = scale
    grain.inputs["Detail"].default_value = 3.1
    grain.inputs["Roughness"].default_value = 0.64
    color = tree.nodes.new("ShaderNodeValToRGB")
    color.color_ramp.elements[0].position = 0.14
    color.color_ramp.elements[0].color = (*low, 1.0)
    color.color_ramp.elements[1].position = 0.86
    color.color_ramp.elements[1].color = (*high, 1.0)
    bump = tree.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.11
    bump.inputs["Distance"].default_value = 0.0020
    tree.links.new(coordinate.outputs["Object"], grain.inputs["Vector"])
    tree.links.new(grain.outputs["Fac"], color.inputs[0])
    tree.links.new(color.outputs["Color"], shader.inputs["Base Color"])
    tree.links.new(grain.outputs["Fac"], bump.inputs["Height"])
    tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return material


def outline(width, height, radius, z):
    vertices = []
    for corner, (x, y) in enumerate(((width / 2 - radius, height / 2 - radius),
                                     (-width / 2 + radius, height / 2 - radius),
                                     (-width / 2 + radius, -height / 2 + radius),
                                     (width / 2 - radius, -height / 2 + radius))):
        for sample in range(9):
            angle = (corner * 0.5 + sample / 16) * pi
            vertices.append((x + radius * cos(angle), y + radius * sin(angle), z))
    return vertices


def geometry(materials):
    rings = [
        (5.884, 0.864, 0.130, -0.025), (5.944, 0.924, 0.157, -0.005),
        (5.944, 0.924, 0.157, 0.019), (5.903, 0.885, 0.142, 0.048),
        (5.860, 0.842, 0.122, 0.064), (5.816, 0.798, 0.106, 0.065),
        (5.770, 0.748, 0.093, 0.049), (5.707, 0.680, 0.073, 0.046),
        (5.667, 0.641, 0.064, 0.052), (5.620, 0.595, 0.055, 0.060),
    ]
    points = [point for ring in rings for point in outline(*ring)]
    count = 36
    faces = [tuple(reversed(range(count)))]
    slots = [0]
    ring_slots = (0, 0, 0, 1, 1, 1, 2, 2, 3)
    for section, slot in enumerate(ring_slots):
        for sample in range(count):
            next_sample = (sample + 1) % count
            a, b = section * count + sample, section * count + next_sample
            faces.append((a, b, b + count, a + count))
            slots.append(slot)
    faces.append(tuple(range(len(points) - count, len(points))))
    slots.append(3)
    data = bpy.data.meshes.new("Bevelled recessed button profile")
    data.from_pydata(points, [], faces)
    data.update()
    for mat in materials:
        data.materials.append(mat)
    obj = bpy.data.objects.new("Patinated button with inset face", data)
    bpy.context.collection.objects.link(obj)
    for face, slot in zip(data.polygons, slots):
        face.material_index = slot
    return obj


def make_scene(state, primary, hover):
    scene = bpy.data.scenes.new(state)
    bpy.context.window.scene = scene
    state_key = "Primary" if primary else "Secondary"
    scale = 1.19 if hover else 1.0

    def color_scaled(rgb):
        return tuple(value * scale for value in rgb)

    outer = surface(f"{state} / blackened steel base", (0.044, 0.047, 0.048), (0.104, 0.107, 0.103), 0.69, 0.62, 46)
    if primary:
        edge = surface(f"{state} / aged brass rim", color_scaled((0.174, 0.116, 0.053)),
                       color_scaled((0.323, 0.235, 0.128)), 0.72, 0.54 if hover else 0.58, 47)
        center_low, center_high = (0.024, 0.019, 0.015), (0.048, 0.035, 0.023)
    else:
        edge = surface(f"{state} / rubbed steel rim", color_scaled((0.080, 0.084, 0.090)),
                       color_scaled((0.161, 0.152, 0.141)), 0.68, 0.57 if hover else 0.65, 49)
        center_low, center_high = (0.023, 0.026, 0.031), (0.043, 0.048, 0.055)
    inset = surface(f"{state} / recessed oxide seam", (0.009, 0.009, 0.010), (0.018, 0.014, 0.012), 0.38, 0.80, 55)
    face = surface(f"{state} / quiet forged face", color_scaled(center_low), color_scaled(center_high), 0.31, 0.75, 37)
    geometry((outer, edge, inset, face))

    bpy.ops.object.camera_add(location=(0.0, 0.0, 6.0))
    camera = bpy.context.object
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 6.08
    camera.data.lens = 50
    scene.camera = camera
    camera.rotation_euler = (0, 0, 0)
    for location, power, size, scale_y, color in (
        ((-0.35, 1.52, 3.1), 89 if hover else 78, 7.2, 1.55, (1.0, 0.89, 0.73)),
        ((0.80, -1.06, 2.7), 44 if hover else 32, 7.0, 1.4, (0.76, 0.84, 1.0)),
        ((0.0, 0.21, 3.9), 30, 6.3, 3.2, (0.94, 0.95, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.shape = "RECTANGLE"
        light.data.energy, light.data.size, light.data.size_y, light.data.color = power, size, scale_y, color
        light.rotation_euler = (-light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new(f"{state} neutral studio")
    scene.world.color = (0.075, 0.078, 0.085)
    scene["use"] = f"{state_key} button art candidate. Surface only; typography belongs to Unreal."
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 28
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = SIZE
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.image_settings.color_depth = "8"
    scene.render.filepath = str(ROOT / f"T_SetupButton_{state}.png")
    return scene


def blend_contact_sheet(samples):
    w, h = REVIEW_SIZE
    margin, gap = 16, 12
    output_w, output_h = w * 2 + 2 * margin + gap, h * 2 + 2 * margin + gap
    data = array("f", (0.042, 0.044, 0.05, 1.0)) * (output_w * output_h)
    for sample, (left, bottom) in zip(samples, ((margin, margin * 2 + h + gap - margin),
                                                (margin + w + gap, margin + h + gap),
                                                (margin, margin), (margin + w + gap, margin))):
        for y in range(h):
            for x in range(w):
                source = (y * w + x) * 4
                target = ((bottom + y) * output_w + left + x) * 4
                alpha = sample[source + 3]
                for chan in range(3):
                    data[target + chan] = data[target + chan] * (1.0 - alpha) + sample[source + chan] * alpha
    sheet = bpy.data.images.new("160 × 36 inspection contact sheet", width=output_w, height=output_h, alpha=False)
    sheet.pixels.foreach_set(data)
    sheet.filepath_raw = str(ROOT / "CampaignSetupButtons_160x36.png")
    sheet.file_format = "PNG"
    sheet.save()


def verify():
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert set(scene.name for scene in bpy.data.scenes) == {name for name, _, _ in STATES}
    samples = []
    for state, _, _ in STATES:
        path = ROOT / f"T_SetupButton_{state}.png"
        image = bpy.data.images.load(str(path))
        assert tuple(image.size) == SIZE and image.channels == 4
        data = array("f", [0]) * (SIZE[0] * SIZE[1] * 4)
        image.pixels.foreach_get(data)
        width, height = SIZE
        at = lambda x, y: data[(width * y + x) * 4 + 3]
        assert [at(x, y) for x, y in ((0, 0), (width - 1, 0), (0, height - 1), (width - 1, height - 1))] == [0] * 4
        assert all(at(x, y) > 0.995 for x in (84, 384, 681) for y in (41, 64, 86))
        assert any(0.04 < data[index] < 0.96 for index in range(3, len(data), 4))
        image.scale(*REVIEW_SIZE)
        sample = array("f", [0]) * (REVIEW_SIZE[0] * REVIEW_SIZE[1] * 4)
        image.pixels.foreach_get(sample)
        assert sample[(REVIEW_SIZE[0] * 18 + 80) * 4 + 3] > 0.995
        samples.append(sample)
        print(f"VERIFIED {path.name}: 768 × 128 RGBA, clear corners, antialiased alpha and opaque 160 × 36 center")
    blend_contact_sheet(samples)


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    blank = bpy.context.scene
    scenes = [make_scene(*state) for state in STATES]
    bpy.context.window.scene = scenes[0]
    bpy.data.scenes.remove(blank)
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    for scene in scenes:
        bpy.context.window.scene = scene
        bpy.ops.render.render(write_still=True)
    verify()


if __name__ == "__main__":
    main()
