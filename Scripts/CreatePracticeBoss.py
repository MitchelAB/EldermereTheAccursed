"""Install the non-canon corrupted beast encounter in Campaign Setup."""

from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from CreateTutorialTrial import KIT, MAP

from RefreshCampaignPresentation import body as import_beast

DEV = "/Game/WarlockStory/Dev"
DEFINITION = "DA_PracticeCorruptedBeast"


def create_definition(mesh):
    path = f"{DEV}/{DEFINITION}"
    definition = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if not definition:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.WarlockStoryEnemyDefinition)
        definition = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            DEFINITION, DEV, unreal.WarlockStoryEnemyDefinition, factory)
    if not definition:
        raise RuntimeError("Could not create the practice beast definition.")
    for key, value in {
        "display_name": unreal.Text("Practice corrupted beast"), "body_mesh": mesh,
        "health": 110.0, "move_speed": 230.0, "aggro_range": 550.0, "leash_range": 780.0,
        "attack_range": 145.0, "attack_damage": 11.0, "attack_interval": 1.15,
    }.items():
        definition.set_editor_property(key, value)
    if not unreal.EditorAssetLibrary.save_loaded_asset(definition):
        raise RuntimeError("Could not save the practice beast definition.")
    return definition


def main():
    definition = create_definition(import_beast())
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.load_level(MAP):
        raise RuntimeError(f"Could not load {MAP}.")
    tag = unreal.Name("CampaignPracticeBoss")
    marker = next((actor for actor in actors.get_all_level_actors() if actor.actor_has_tag(tag)), None)
    if not marker:
        marker = actors.spawn_actor_from_class(unreal.WarlockStoryTutorialCheckpoint,
                                              unreal.Vector(330, -475, 0), unreal.Rotator())
        if not marker:
            raise RuntimeError("Could not place the beast encounter marker.")
        marker.set_actor_label("Practice beast encounter marker")
        marker.set_editor_property("tags", [tag])
    marker.set_editor_property("encounter_definition", definition)
    marker.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(
        unreal.load_asset(f"{KIT}/SM_ArcaneAltar"))

    for actor in actors.get_all_level_actors():
        if isinstance(actor, unreal.RecastNavMesh) and actor.get_name() == "RecastNavMesh-Default":
            if not actors.destroy_actor(actor):
                raise RuntimeError("Could not clear generated staging navigation.")
    if not levels.save_current_level():
        raise RuntimeError("Could not save the practice beast encounter.")
    unreal.log("Saved the practice beast encounter and its separate enemy definition.")


if __name__ == "__main__":
    main()
