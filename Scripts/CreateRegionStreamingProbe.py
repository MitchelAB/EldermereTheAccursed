"""Create a non-canon source map for an isolated World Partition streaming probe."""

import unreal


MAP = "/Game/WarlockStory/Dev/Streaming/L_RegionStreamingProbe"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"


def create_probe():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        unreal.log(f"{MAP} already exists.")
        return
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.new_level(MAP):
        raise RuntimeError(f"Could not create {MAP}.")

    def place(kind, x, y, z):
        return actors.spawn_actor_from_class(kind, unreal.Vector(x, y, z), unreal.Rotator())

    for index, center in enumerate((0, 250000)):
        marker = place(unreal.TargetPoint, center, 0, 100)
        marker.tags = [unreal.Name(f"RegionProbe{index}")]
        for ix in range(-6, 7):
            for iy in range(-6, 7):
                floor = place(unreal.StaticMeshActor, center + ix * 400, iy * 400, -25)
                floor.static_mesh_component.set_static_mesh(unreal.load_asset(f"{KIT}/SM_ArcaneFloor"))
        arch = place(unreal.StaticMeshActor, center + 450, 0, 0)
        arch.static_mesh_component.set_static_mesh(unreal.load_asset(f"{KIT}/SM_ArcaneOgive"))
    place(unreal.PlayerStart, 0, 0, 120)
    light = place(unreal.DirectionalLight, 0, 0, 1200)
    light.set_actor_rotation(unreal.Rotator(pitch=-50.0, yaw=40.0), False)
    place(unreal.SkyLight, 0, 0, 1200)
    if not levels.save_current_level():
        raise RuntimeError("Could not save the streaming probe source map.")


if __name__ == "__main__":
    create_probe()
