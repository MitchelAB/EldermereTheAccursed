"""Configure provisional corruption events and author the two staging fixtures."""

from pathlib import Path

import unreal


MAP = "/Game/WarlockStory/Maps/L_CampaignSetup"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"
RELIQUARY = "SM_StagingCorruptionReliquary"


def import_reliquary():
    path = f"{KIT}/{RELIQUARY}"
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        source = Path(__file__).resolve().parents[1] / "Assets" / "CorruptionReliquary" / f"{RELIQUARY}.fbx"
        task = unreal.AssetImportTask()
        task.filename = str(source)
        task.destination_path = KIT
        task.automated = True
        options = unreal.FbxImportUI()
        options.import_as_skeletal = False
        options.import_materials = False
        options.import_textures = False
        task.options = options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.load_asset(path)
    if not mesh or not 55.0 <= mesh.get_bounds().box_extent.z <= 65.0:
        raise RuntimeError("Corruption reliquary failed to import at the expected scale.")
    materials = {
        "Reliquary_BlackWalnut": "M_ArcaneWeathered",
        "Reliquary_BlackIron": "M_ArcaneIron",
        "Reliquary_DulledBrass": "M_ArcaneTrim",
        "Reliquary_DarkRedSeal": "M_ArcaneRune",
    }
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        name = str(slot.get_editor_property("imported_material_slot_name"))
        if name in materials:
            material = unreal.load_asset(f"{KIT}/{materials[name]}")
            if not material:
                raise RuntimeError(f"Missing reliquary material {materials[name]}.")
            mesh.set_material(index, material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
        raise RuntimeError("Could not save the staging reliquary.")
    return mesh


def main():
    for entity_id in ("UnboundVoid", "WitheredKing", "CrimsonSovereign"):
        entity = unreal.load_asset(f"/Game/WarlockStory/Entities/DA_{entity_id}")
        if not entity:
            raise RuntimeError(f"Missing entity {entity_id}.")
        events = entity.get_editor_property("corruption_event_deltas")
        for name, delta in (("PracticeExposure", 20), ("PracticeResistance", -20)):
            key = unreal.Name(name)
            if key not in events:
                events[key] = delta
        entity.set_editor_property("corruption_event_deltas", events)
        if entity.get_editor_property("full_corruption_spell_damage_multiplier") == 1.0:
            entity.set_editor_property("full_corruption_spell_damage_multiplier", 1.25)
        if not unreal.EditorAssetLibrary.save_loaded_asset(entity):
            raise RuntimeError(f"Could not save {entity_id}.")

    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.load_level(MAP):
        raise RuntimeError(f"Could not load {MAP}.")
    existing = {actor.get_actor_label() for actor in actors.get_all_level_actors()}
    fallback = unreal.load_asset(f"{KIT}/SM_ArcaneAltar")
    if not fallback:
        raise RuntimeError("Missing corruption trial fallback mesh.")
    reliquary = import_reliquary()
    updated = False
    for label, x, y, resist in (
        ("Corruption trial - exposure", -170, 295, False),
        ("Corruption trial - resistance", -385, 295, True),
    ):
        if label in existing:
            continue
        fixture = actors.spawn_actor_from_class(
            unreal.WarlockStoryCorruptionTrial, unreal.Vector(x, y, 0), unreal.Rotator()
        )
        if not fixture:
            raise RuntimeError(f"Could not place {label}.")
        fixture.set_actor_label(label)
        fixture.set_editor_property("resistance", resist)
        fixture.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(fallback if resist else reliquary)
        updated = True
    # Headless resaves can serialize a generated Recast actor with no usable tiles.
    # Keep the authored navigation bounds and let the game generate the default mesh.
    for actor in actors.get_all_level_actors():
        if isinstance(actor, unreal.RecastNavMesh) and actor.get_name() == "RecastNavMesh-Default":
            if not actors.destroy_actor(actor):
                raise RuntimeError("Could not remove the generated staging nav cache.")
            unreal.log("Removed generated staging nav cache; the authored bounds are unchanged.")
            updated = True
    if updated and not levels.save_current_level():
        raise RuntimeError("Could not save Campaign Setup.")
    unreal.log("Corruption practice events configured for all three entities and fixtures verified.")


if __name__ == "__main__":
    main()
