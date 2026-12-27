"""Build the six introductory rehearsal spells and assign their ordered entity kits."""

import unreal


FOLDER = "/Game/WarlockStory/Campaign/Spells"
KITS = {
    "UnboundVoid": ("VoidBolt", "GravitationalPull", "SoulStrike"),
    "WitheredKing": ("ShadowLash", "RaiseTheDead", "SoulStrike"),
    "CrimsonSovereign": ("BloodLance", "SoulStrike"),
}


def create_spell(entry, mana, cooldown, damage, distance, rgb, targeting, **extras):
    name = f"DA_{entry.spell_id}"
    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        asset = unreal.load_asset(path)
    else:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.WarlockStorySpellDefinition)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, FOLDER, unreal.WarlockStorySpellDefinition, factory
        )
    if not isinstance(asset, unreal.WarlockStorySpellDefinition):
        raise RuntimeError(f"Could not resolve {path}.")
    entities = entry.introductory_entities
    properties = {
        "catalogue_id": entry.spell_id,
        "display_name": entry.display_name,
        "description": entry.core_behavior,
        "required_entity_id": entities[0] if len(entities) == 1 else unreal.Name("None"),
        "school": entry.school,
        "effect_school": entry.school,
        "practice_only": False,
        "requires_primary_affinity": str(entry.spell_id) in ("VoidBolt", "BloodLance", "RaiseTheDead"),
        "targeting": targeting,
        "mana_cost": mana,
        "cooldown_seconds": cooldown,
        "damage": damage,
        "range": distance,
        "tracer_color": unreal.Color(r=rgb[0], g=rgb[1], b=rgb[2], a=255),
        **extras,
    }
    if targeting == unreal.WarlockStorySpellTargeting.PROJECTILE:
        mesh = unreal.load_asset(f"/Game/WarlockStory/Dev/Spellbook/ProjectileStudies/SM_Stage6{entry.spell_id}Study")
        if not mesh:
            raise RuntimeError("Import the Stage 6 projectile studies first.")
        properties["projectile_mesh"] = mesh
    for key, value in properties.items():
        asset.set_editor_property(key, value)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError(f"Could not save {path}.")
    return asset


def assign_staging_kits():
    catalogue = unreal.load_asset(f"{FOLDER}/DA_IntroSpellCatalogue")
    if not catalogue:
        raise RuntimeError("Run CreateIntroSpellCatalogue.py first.")
    entries = {str(entry.spell_id): entry for entry in catalogue.entries}
    targeting = unreal.WarlockStorySpellTargeting
    # Rehearsal tuning only. Zero lifetime leaves destruction and dismissal in charge of expiry.
    spells = {
        "VoidBolt": create_spell(entries["VoidBolt"], 14, 0.9, 23, 1350, (143, 76, 182), targeting.PROJECTILE),
        "BloodLance": create_spell(entries["BloodLance"], 14, 0.9, 22, 1350, (186, 43, 61), targeting.PROJECTILE),
        "SoulStrike": create_spell(entries["SoulStrike"], 12, 0.8, 18, 1200, (172, 203, 238), targeting.SINGLE_HIT),
        "ShadowLash": create_spell(entries["ShadowLash"], 12, 0.8, 24, 850, (106, 66, 142), targeting.SINGLE_HIT),
        "GravitationalPull": create_spell(entries["GravitationalPull"], 14, 0.8, 0, 1200, (127, 84, 195),
                                          targeting.GRAVITATIONAL_PULL, effect_strength=850.0),
        "RaiseTheDead": create_spell(entries["RaiseTheDead"], 25, 1.0, 0, 195, (209, 191, 165), targeting.SUMMON,
                                     summon_class=unreal.WarlockStoryUndeadMinion.static_class(),
                                     charge_seconds=0.75, summon_lifetime=0.0),
    }
    for entity_id, kit in KITS.items():
        allowed = {key for key, entry in entries.items() if unreal.Name(entity_id) in entry.introductory_entities}
        if set(kit) != allowed:
            raise RuntimeError(f"Kit disagrees with the approved introduction for {entity_id}.")
        entity = unreal.load_asset(f"/Game/WarlockStory/Entities/DA_{entity_id}")
        entity.set_editor_property("staging_spells", [spells[key] for key in kit])
        if not unreal.EditorAssetLibrary.save_loaded_asset(entity):
            raise RuntimeError(f"Could not save the starter kit for {entity_id}.")
    unreal.log("Saved six campaign spell definitions and three introductory kits.")


if __name__ == "__main__":
    assign_staging_kits()
