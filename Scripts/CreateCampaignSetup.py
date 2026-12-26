"""Create a neutral campaign setup and staging level."""

import unreal

MAP = "/Game/WarlockStory/Maps/L_CampaignSetup"


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        return
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.new_level(MAP):
        raise RuntimeError(f"Could not create {MAP}.")
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.WarlockStoryCampaignGameMode.static_class())

    def place(kind, label, x, y, z):
        actor = actors.spawn_actor_from_class(kind, unreal.Vector(x, y, z), unreal.Rotator())
        if not actor:
            raise RuntimeError(f"Could not create {label}.")
        actor.set_actor_label(label)
        return actor

    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    floor = place(unreal.StaticMeshActor, "Neutral staging floor", 0, 0, -20)
    floor.static_mesh_component.set_static_mesh(cube)
    floor.static_mesh_component.set_collision_profile_name("BlockAll")
    floor.set_actor_scale3d(unreal.Vector(20, 20, 0.4))
    place(unreal.PlayerStart, "Campaign setup start", -420, 0, 110)
    sunlight = place(unreal.DirectionalLight, "Staging key light", 0, 0, 1000)
    sunlight.set_actor_rotation(unreal.Rotator(pitch=-48, yaw=-25), False)
    place(unreal.SkyLight, "Staging fill", 0, 0, 400)
    if not levels.save_current_level():
        raise RuntimeError(f"Could not save {MAP}.")


if __name__ == "__main__":
    main()
