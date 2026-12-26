"""Import the Blender surface maps and add them to the four existing kit materials."""

from pathlib import Path

import unreal


KIT = "/Game/WarlockStory/Dev/ArcaneKit"
SOURCE = Path(__file__).resolve().parents[1] / "Assets" / "ArcanePrototype" / "Textures"


def import_surface(name):
    folder = f"{KIT}/Textures"
    path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(SOURCE / f"{name}.png"))
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("automated", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = unreal.load_asset(path)
    if not texture:
        raise RuntimeError(f"Could not import {path}.")
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    texture.set_editor_property("srgb", False)
    if not unreal.EditorAssetLibrary.save_loaded_asset(texture):
        raise RuntimeError(f"Could not save {path}.")
    return texture


def texture_material(name, texture, tint, metallic):
    material = unreal.load_asset(f"{KIT}/{name}")
    graph = unreal.MaterialEditingLibrary
    existing = graph.get_material_property_input_node(material, unreal.MaterialProperty.MP_BASE_COLOR)
    if isinstance(existing, unreal.MaterialExpressionMultiply):
        unreal.log(f"Preserving existing texture graph on {name}.")
        return
    if existing and not isinstance(existing, unreal.MaterialExpressionConstant3Vector):
        raise RuntimeError(f"Preserving an unrecognised base-color graph on {name}.")

    def node(kind, x, y):
        return graph.create_material_expression(material, kind, x, y)

    def link(source, target, input_name):
        if not graph.connect_material_expressions(source, "", target, input_name):
            raise RuntimeError(f"Could not connect {input_name} on {name}.")

    def output(expression, prop):
        if not graph.connect_material_property(expression, "", prop):
            raise RuntimeError(f"Could not connect {prop} on {name}.")

    tex = node(unreal.MaterialExpressionTextureObject, -980, -150)
    tex.set_editor_property("texture", texture)
    tex.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    world = node(unreal.MaterialExpressionWorldPosition, -980, 40)
    origin = node(unreal.MaterialExpressionObjectPositionWS, -980, 190)
    position = node(unreal.MaterialExpressionSubtract, -750, 45)
    link(world, position, "A")
    link(origin, position, "B")
    normal = node(unreal.MaterialExpressionPixelNormalWS, -750, 210)
    sample = node(unreal.MaterialExpressionCustom, -495, -150)
    sample.set_editor_property("description", "Object-relative arcane kit triplanar surface")
    sample.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs = []
    for key in ("Tile", "Position", "Normal"):
        item = unreal.CustomInput()
        item.set_editor_property("input_name", unreal.Name(key))
        inputs.append(item)
    sample.set_editor_property("inputs", inputs)
    sample.set_editor_property("code", """
        float3 p = Position / 95.0;
        float3 w = pow(abs(Normal), 4.0);
        w /= max(dot(w, float3(1.0, 1.0, 1.0)), 0.001);
        return Texture2DSample(Tile, TileSampler, p.yz).rgb * w.x
             + Texture2DSample(Tile, TileSampler, p.xz).rgb * w.y
             + Texture2DSample(Tile, TileSampler, p.xy).rgb * w.z;
    """)
    link(tex, sample, "Tile")
    link(position, sample, "Position")
    link(normal, sample, "Normal")

    values = node(unreal.MaterialExpressionComponentMask, -245, -100)
    values.set_editor_property("r", True)
    values.set_editor_property("g", False)
    link(sample, values, "Input")
    roughness = node(unreal.MaterialExpressionComponentMask, -245, 80)
    roughness.set_editor_property("r", False)
    roughness.set_editor_property("g", True)
    link(sample, roughness, "Input")
    color = node(unreal.MaterialExpressionConstant3Vector, -245, -275)
    color.set_editor_property("constant", unreal.LinearColor(*tint, 1.0))
    multiply = node(unreal.MaterialExpressionMultiply, 0, -160)
    link(color, multiply, "A")
    link(values, multiply, "B")
    metal = node(unreal.MaterialExpressionConstant, 0, 220)
    metal.set_editor_property("r", metallic)
    output(multiply, unreal.MaterialProperty.MP_BASE_COLOR)
    output(roughness, unreal.MaterialProperty.MP_ROUGHNESS)
    output(metal, unreal.MaterialProperty.MP_METALLIC)
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError(f"Could not save {name}.")
    unreal.log(f"Updated arena surface material {name}.")


if __name__ == "__main__":
    stone = import_surface("T_ArcaneStone_Surface")
    iron = import_surface("T_ArcaneIron_Surface")
    texture_material("M_ArcaneBasalt", stone, (0.12, 0.132, 0.16), 0.0)
    texture_material("M_ArcaneWeathered", stone, (0.066, 0.075, 0.085), 0.0)
    texture_material("M_ArcaneTrim", stone, (0.20, 0.158, 0.119), 0.0)
    texture_material("M_ArcaneIron", iron, (0.19, 0.13, 0.082), 0.62)
