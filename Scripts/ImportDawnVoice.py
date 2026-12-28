"""Import the three selected Hearth narration cues."""
from pathlib import Path
import unreal

for index in range(3):
    name = "A_DawnVoice" + str(index)
    task = unreal.AssetImportTask()
    task.filename = str(Path(__file__).resolve().parents[1] / "Assets" / "TitleAtmosphere" / (name + ".wav"))
    task.automated = True
    task.destination_path = "/Game/WarlockStory/Campaign/Opening"
    task.replace_existing = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    cue = unreal.load_asset(f"{task.destination_path}/{name}")
    if not cue:
        raise RuntimeError(name)
    assert abs(cue.get_editor_property("duration") - 7.0) < .01, name
    cue.set_editor_property("looping", False)
    if not unreal.EditorAssetLibrary.save_loaded_asset(cue):
        raise RuntimeError(name)
    unreal.log(f"Saved cue {name} duration {cue.get_editor_property('duration')}")
