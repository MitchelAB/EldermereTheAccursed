"""Import the Blender portraits and attach them to the existing entity definitions."""

from pathlib import Path
import unreal


def main():
    source = Path(__file__).resolve().parents[1] / "Assets" / "CampaignEntityPreviews"
    folder = "/Game/WarlockStory/Entities/Previews"
    for binding in ("UnboundVoid", "WitheredKing", "CrimsonSovereign"):
        name = f"T_EntityPreview_{binding}"
        path = f"{folder}/{name}"
        if not unreal.EditorAssetLibrary.does_asset_exist(path):
            task = unreal.AssetImportTask()
            task.filename = str(source / f"{name}.png")
            task.destination_path = folder
            task.automated = True
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        portrait = unreal.load_asset(path)
        entity = unreal.load_asset(f"/Game/WarlockStory/Entities/DA_{binding}")
        if not portrait or not entity:
            raise RuntimeError(f"Missing asset for {binding}.")
        portrait.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        portrait.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        entity.set_editor_property("preview_portrait", portrait)
        for asset in (portrait, entity):
            if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=True):
                raise RuntimeError(f"Could not save {asset.get_path_name()}.")
        unreal.log(f"Connected {name} to {binding}.")


if __name__ == "__main__":
    main()
