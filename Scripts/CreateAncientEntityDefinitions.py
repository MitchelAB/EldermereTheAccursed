"""Author the three approved entity definitions without assigning final spells or tuning."""

import unreal


def create_entity(entity_id, name, description, primary, secondary, passive, ultimates, roles, challenge):
    folder = "/Game/WarlockStory/Entities"
    asset_name = f"DA_{entity_id}"
    path = f"{folder}/{asset_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return

    entity_class = unreal.WarlockStoryAncientEntity
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", entity_class)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(asset_name, folder, entity_class, factory)
    if not asset:
        raise RuntimeError(f"Could not create {path}.")

    asset.set_editor_property("entity_id", unreal.Name(entity_id))
    asset.set_editor_property("display_name", unreal.Text(name))
    asset.set_editor_property("description", unreal.Text(description))
    asset.set_editor_property("primary_school", primary)
    asset.set_editor_property("secondary_schools", secondary)
    asset.set_editor_property("passive_id", unreal.Name(passive))
    asset.set_editor_property("ultimate_ids", [unreal.Name(value) for value in ultimates])
    asset.set_editor_property("starting_ability_roles", [unreal.Name(value) for value in roles])
    asset.set_editor_property("tutorial_challenge_id", unreal.Name(challenge))
    asset.set_editor_property("corruption_profile_id", unreal.Name(entity_id))
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError(f"Could not save {path}.")


def configure_deaths_servant():
    asset = unreal.load_asset("/Game/WarlockStory/Entities/DA_WitheredKing")
    if not asset or str(asset.get_editor_property("passive_id")) != "DeathsServant":
        raise RuntimeError("The approved Withered King passive record is missing.")
    for property_name in ("undead_health_multiplier", "undead_damage_multiplier"):
        if asset.get_editor_property(property_name) == 1.0:
            asset.set_editor_property(property_name, 1.25)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=True):
        raise RuntimeError("Could not save the Death's Servant arena tuning.")
    unreal.log("Death's Servant prototype modifiers are ready.")


def configure_resource_passives():
    for name, passive, field, value in (
        ("UnboundVoid", "VoidHunger", "mana_on_enemy_defeat", 10.0),
        ("CrimsonSovereign", "ForbiddenVitality", "blood_health_from_damage", 0.15),
    ):
        asset = unreal.load_asset(f"/Game/WarlockStory/Entities/DA_{name}")
        if not asset or str(asset.get_editor_property("passive_id")) != passive:
            raise RuntimeError(f"Missing approved passive {passive}.")
        if asset.get_editor_property(field) == 0.0:
            asset.set_editor_property(field, value)
            if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
                raise RuntimeError(f"Could not save {passive}.")


if __name__ == "__main__":
    school = unreal.WarlockStoryMagicSchool
    create_entity(
        "UnboundVoid", "The Unbound Void", "A shapeless presence that seeks to consume existence.",
        school.VOID, [school.GRAVITY, school.SOUL], "VoidHunger",
        ["EventHorizon", "Nullification", "DevouringVoid"],
        ["VoidProjectile", "GravityManipulation"], "GravityObstacles",
    )
    create_entity(
        "WitheredKing", "The Withered King", "An ancient, decaying figure that spreads suffering and sacrifice.",
        school.NECROMANCY, [school.SHADOW, school.SOUL], "DeathsServant",
        ["ArmyOfTheDamned", "DeathsGrasp", "WitheredIncarnation"],
        ["SummonUndead", "OffensiveMagic", "VitalityManipulation"], "ReanimateToOpenPassages",
    )
    create_entity(
        "CrimsonSovereign", "The Crimson Sovereign", "An elegant, oppressive figure that seeks worship and control over vitality.",
        school.BLOOD, [school.GRAVITY, school.SOUL], "ForbiddenVitality",
        ["BloodDominion", "CrimsonLegion", "SovereignAscension"],
        ["BloodProjectile", "LifeDrain"], "BloodBridgesAndObstacles",
    )
    configure_deaths_servant()
    configure_resource_passives()
    unreal.log("All three approved ancient entity definitions are ready.")
