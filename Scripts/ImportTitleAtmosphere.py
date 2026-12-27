"""Author the local menu atmosphere from Blender and generated sound and sprite sheets."""
from pathlib import Path
import unreal

ART = Path(__file__).resolve().parents[1] / "Assets"
DEST = "/Game/WarlockStory/UI/CampaignSetup"


def asset(folder, filename):
    task = unreal.AssetImportTask()
    task.filename = str(ART / folder / filename)
    task.automated = True
    task.destination_path = DEST
    task.replace_existing = True
    if filename.endswith(".fbx"):
        opts = unreal.FbxImportUI()
        opts.import_as_skeletal = False
        opts.import_textures = False
        opts.import_materials = False
        opts.static_mesh_import_data.auto_generate_collision = False
        task.options = opts
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    result = unreal.load_asset(f"{DEST}/{Path(filename).stem}")
    if not result:
        raise RuntimeError(filename)
    if filename.endswith(".png"):
        result.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        result.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        result.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    elif filename.endswith(".wav"):
        result.set_editor_property("looping", True)
    else:
        for i, slot in enumerate(result.get_editor_property("static_materials")):
            key = slot.get_editor_property("material_slot_name")
            surface = unreal.load_asset(f"/Game/WarlockStory/Dev/Dungeon/Studies/M_{key}")
            if not surface:
                raise RuntimeError(str(key))
            result.set_material(i, surface)
        unreal.log(f"Title brazier bounds {result.get_bounds()}")
    if not unreal.EditorAssetLibrary.save_loaded_asset(result):
        raise RuntimeError(filename)
    unreal.log(f"Title asset saved {filename}")


for source in ("T_DawnCinder.png", "T_DawnVeil.png", "T_DawnFire.png", "A_EverlightVigil.wav"):
    asset("TitleAtmosphere", source)
asset("TitleBrazier", "SM_TitleBrazier.fbx")
