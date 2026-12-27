"""Create provisional arena-only Void Bolt and Blood Lance casts."""

import unreal


FOLDER = "/Game/WarlockStory/Dev/Spellbook"
CATALOGUE = "/Game/WarlockStory/Campaign/Spells/DA_IntroSpellCatalogue"


def save_projectile(entry, mana, cooldown, damage, color):
    asset_name = f"DA_{entry.spell_id}"
    path = f"{FOLDER}/{asset_name}"
    asset = unreal.EditorAssetLibrary.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if not asset:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.WarlockStorySpellDefinition)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            asset_name, FOLDER, unreal.WarlockStorySpellDefinition, factory
        )
    if not isinstance(asset, unreal.WarlockStorySpellDefinition):
        raise RuntimeError(f"Could not create or resolve {path}.")

    properties = {
        "catalogue_id": entry.spell_id,
        "display_name": entry.display_name,
        "description": unreal.Text(f"{entry.core_behavior} Arena prototype with provisional tuning."),
        "required_entity_id": entry.introductory_entities[0],
        "school": entry.school,
        "effect_school": entry.school,
        "practice_only": True,
        "requires_primary_affinity": True,
        "targeting": unreal.WarlockStorySpellTargeting.PROJECTILE,
        "mana_cost": mana,
        "cooldown_seconds": cooldown,
        "damage": damage,
        "range": 1350.0,
        "projectile_speed": 1200.0,
        "projectile_radius": 5.0,
        "tracer_color": unreal.Color(r=color[0], g=color[1], b=color[2], a=255),
    }
    for name, value in properties.items():
        asset.set_editor_property(name, value)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError(f"Could not save {path}.")


def main():
    catalogue = unreal.EditorAssetLibrary.load_asset(CATALOGUE)
    if not catalogue:
        raise RuntimeError("Run CreateIntroSpellCatalogue.py first.")
    entries = {str(entry.spell_id): entry for entry in catalogue.entries}
    save_projectile(entries["VoidBolt"], 14.0, 0.9, 23.0, (143, 76, 182))
    save_projectile(entries["BloodLance"], 14.0, 0.9, 22.0, (186, 43, 61))
    unreal.log("Saved provisional arena Void Bolt and Blood Lance. Existing staging/loadouts were preserved.")


if __name__ == "__main__":
    main()
