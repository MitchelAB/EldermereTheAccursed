"""Render one optional, text-free Campaign Setup panel backing in Blender.

Blender -b --python-exit-code 1 --python generate_campaign_setup_panel.py
The straight sections and nominal 30 px corners are suited to nine-slice scaling.
"""

from array import array
from math import cos, pi, sin
from pathlib import Path

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
SIZE = (1024, 640)
SOURCE = ROOT / "CampaignSetupPanelStudy.blend"
TEXTURE = ROOT / "T_SetupPanelBacking.png"
PREVIEW = ROOT / "CampaignSetupPanelPreview.png"


def patina(name, low, high, metal, roughness, scale, bump_amount):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*(0.5 * (a + b) for a, b in zip(low, high)), 1.0)
    if mat.node_tree is None:
        mat.use_nodes = True
    tree = mat.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Metallic"].default_value = metal
    shader.inputs["Roughness"].default_value = roughness
    coords = tree.nodes.new("ShaderNodeTexCoord")
    noise = tree.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = scale
    noise.inputs["Detail"].default_value = 3.6
    noise.inputs["Roughness"].default_value = 0.63
    tone = tree.nodes.new("ShaderNodeValToRGB")
    tone.color_ramp.elements[0].position = 0.12
    tone.color_ramp.elements[0].color = (*low, 1.0)
    tone.color_ramp.elements[1].position = 0.90
    tone.color_ramp.elements[1].color = (*high, 1.0)
    bump = tree.nodes.new("ShaderNodeBump")
    bump.inputs["Distance"].default_value = bump_amount
    bump.inputs["Strength"].default_value = 0.14
    tree.links.new(coords.outputs["Object"], noise.inputs["Vector"])
    tree.links.new(noise.outputs["Fac"], tone.inputs[0])
    tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
    tree.links.new(tone.outputs["Color"], shader.inputs["Base Color"])
    tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return mat


def outline(width, height, radius, z):
    points = []
    for index, (x, y) in enumerate(((width / 2 - radius, height / 2 - radius),
                                    (-width / 2 + radius, height / 2 - radius),
                                    (-width / 2 + radius, -height / 2 + radius),
                                    (width / 2 - radius, -height / 2 + radius))):
        for segment in range(11):
            angle = (index * 0.5 + segment / 20) * pi
            points.append((x + radius * cos(angle), y + radius * sin(angle), z))
    return points


def make_panel():
    materials = [
        patina("Panel / dark backing", (0.0215, 0.023, 0.028), (0.035, 0.038, 0.044), 0.35, 0.78, 21, 0.0020),
        patina("Panel / patinated steel edge", (0.048, 0.047, 0.046), (0.096, 0.088, 0.076), 0.54, 0.65, 32, 0.0017),
        patina("Panel / inset joint", (0.014, 0.0145, 0.017), (0.025, 0.025, 0.027), 0.28, 0.81, 26, 0.0011),
        patina("Panel / quiet charcoal face", (0.029, 0.030, 0.034), (0.044, 0.046, 0.052), 0.25, 0.78, 17, 0.0019),
    ]
    profiles = ((9.940, 6.190, 0.239, -0.037), (9.984, 6.234, 0.257, 0.0), (9.984, 6.234, 0.257, 0.020),
                (9.940, 6.190, 0.237, 0.040), (9.908, 6.158, 0.223, 0.041), (9.853, 6.103, 0.193, 0.031),
                (9.796, 6.046, 0.168, 0.031), (9.763, 6.013, 0.157, 0.040), (9.716, 5.966, 0.137, 0.043))
    bands = (0, 0, 1, 1, 1, 2, 2, 3)
    points = [point for ring in profiles for point in outline(*ring)]
    count = 44
    faces = [tuple(reversed(range(count)))]
    slots = [0]
    for row, slot in enumerate(bands):
        for side in range(count):
            a, b = row * count + side, row * count + (side + 1) % count
            faces.append((a, b, b + count, a + count))
            slots.append(slot)
    faces.append(tuple(range(len(points) - count, len(points))))
    slots.append(3)
    mesh = bpy.data.meshes.new("Continuous shallow panel frame")
    mesh.from_pydata(points, [], faces)
    mesh.update()
    for material in materials:
        mesh.materials.append(material)
    obj = bpy.data.objects.new("Dark patinated backing panel", mesh)
    bpy.context.collection.objects.link(obj)
    for face, index in zip(mesh.polygons, slots):
        face.material_index = index
    obj["slicing"] = "30 px (normalized 0.0293 left/right, 0.0469 top/bottom), 1024 × 640 source"
    return obj


def scene_setup():
    scene = bpy.context.scene
    scene.name = "Campaign Setup / charcoal backing study"
    make_panel()
    bpy.ops.object.camera_add(location=(0.0, 0.0, 10.0))
    camera = bpy.context.object
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 10.240
    camera.rotation_euler = (0, 0, 0)
    scene.camera = camera
    for pos, watts, size, breadth, color in (
        ((-0.61, 2.55, 7.65), 378, 15, 9, (1.0, 0.92, 0.80)),
        ((0.90, -2.20, 6.10), 258, 15, 8, (0.78, 0.87, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=pos)
        light = bpy.context.object
        light.data.shape = "RECTANGLE"
        light.data.energy, light.data.size, light.data.size_y, light.data.color = watts, size, breadth, color
        light.rotation_euler = (-light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Panel neutral studio")
    scene.world.color = (0.079, 0.081, 0.087)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 26
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = SIZE
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.image_settings.color_depth = "8"
    scene.render.film_transparent = True
    scene.render.filepath = str(TEXTURE)
    return scene


def verify():
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert bpy.context.scene.camera.type == "CAMERA" and len(bpy.context.scene.objects) == 4
    image = bpy.data.images.load(str(TEXTURE))
    assert tuple(image.size) == SIZE and image.channels == 4
    pixels = array("f", [0]) * (SIZE[0] * SIZE[1] * 4)
    image.pixels.foreach_get(pixels)
    w, h = SIZE

    def at(x, y):
        start = 4 * (y * w + x)
        return pixels[start:start + 4]

    assert all(at(x, y)[3] == 0.0 for x, y in ((0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)))
    samples = [at(x, y) for x in range(66, w - 66, 39) for y in range(66, h - 66, 39)]
    assert all(sample[3] > 0.995 for sample in samples)
    values = [sum(sample[:3]) / 3 for sample in samples]
    assert max(values) - min(values) < 0.105
    assert any(0.02 < pixels[index] < 0.98 for index in range(3, len(pixels), 4))
    image.scale(512, 320)
    image.filepath_raw = str(PREVIEW)
    image.file_format = "PNG"
    image.save()
    print(f"VERIFIED Blender reopen, 1024 × 640 RGBA, transparent corners, antialiased edges and {len(samples)} opaque center samples")
    print(f"VERIFIED 512 × 320 preview and low center tone variation ({max(values) - min(values):.3f})")


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene_setup()
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    bpy.ops.render.render(write_still=True)
    verify()


if __name__ == "__main__":
    main()
