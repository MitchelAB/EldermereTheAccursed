"""Update presentation only. Preserve existing encounter balance and references."""
from pathlib import Path
import sys
import unreal
sys.path.insert(0, str(Path(__file__).resolve().parent))
import DungeonLook
from CreateCampaignSetup import MAP


def body():
    mesh = DungeonLook.study("BeastRevision", "SM_BeastRevision")
    materials = {"GraveHide": "M_GraveLeather", "GraveShadow": "M_GraveShadow",
                 "GraveBone": "M_GraveBone", "GraveEyes": "M_GraveEyes"}
    slots = [str(slot.get_editor_property("imported_material_slot_name")) for slot in mesh.get_editor_property("static_materials")]
    if set(slots) != set(materials) or not 90 < mesh.get_bounds().box_extent.z < 97:
        raise RuntimeError(f"Unexpected beast import {slots} {mesh.get_bounds()}")
    for i, name in enumerate(slots):
        mat = unreal.load_asset(f"{DungeonLook.DEST}/{materials[name]}")
        if not mat:
            raise RuntimeError(name)
        mesh.set_material(i, mat)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
        raise RuntimeError("Beast save failed")
    return mesh


if __name__ == "__main__":
    definition = unreal.load_asset("/Game/WarlockStory/Dev/DA_PracticeCorruptedBeast")
    definition.set_editor_property("body_mesh", body())
    if not unreal.EditorAssetLibrary.save_loaded_asset(definition):
        raise RuntimeError("Encounter update failed")
    unreal.log(f"Beast display updated {definition.get_editor_property('body_mesh')}")
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not levels.load_level(MAP):
        raise RuntimeError(MAP)
    lights = [a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
              if a.get_actor_label() in ("Staging key light", "Staging fill")]
    if len(lights) != 2:
        raise RuntimeError("Staging lights missing")
    for actor in lights:
        actor.get_component_by_class(unreal.LightComponentBase).set_mobility(unreal.ComponentMobility.MOVABLE)
    if not levels.save_current_level():
        raise RuntimeError("Staging light update failed")
