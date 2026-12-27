"""Import the original Blender portrait and framed panel."""
from pathlib import Path
import unreal

FOLDER = "/Game/WarlockStory/UI/CampaignSetup"

def main():
    for folder, asset_name in (("AccursedPortrait", "T_AccursedPortrait"), ("CampaignSetupPanelStudy", "T_SetupPanelBacking"),
                               ("TitleCrest", "T_TitleCrest")):
        filename = Path(__file__).resolve().parents[1] / "Assets" / folder / f"{asset_name}.png"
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
