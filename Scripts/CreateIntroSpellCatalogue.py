"""Create the approved introductory spell catalogue without granting any casts."""

import unreal


FOLDER = "/Game/WarlockStory/Campaign/Spells"
CATALOGUE = "DA_IntroSpellCatalogue"
VOID = "UnboundVoid"
KING = "WitheredKing"
CRIMSON = "CrimsonSovereign"


def variation(entity, behavior):
    return unreal.WarlockStorySpellEntityVariation(
        entity_id=unreal.Name(entity), behavior=unreal.Text(behavior)
    )


def spell(spell_id, name, school, mode, entities, behavior, corruption, *, resource, variations=()):
    return unreal.WarlockStorySpellCatalogueEntry(
        spell_id=unreal.Name(spell_id),
        display_name=unreal.Text(name),
        school=school,
        cast_mode=mode,
        resource_policy=resource,
        introductory_entities=[unreal.Name(entity) for entity in entities],
        core_behavior=unreal.Text(behavior),
        corruption_behavior=unreal.Text(corruption),
        variations=list(variations),
    )


def main():
    school = unreal.WarlockStoryMagicSchool
    mode = unreal.WarlockStorySpellCastMode
    mana = unreal.WarlockStorySpellResourcePolicy.ACCURSED_MANA
    blood = unreal.WarlockStorySpellResourcePolicy.ACCURSED_MANA_AND_CORRUPT_HEALTH
    entries = [
        spell("SoulStrike", "Soul Strike", school.SOUL, mode.INSTANT, (VOID, KING, CRIMSON),
              "Deal spiritual damage. Particularly effective against susceptible spectral enemies.",
              "Stronger impact and fragments can strike unintended targets.",
              resource=mana, variations=(
                  variation(VOID, "Disrupts energy."),
                  variation(KING, "Applies spiritual decay."),
                  variation(CRIMSON, "Deals vitality damage."),
              )),
        spell("VoidBolt", "Void Bolt", school.VOID, mode.INSTANT, (VOID,),
              "Launch a concentrated purple-black projectile. The first offensive spell of the Unbound Void introduction.",
              "Creates a small spatial rupture on impact.", resource=mana),
        spell("GravitationalPull", "Gravitational Pull", school.GRAVITY, mode.INSTANT, (VOID,),
              "Pull enemies and objects, subject to object mass, enemy size and spell strength. Mana varies with strength and affected mass.",
              "Stronger attraction affects unintended targets.",
              resource=mana, variations=(
                  variation(VOID, "Adds spatial disruption."),
                  variation(CRIMSON, "Adds vitality damage. Acquired later."),
              )),
        spell("RaiseTheDead", "Raise the Dead", school.NECROMANCY, mode.CHARGED, (KING,),
              "Directly summon or resurrect a servant. An existing corpse yields a stronger servant. The servant remains until destroyed or dismissed.",
              "Stronger, more durable servants may disobey and strike unintended targets or their summoner.",
              resource=mana),
        spell("ShadowLash", "Shadow Lash", school.SHADOW, mode.INSTANT, (KING,),
              "Strike with a medium-range shadow tendril.",
              "Additional lashes may strike unintended characters.", resource=mana),
        spell("BloodLance", "Blood Lance", school.BLOOD, mode.INSTANT, (CRIMSON,),
              "Launch a concentrated supernatural blood projectile. The first offensive spell of the Crimson Sovereign introduction.",
              "Fragments on impact, and uncontrolled shards may strike unintended targets.",
              resource=blood),
    ]

    path = f"{FOLDER}/{CATALOGUE}"
    asset = unreal.EditorAssetLibrary.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if not asset:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.WarlockStorySpellCatalogue)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            CATALOGUE, FOLDER, unreal.WarlockStorySpellCatalogue, factory
        )
    if not isinstance(asset, unreal.WarlockStorySpellCatalogue):
        raise RuntimeError(f"Could not create or resolve the spell catalogue at {path}.")
    asset.set_editor_property("entries", entries)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError(f"Could not save {path}.")
    unreal.log(f"Saved {len(entries)} introductory design records at {path}. No runtime grants were changed.")


if __name__ == "__main__":
    main()
