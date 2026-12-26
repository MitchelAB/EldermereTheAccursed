"""Author the documented ultimate prototypes and starting ability fixtures."""

import unreal


FOLDER = "/Game/WarlockStory/Dev/Spellbook"


def spell(name, title, entity, school, targeting, description, mana, cooldown, **fields):
    path = f"{FOLDER}/DA_{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.WarlockStorySpellDefinition)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        f"DA_{name}", FOLDER, unreal.WarlockStorySpellDefinition, factory
    )
    if not asset:
        raise RuntimeError(f"Could not create {path}.")
    color = {
        unreal.WarlockStoryMagicSchool.VOID: (151, 75, 231),
        unreal.WarlockStoryMagicSchool.NECROMANCY: (115, 214, 157),
        unreal.WarlockStoryMagicSchool.BLOOD: (230, 54, 77),
    }[school]
    for key, value in {
        "display_name": unreal.Text(title),
        "description": unreal.Text(description),
        "required_entity_id": unreal.Name(entity),
        "school": school,
        "effect_school": school,
        "practice_only": True,
        "requires_primary_affinity": True,
        "targeting": targeting,
        "mana_cost": mana,
        "cooldown_seconds": cooldown,
        "tracer_color": unreal.Color(r=color[0], g=color[1], b=color[2], a=255),
        **fields,
    }.items():
        asset.set_editor_property(key, value)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError(f"Could not save {path}.")


def build_catalogue():
    school = unreal.WarlockStoryMagicSchool
    target = unreal.WarlockStorySpellTargeting
    effect = unreal.WarlockStorySpellEffect
    minion = unreal.WarlockStoryUndeadMinion.static_class()

    spell("EventHorizon", "Event Horizon", "UnboundVoid", school.VOID, target.IMPACT_AREA,
          "Collapse a rift and pull nearby enemies inward.", 38, 10,
          ultimate_id=unreal.Name("EventHorizon"), damage=26, area_radius=415,
          effect=effect.RIFT_PULL, effect_strength=490, impact_system=unreal.Name("NS_EventHorizon"))
    spell("Nullification", "Nullification", "UnboundVoid", school.VOID, target.CASTER_AREA,
          "Suppress nearby hostile casters for five seconds.", 30, 9,
          ultimate_id=unreal.Name("Nullification"), damage=0, area_radius=500,
          effect=effect.NULLIFY, effect_duration=5, impact_system=unreal.Name("NS_Nullification"))
    spell("DevouringVoid", "Devouring Void", "UnboundVoid", school.VOID, target.SINGLE_HIT,
          "Consume a target's vitality and reclaim mana from damage dealt.", 32, 8,
          ultimate_id=unreal.Name("DevouringVoid"), damage=44, mana_from_damage=0.40)

    spell("ArmyOfTheDamned", "Army of the Damned", "WitheredKing", school.NECROMANCY, target.SUMMON,
          "Raise up to three undead on nearby clear ground.", 44, 12,
          ultimate_id=unreal.Name("ArmyOfTheDamned"), summon_class=minion, summon_count=3, summon_lifetime=30)
    spell("DeathsGrasp", "Death's Grasp", "WitheredKing", school.NECROMANCY, target.IMPACT_AREA,
          "Skeletal hands pin exposed enemies for four seconds.", 32, 9,
          ultimate_id=unreal.Name("DeathsGrasp"), damage=0, area_radius=345,
          effect=effect.ROOT, effect_duration=4, impact_system=unreal.Name("NS_DeathsGrasp"))
    spell("WitheredIncarnation", "Withered Incarnation", "WitheredKing", school.NECROMANCY, target.SELF,
          "Embody the Withered King and empower Necromancy briefly.", 36, 14,
          ultimate_id=unreal.Name("WitheredIncarnation"), damage=0, effect=effect.EMPOWER,
          effect_duration=9, effect_strength=1.45, impact_system=unreal.Name("NS_WitheredAura"))

    spell("BloodDominion", "Blood Dominion", "CrimsonSovereign", school.BLOOD, target.CASTER_AREA,
          "Drain the vitality of nearby exposed enemies.", 42, 10,
          ultimate_id=unreal.Name("BloodDominion"), damage=30, area_radius=410, health_from_damage=0.45,
          impact_system=unreal.Name("NS_BloodDominion"))
    spell("CrimsonLegion", "Crimson Legion", "CrimsonSovereign", school.BLOOD, target.SUMMON,
          "Call up to three temporary Blood constructs.", 44, 12,
          ultimate_id=unreal.Name("CrimsonLegion"), summon_class=minion, summon_count=3, summon_lifetime=30,
          blood_construct=True)
    spell("SovereignAscension", "Sovereign Ascension", "CrimsonSovereign", school.BLOOD, target.SELF,
          "Embody the Crimson Sovereign and empower Blood magic briefly.", 36, 14,
          ultimate_id=unreal.Name("SovereignAscension"), damage=0, effect=effect.EMPOWER,
          effect_duration=9, effect_strength=1.45, impact_system=unreal.Name("NS_SovereignAura"))

    spell("VoidProjectile", "Fixture Void Projectile", "UnboundVoid", school.VOID, target.SINGLE_HIT,
          "Project a focused burst of Void energy.", 14, 0.9, damage=23)
    spell("BloodProjectile", "Fixture Blood Projectile", "CrimsonSovereign", school.BLOOD, target.SINGLE_HIT,
          "Launch a focused Blood strike.", 14, 0.9, damage=22)
    spell("BloodSiphon", "Fixture Blood Siphon", "CrimsonSovereign", school.BLOOD, target.SINGLE_HIT,
          "Restore vitality from actual damage dealt.", 18, 1.5, damage=26, health_from_damage=0.35)
    spell("SoulRend", "Fixture Necromantic Bolt", "WitheredKing", school.NECROMANCY, target.SINGLE_HIT,
          "Strike an enemy with focused Necromancy.", 14, 0.9, damage=22)
    unreal.log("Saved arena spellbook with nine ultimates and four starting ability fixtures.")


if __name__ == "__main__":
    build_catalogue()
