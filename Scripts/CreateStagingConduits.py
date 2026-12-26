"""Author the optional practice conduits and place staging acquisitions."""

from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from CreateArenaSpellbook import FOLDER as SPELLBOOK, spell

MAP = "/Game/WarlockStory/Maps/L_CampaignSetup"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"
CONDUITS = "/Game/WarlockStory/Dev/Conduits"
MESH_NAME = "SM_StagingHandConduit"
SOURCE = Path(__file__).resolve().parents[1] / "Assets" / "StagingConduit" / f"{MESH_NAME}.fbx"


def import_mesh():
    path = f"{KIT}/{MESH_NAME}"
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.filename = str(SOURCE)
        task.destination_path = KIT
        task.automated = True
        options = unreal.FbxImportUI()
        options.import_as_skeletal = False
        options.import_materials = False
        options.import_textures = False
        task.options = options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.load_asset(path)
    if not mesh:
        raise RuntimeError("Could not import the staging hand conduit.")
    extent = mesh.get_bounds().box_extent
    if not 15.0 < max(extent.x, extent.y, extent.z) < 20.0:
        raise RuntimeError(f"Unexpected hand conduit size: {extent}")
    materials = {
        "HandConduit_BlackAsh": "M_ArcaneWeathered",
        "HandConduit_Cord": "M_PracticeCanvas",
        "HandConduit_AgedBrass": "M_ArcaneTrim",
        "HandConduit_SmokedChalcedony": "M_ArcaneRune",
    }
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        name = str(slot.get_editor_property("imported_material_slot_name"))
        if name in materials:
            material = unreal.load_asset(f"{KIT}/{materials[name]}")
            if material:
                mesh.set_material(index, material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
        raise RuntimeError("Could not save the staging hand conduit.")
    return mesh


def author_definition(identifier, title, rune, entity, school, spell_id, spell_title, description, mesh):
    spell(spell_id, spell_title, entity, school, unreal.WarlockStorySpellTargeting.SINGLE_HIT,
          description, 16, 1.25, damage=27, equipment_only=True)
    spell_asset = unreal.load_asset(f"{SPELLBOOK}/DA_{spell_id}")
    if not spell_asset:
        raise RuntimeError(f"Missing conduit spell {spell_id}.")
    path = f"{CONDUITS}/DA_{identifier}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.WarlockStoryConduitDefinition)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        f"DA_{identifier}", CONDUITS, unreal.WarlockStoryConduitDefinition, factory)
    if not asset:
        raise RuntimeError(f"Could not create {identifier}.")
    for key, value in {
        "definition_id": unreal.Name(identifier),
        "display_name": unreal.Text(title),
        "rune_description": unreal.Text(rune),
        "granted_spell": spell_asset,
        "display_mesh": mesh,
    }.items():
        asset.set_editor_property(key, value)
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError(f"Could not save {identifier}.")
    return asset


def main():
    mesh = import_mesh()
    schools = unreal.WarlockStoryMagicSchool
    void = author_definition("PracticeVoidConduit", "Practice Void Conduit", "Permanent practice rune · Void Needle",
                             "UnboundVoid", schools.VOID, "PracticeVoidNeedle", "Fixture Void Needle",
                             "Cast a narrow, focused Void strike through the conduit.", mesh)
    blood = author_definition("PracticeBloodConduit", "Practice Blood Conduit", "Permanent practice rune · Blood Needle",
                              "CrimsonSovereign", schools.BLOOD, "PracticeBloodNeedle", "Fixture Blood Needle",
                              "Cast a focused Blood strike through the conduit.", mesh)
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.load_level(MAP):
        raise RuntimeError(f"Could not load {MAP}.")
    placed = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}
    for name, definition, y in (("Staging Void conduit", void, -175), ("Staging Blood conduit", blood, 175)):
        if name in placed:
            continue
        pickup = actors.spawn_actor_from_class(unreal.WarlockStoryConduitPickup, unreal.Vector(-180, y, 102), unreal.Rotator())
        if not pickup:
            raise RuntimeError(f"Could not place {name}.")
        pickup.set_actor_label(name)
        pickup.set_editor_property("definition", definition)
        pickup.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(mesh)
    for actor in actors.get_all_level_actors():
        if isinstance(actor, unreal.RecastNavMesh) and actor.get_name() == "RecastNavMesh-Default":
            if not actors.destroy_actor(actor):
                raise RuntimeError("Could not remove the staging nav cache before saving.")
    if not levels.save_current_level():
        raise RuntimeError("Could not save the staging conduits.")
    unreal.log("Authored and placed two staging conduits and their permanent practice rune grants.")


if __name__ == "__main__":
    main()
