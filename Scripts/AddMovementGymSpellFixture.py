"""Create the non-canon spell assets and add their dummy to the existing test map."""

import unreal


def ensure_spell(name, display_name, cost, cooldown, distance, damage, color, area_radius=None):
    folder = "/Game/WarlockStory/Dev"
    asset_path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        return

    spell_class = unreal.WarlockStorySpellDefinition
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", spell_class)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, spell_class, factory)
    if not asset:
        raise RuntimeError(f"Could not create {asset_path}.")
    asset.set_editor_property("display_name", unreal.Text(display_name))
    asset.set_editor_property("mana_cost", cost)
    asset.set_editor_property("cooldown_seconds", cooldown)
    asset.set_editor_property("range", distance)
    asset.set_editor_property("damage", damage)
    asset.set_editor_property("tracer_color", color)
    if area_radius is not None:
        asset.set_editor_property("targeting", unreal.WarlockStorySpellTargeting.IMPACT_AREA)
        asset.set_editor_property("area_radius", area_radius)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError(f"Could not save {asset_path}.")


def add_spell_fixture():
    map_path = "/Game/WarlockStory/Maps/L_MovementGym"
    if not unreal.EditorAssetLibrary.does_asset_exist(map_path):
        raise RuntimeError("Create L_MovementGym before adding the spell fixture.")

    ensure_spell("DA_FixtureBolt", "Fixture Bolt", 30.0, 1.2, 1800.0, 35.0,
                 unreal.Color(r=0, g=255, b=255, a=255))
    ensure_spell("DA_FixtureLance", "Fixture Lance", 20.0, 0.75, 2400.0, 20.0,
                 unreal.Color(r=255, g=170, b=55, a=255))
    ensure_spell("DA_FixtureSpark", "Fixture Spark", 10.0, 0.9, 1800.0, 12.0,
                 unreal.Color(r=130, g=255, b=130, a=255))
    ensure_spell("DA_FixturePulse", "Fixture Pulse", 10.0, 1.5, 1800.0, 18.0,
                 unreal.Color(r=193, g=145, b=255, a=255))
    ensure_spell("DA_FixtureBurst", "Fixture Burst", 25.0, 1.8, 1800.0, 24.0,
                 unreal.Color(r=255, g=115, b=170, a=255), area_radius=325.0)

    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.load_level(map_path):
        raise RuntimeError(f"Could not load {map_path}.")

    existing = actors.get_all_level_actors()
    changed = False
    targets = (
        ("SpellTargetFixture", "Non-Canon Spell Target Fixture", (1050.0, 960.0, 85.0)),
        ("BurstNearLeft", "Burst Fixture Left", (-135.0, 950.0, 85.0)),
        ("BurstNearRight", "Burst Fixture Right", (135.0, 950.0, 85.0)),
        ("BurstBehindCover", "Burst Fixture Behind Cover", (0.0, 1180.0, 85.0)),
        ("BurstOutsideRadius", "Burst Fixture Outside Radius", (475.0, 1050.0, 85.0)),
    )
    for tag, label, position in targets:
        if any(actor.actor_has_tag(tag) for actor in existing):
            continue
        target = actors.spawn_actor_from_class(
            unreal.WarlockStoryTargetDummy, unreal.Vector(*position),
            unreal.Rotator(yaw=-135.0),
        )
        if not target:
            raise RuntimeError(f"Could not spawn {label}.")
        target.set_actor_label(label)
        target.set_editor_property("tags", [unreal.Name(tag)])
        changed = True

    cover_tag = "BurstFixtureCover"
    if not any(actor.actor_has_tag(cover_tag) for actor in existing):
        cover = actors.spawn_actor_from_class(
            unreal.StaticMeshActor, unreal.Vector(0.0, 1075.0, 90.0), unreal.Rotator()
        )
        if not cover:
            raise RuntimeError("Could not spawn the Burst fixture cover.")
        cover.set_actor_label("Burst Fixture Cover")
        cover.set_editor_property("tags", [unreal.Name(cover_tag)])
        mesh = cover.get_editor_property("static_mesh_component")
        mesh.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Cube"))
        mesh.set_collision_profile_name("BlockAll")
        cover.set_actor_scale3d(unreal.Vector(1.6, 0.35, 1.8))
        changed = True

    if changed and not levels.save_current_level():
        raise RuntimeError(f"Could not save {map_path}.")

    unreal.log(f"All spell and targeting fixtures are ready for {map_path}.")


if __name__ == "__main__":
    add_spell_fixture()
