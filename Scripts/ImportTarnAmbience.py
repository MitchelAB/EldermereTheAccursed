"""Import the two locally synthesized Tarn layers as continuous loops."""
from pathlib import Path
import unreal

for layer in ("Wind", "Water"):
    name = "A_Tarn" + layer
    task = unreal.AssetImportTask()
    task.filename = str(Path(__file__).resolve().parents[1] / "Assets" / "TarnAmbience" / (name + ".wav"))
    task.automated = True
    task.destination_path = "/Game/WarlockStory/Dev/Effects/Audio"
    task.replace_existing = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    cue = unreal.load_asset(f"{task.destination_path}/{name}")
    if not cue:
        raise RuntimeError(name)
    cue.set_editor_property("looping", True)
    if not unreal.EditorAssetLibrary.save_loaded_asset(cue):
        raise RuntimeError(name)
    unreal.log(f"Saved loop {name}")
