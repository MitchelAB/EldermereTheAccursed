"""Add the resource test stations to the existing movement map."""

import unreal


def add_resource_stations():
    map_path = "/Game/WarlockStory/Maps/L_MovementGym"
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    station_class = unreal.load_class(None, "/Script/WarlockStory.WarlockStoryResourceStation")
    if not station_class or not unreal.EditorAssetLibrary.does_asset_exist(map_path):
        raise RuntimeError("Build WarlockStory and create L_MovementGym before adding stations.")
    if not levels.load_level(map_path):
        raise RuntimeError(f"Could not load {map_path}.")

    fixtures = (
        ("ResourceDrain", "Resource Drain Station", -340.0, unreal.WarlockStoryResourceStationMode.DRAIN),
        ("ResourceRefill", "Resource Refill Station", 340.0, unreal.WarlockStoryResourceStationMode.REFILL),
    )
    existing_tags = {
        str(tag)
        for actor in actors.get_all_level_actors()
        for tag in actor.get_editor_property("tags")
    }

    added = False
    for tag, label, y, mode in fixtures:
        if tag in existing_tags:
            continue
        station = actors.spawn_actor_from_class(station_class, unreal.Vector(520.0, y, 72.0))
        if not station:
            raise RuntimeError(f"Could not spawn {label}.")
        station.set_editor_property("tags", [unreal.Name(tag)])
        station.set_editor_property("mode", mode)
        station.set_actor_label(label)
        added = True

    if added and not levels.save_current_level():
        raise RuntimeError(f"Could not save {map_path}.")
    unreal.log(f"Resource test stations are present in {map_path}.")


if __name__ == "__main__":
    add_resource_stations()
