"""Create a neutral campaign setup and staging level."""

from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from CreateIntroCampaignSpells import assign_staging_kits

MAP = "/Game/WarlockStory/Maps/L_CampaignSetup"
DEV = "/Game/WarlockStory/Dev"
ARCANE_KIT = f"{DEV}/ArcaneKit"


def main():
    assign_staging_kits()
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    existed = unreal.EditorAssetLibrary.does_asset_exist(MAP)
    if not (levels.load_level(MAP) if existed else levels.new_level(MAP)):
        raise RuntimeError(f"Could not open {MAP}.")
    existing = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}

    def place(kind, label, x, y, z):
        if label in existing:
            return existing[label]
        actor = actors.spawn_actor_from_class(kind, unreal.Vector(x, y, z), unreal.Rotator())
        if not actor:
            raise RuntimeError(f"Could not create {label}.")
        actor.set_actor_label(label)
        return actor

    if not existed:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        world.get_world_settings().set_editor_property("default_game_mode", unreal.WarlockStoryCampaignGameMode.static_class())
        cube = unreal.load_asset("/Engine/BasicShapes/Cube")
        floor = place(unreal.StaticMeshActor, "Neutral staging floor", 0, 0, -20)
        floor.static_mesh_component.set_static_mesh(cube)
        floor.static_mesh_component.set_collision_profile_name("BlockAll")
        floor.set_actor_scale3d(unreal.Vector(20, 20, 0.4))
        place(unreal.PlayerStart, "Campaign setup start", -420, 0, 110)
        sunlight = place(unreal.DirectionalLight, "Staging key light", 0, 0, 1000)
        sunlight.set_actor_rotation(unreal.Rotator(pitch=-48, yaw=-25), False)
        place(unreal.SkyLight, "Staging fill", 0, 0, 400)

    place(unreal.WarlockStoryTargetDummy, "Staging target", 155, 0, 92)
    station = place(unreal.WarlockStoryResourceStation, "Staging refill", -290, -170, 72)
    station.set_editor_property("mode", unreal.WarlockStoryResourceStationMode.REFILL)
    stone = place(unreal.WarlockStoryArcanePhysicsProp, "Staging Gravity stone", -40, 205, 72)
    stone.static_mesh_component.set_static_mesh(unreal.load_asset(f"{ARCANE_KIT}/SM_ArcaneDebris"))
    stone.static_mesh_component.set_collision_profile_name("PhysicsActor")
    stone.static_mesh_component.set_simulate_physics(True)
    nav = place(unreal.NavMeshBoundsVolume, "Staging summon navigation", 0, 0, 190)
    _, extent = nav.get_actor_bounds(False)
    if min(extent.x, extent.y, extent.z) <= 0:
        raise RuntimeError("Staging navigation bounds have no brush.")
    scale = nav.get_actor_scale3d()
    nav.set_actor_scale3d(unreal.Vector(
        scale.x * 850.0 / extent.x, scale.y * 850.0 / extent.y, scale.z * 230.0 / extent.z))

    for actor in actors.get_all_level_actors():
        if actor.get_actor_label() in ("Staging key light", "Staging fill"):
            actor.get_component_by_class(unreal.LightComponentBase).set_mobility(unreal.ComponentMobility.MOVABLE)

    if not levels.save_current_level():
        raise RuntimeError(f"Could not save {MAP}.")


if __name__ == "__main__":
    main()
