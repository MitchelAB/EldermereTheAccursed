"""Import the original Blender button surfaces used by Campaign Setup."""

from pathlib import Path
import unreal

SOURCE = Path(__file__).resolve().parents[1] / "Assets" / "CampaignSetupButtonStudy"
FOLDER = "/Game/WarlockStory/UI/CampaignSetup"


def make_studio_material():
    name = "M_CampaignCharacterPreview"
    if unreal.EditorAssetLibrary.does_asset_exist(f"{FOLDER}/{name}"):
        return
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    graph = unreal.MaterialEditingLibrary

    def color(rgb, x, y):
        node = graph.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, x, y)
        node.set_editor_property("constant", unreal.LinearColor(*rgb, 1.0))
        return node

    normal = graph.create_material_expression(material, unreal.MaterialExpressionPixelNormalWS, -820, 120)
    direction = color((0.80, -0.48, 0.35), -820, 245)
    dot = graph.create_material_expression(material, unreal.MaterialExpressionDotProduct, -560, 125)
    soft = graph.create_material_expression(material, unreal.MaterialExpressionSaturate, -340, 125)
    dark = color((0.036, 0.042, 0.055), -340, -190)
    light = color((0.23, 0.18, 0.145), -340, -32)
    shade = graph.create_material_expression(material, unreal.MaterialExpressionLinearInterpolate, -115, 0)
    connections = (
        (normal, dot, "A"), (direction, dot, "B"), (dot, soft, ""),
        (soft, shade, "Alpha"), (dark, shade, "A"), (light, shade, "B"),
    )
    for output, target, pin in connections:
        if not graph.connect_material_expressions(output, "", target, pin):
            raise RuntimeError(f"Could not author {name} input {pin}.")
    if not graph.connect_material_property(shade, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError(f"Could not author {name} shading.")
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError(f"Could not save {name}.")
    unreal.log("Saved the neutral Campaign Setup studio preview material.")


def main():
    make_studio_material()
    for name in ("Primary", "PrimaryHover", "Secondary", "SecondaryHover"):
        asset_name = f"T_SetupButton_{name}"
        filename = SOURCE / f"{asset_name}.png"
        if not filename.is_file():
            raise RuntimeError(f"Missing Blender render {filename}.")
        task = unreal.AssetImportTask()
        task.filename = str(filename)
        task.destination_path = FOLDER
        task.automated = True
        task.replace_existing = True
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        texture = unreal.load_asset(f"{FOLDER}/{asset_name}")
        if not texture:
            raise RuntimeError(f"Could not import {asset_name}.")
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        if not unreal.EditorAssetLibrary.save_loaded_asset(texture):
            raise RuntimeError(f"Could not save {asset_name}.")
        unreal.log(f"Imported {asset_name} with RGBA UI texture settings.")


if __name__ == "__main__":
    main()
