"""Add the non-canon enemy and resistance data to the existing development map."""

import unreal


def add_enemy():
    map_path = "/Game/WarlockStory/Maps/L_MovementGym"
    folder = "/Game/WarlockStory/Dev"
    name = "DA_TestEnemy"
    pulse = unreal.load_asset(f"{folder}/DA_FixturePulse")
    if not pulse or not unreal.EditorAssetLibrary.does_asset_exist(map_path):
        raise RuntimeError("Create L_MovementGym and its spell fixtures before adding the enemy.")

    damage_type = unreal.WarlockStoryFixturePulseDamageType.static_class()
    if not pulse.get_editor_property("damage_type"):
        pulse.set_editor_property("damage_type", damage_type)
        if not unreal.EditorAssetLibrary.save_loaded_asset(pulse):
            raise RuntimeError("Could not save Fixture Pulse damage type.")

    if not unreal.EditorAssetLibrary.does_asset_exist(f"{folder}/{name}"):
        definition_class = unreal.WarlockStoryEnemyDefinition
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", definition_class)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, definition_class, factory)
        if not asset:
            raise RuntimeError("Could not create the enemy definition.")
        asset.set_editor_property("damage_resistances", {damage_type: 0.5})
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
            raise RuntimeError("Could not save the enemy definition.")

    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.load_level(map_path):
        raise RuntimeError(f"Could not load {map_path}.")

    tag = "TestEnemyFixture"
    if not any(actor.actor_has_tag(tag) for actor in actors.get_all_level_actors()):
        enemy = actors.spawn_actor_from_class(
            unreal.WarlockStoryTestEnemy, unreal.Vector(-720.0, -850.0, 92.0),
            unreal.Rotator(yaw=50.0),
        )
        if not enemy:
            raise RuntimeError("Could not spawn the test enemy.")
        enemy.set_actor_label("Non-Canon Test Enemy")
        enemy.set_editor_property("tags", [unreal.Name(tag)])
        if not levels.save_current_level():
            raise RuntimeError(f"Could not save {map_path}.")

    unreal.log("Test enemy and Fixture Pulse resistance are ready on L_MovementGym.")


if __name__ == "__main__":
    add_enemy()
