"""Import only the six original one-shot demo cues."""
from pathlib import Path
import unreal

for school in ("Void", "Blood", "Gravity", "Soul", "Shadow", "Necromancy"):
    name = "A_Cast" + school
    task = unreal.AssetImportTask()
    task.filename = str(Path(__file__).resolve().parents[1] / "Assets" / "TitleAtmosphere" / (name + ".wav"))
    task.automated = True
    task.destination_path = "/Game/WarlockStory/Dev/Effects/Audio"
    task.replace_existing = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    cue = unreal.load_asset(f"{task.destination_path}/{name}")
    if not cue:
        raise RuntimeError(name)
    cue.set_editor_property("looping", False)
    if not unreal.EditorAssetLibrary.save_loaded_asset(cue):
        raise RuntimeError(name)
    unreal.log(f"Saved cue {name}")
