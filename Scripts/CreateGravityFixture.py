"""Create the non-canon Gravity practice spell data asset."""

import unreal


FOLDER = "/Game/WarlockStory/Dev"
NAME = "DA_FixtureGravity"


def create_fixture():
    path = f"{FOLDER}/{NAME}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        asset = unreal.load_asset(path)
    else:
        spell_class = unreal.WarlockStorySpellDefinition
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", spell_class)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, spell_class, factory)
    if not asset:
        raise RuntimeError(f"Could not create {path}.")
    asset.set_editor_property("display_name", unreal.Text("Fixture Gravity"))
    asset.set_editor_property("school", unreal.WarlockStoryMagicSchool.GRAVITY)
    asset.set_editor_property("practice_only", True)
    asset.set_editor_property("targeting", unreal.WarlockStorySpellTargeting.PHYSICS_GRAB)
    asset.set_editor_property("mana_cost", 15.0)
    asset.set_editor_property("cooldown_seconds", 1.1)
    asset.set_editor_property("range", 1600.0)
    asset.set_editor_property("hold_distance", 185.0)
    asset.set_editor_property("throw_speed", 850.0)
    asset.set_editor_property("tracer_color", unreal.Color(r=157, g=205, b=255, a=255))
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError(f"Could not save {path}.")
    unreal.log(f"Gravity practice spell saved: {path}")


if __name__ == "__main__":
    create_fixture()
