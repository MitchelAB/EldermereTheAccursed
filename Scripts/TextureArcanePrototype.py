"""Add original packed surface maps to the existing Blender kit without rebuilding meshes."""

from array import array
from math import sin, tau
from pathlib import Path

import bpy


SIZE = 512
KIT = Path(__file__).resolve().parents[1] / "Assets" / "ArcanePrototype"


def bounded(value):
    return min(1.0, max(0.0, value))


def surface_map(name, iron):
    pixels = array("f")
    for row in range(SIZE):
        y = tau * row / SIZE
        for column in range(SIZE):
            x = tau * column / SIZE
            cloud = sin(3 * x + 2 * y + 1.5 * sin(y)) * sin(2 * y - x)
            chips = sin(15 * x + 9 * y + 1.2 * cloud) * sin(11 * y - 7 * x + cloud)
            grit = sin(71 * x - 39 * y + 2 * chips) * sin(53 * y + 59 * x)
            grain = sin(125 * y + 3 * cloud) * sin(6 * x - 2 * y) if iron else grit
            height = bounded(0.53 + 0.18 * chips + 0.12 * grit)
            lightness = bounded(0.72 + 0.17 * cloud + 0.08 * chips + 0.06 * grain)
            roughness = bounded((0.56 if iron else 0.83) + 0.09 * cloud + 0.05 * chips)
            pixels.extend((lightness, roughness, height, 1.0))
    image = bpy.data.images.get(name) or bpy.data.images.new(name, SIZE, SIZE, alpha=False)
    image.colorspace_settings.name = "Non-Color"
    image.pixels.foreach_set(pixels)
    image.file_format = "PNG"
    image.filepath_raw = str(KIT / "Textures" / f"{name}.png")
    image.save()
    image.pack()
    return image


def texture_material(material, image, iron):
    material.use_nodes = True
    nodes = material.node_tree.nodes
    links = material.node_tree.links
    for node in list(nodes):
        if node.name.startswith("Arcane Surface"):
            nodes.remove(node)
    shader = next(node for node in nodes if node.type == "BSDF_PRINCIPLED")
    shader.inputs["Metallic"].default_value = 0.62 if iron else 0.0
    coordinates = nodes.new("ShaderNodeTexCoord")
    coordinates.name = "Arcane Surface Coordinates"
    coordinates.location = (-850, 100)
    texture = nodes.new("ShaderNodeTexImage")
    texture.name = "Arcane Surface Texture"
    texture.label = "Packed surface: value, roughness, height"
    texture.image = image
    texture.projection = "BOX"
    texture.projection_blend = 0.25
    texture.location = (-630, 100)
    channels = nodes.new("ShaderNodeSeparateColor")
    channels.name = "Arcane Surface Channels"
    channels.location = (-380, 100)
    tint = nodes.new("ShaderNodeMixRGB")
    tint.name = "Arcane Surface Tint"
    tint.blend_type = "MULTIPLY"
    tint.inputs[0].default_value = 1
    tint.inputs[1].default_value = material.diffuse_color
    tint.location = (-150, 280)
    bump = nodes.new("ShaderNodeBump")
    bump.name = "Arcane Surface Bump"
    bump.inputs["Strength"].default_value = 0.2 if iron else 0.35
    bump.inputs["Distance"].default_value = 0.011 if iron else 0.022
    bump.location = (-150, -90)
    links.new(coordinates.outputs["Object"], texture.inputs["Vector"])
    links.new(texture.outputs["Color"], channels.inputs["Color"])
    links.new(channels.outputs["Red"], tint.inputs[2])
    links.new(tint.outputs[0], shader.inputs["Base Color"])
    links.new(channels.outputs["Green"], shader.inputs["Roughness"])
    links.new(channels.outputs["Blue"], bump.inputs["Height"])
    links.new(bump.outputs["Normal"], shader.inputs["Normal"])


if __name__ == "__main__":
    (KIT / "Textures").mkdir(exist_ok=True)
    stone = surface_map("T_ArcaneStone_Surface", False)
    iron = surface_map("T_ArcaneIron_Surface", True)
    for name in ("Basalt", "Weathered", "Trim", "Iron"):
        texture_material(bpy.data.materials[name], iron if name == "Iron" else stone, name == "Iron")
    bpy.ops.wm.save_as_mainfile(filepath=str(KIT / "ArcanePrototype.blend"))
    print("ARCANE_TEXTURES: two 512x512 packed maps, four textured materials.")
