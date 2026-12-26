"""Create the Withered King's non-canon arena summon spell."""

import unreal


FOLDER = "/Game/WarlockStory/Dev"
NAME = "DA_FixtureNecromancySummon"


if __name__ == "__main__":
    path = f"{FOLDER}/{NAME}"
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        spell_class = unreal.WarlockStorySpellDefinition
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", spell_class)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, spell_class, factory)
        if not asset:
            raise RuntimeError(f"Could not create {path}.")
        for field, value in (
            ("display_name", unreal.Text("Fixture Raise Undead")),
            ("school", unreal.WarlockStoryMagicSchool.NECROMANCY),
            ("effect_school", unreal.WarlockStoryMagicSchool.NECROMANCY),
            ("required_entity_id", unreal.Name("WitheredKing")),
            ("requires_primary_affinity", True),
            ("practice_only", True),
            ("targeting", unreal.WarlockStorySpellTargeting.SUMMON),
            ("summon_class", unreal.WarlockStoryUndeadMinion.static_class()),
            ("summon_lifetime", 35.0),
            ("mana_cost", 25.0),
            ("cooldown_seconds", 2.0),
            ("range", 195.0),
            ("tracer_color", unreal.Color(r=105, g=203, b=151, a=255)),
        ):
            asset.set_editor_property(field, value)
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
            raise RuntimeError(f"Could not save {path}.")
        unreal.log(f"Saved Withered King summon fixture: {path}")
