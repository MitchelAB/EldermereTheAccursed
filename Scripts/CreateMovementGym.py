"""Create the Phase 1 movement map once in Unreal's editor Python environment."""

import unreal

MAP = "/Game/WarlockStory/Maps/L_MovementGym"


def build_map():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        raise RuntimeError(f"{MAP} already exists. The generator preserves existing maps.")

    cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
    if not cube:
        raise RuntimeError("Could not load Unreal's basic cube.")

    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.new_level(MAP):
        raise RuntimeError(f"Could not create {MAP}.")

    def place(actor_type, label, position, rotation=None):
        actor = actors.spawn_actor_from_class(
            actor_type, unreal.Vector(*position), rotation or unreal.Rotator()
        )
        if not actor:
            raise RuntimeError(f"Could not spawn {label}.")
        actor.set_actor_label(label)
        return actor

    def box(label, position, dimensions):
        actor = place(unreal.StaticMeshActor, label, position)
        actor.static_mesh_component.set_static_mesh(cube)
        actor.static_mesh_component.set_collision_profile_name("BlockAll")
        actor.set_actor_scale3d(unreal.Vector(*(size / 100.0 for size in dimensions)))
        return actor

    box("Floor", (1400, 0, -25), (5400, 2600, 50))
    box("North Wall", (1400, 1300, 72), (5400, 50, 144))
    box("South Wall", (1400, -1300, 72), (5400, 50, 144))
    box("Start Wall", (-1300, 0, 72), (50, 2600, 144))
    box("Far Wall", (4100, 0, 72), (50, 2600, 144))

    box("Jump Barrier", (700, 650, 34), (104, 440, 68))
    box("Landing Platform", (1040, 650, 42), (220, 440, 84))

    box("Crouch Tunnel Roof", (850, -650, 153), (480, 440, 46))
    box("Crouch Tunnel Left Wall", (850, -870, 65), (480, 35, 130))
    box("Crouch Tunnel Right Wall", (850, -430, 65), (480, 35, 130))

    for index in range(3):
        height = 30 * (index + 1)
        box(
            f"Step {index + 1}",
            (1800 + index * 145, 650, height / 2),
            (145, 440, height),
        )

    place(unreal.PlayerStart, "Player Start", (0, 0, 100))
    sun = place(
        unreal.DirectionalLight,
        "Key Light",
        (0, 0, 500),
        unreal.Rotator(pitch=-48.0, yaw=-35.0),
    )
    sun.get_component_by_class(unreal.DirectionalLightComponent).set_editor_property(
        "intensity", 4.0
    )
    fill = place(unreal.SkyLight, "Ambient Fill", (0, 0, 400))
    fill.get_component_by_class(unreal.SkyLightComponent).set_editor_property(
        "real_time_capture", True
    )
    place(unreal.SkyAtmosphere, "Sky Atmosphere", (0, 0, 0))

    if not levels.save_current_level():
        raise RuntimeError(f"Could not save {MAP}.")
    unreal.log(f"Created {MAP}.")


if __name__ == "__main__":
    build_map()
