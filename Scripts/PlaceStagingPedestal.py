"""Import the Blender conduit pedestal and dress the campaign staging area."""

from pathlib import Path

import unreal

MAP = "/Game/WarlockStory/Maps/L_CampaignSetup"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"
ASSET = "SM_StagingConduitPedestal"
SOURCE = Path(__file__).resolve().parents[1] / "Assets" / "StagingPedestal" / f"{ASSET}.fbx"


def main():
    path = f"{KIT}/{ASSET}"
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
    if not mesh or not isinstance(mesh, unreal.StaticMesh):
        raise RuntimeError(f"Expected static mesh {path}.")
    extents = mesh.get_bounds().box_extent
    if not 60.0 <= extents.z <= 75.0:
        raise RuntimeError(f"Unexpected imported scale: {extents}")

    materials = {
        "Pedestal_Granite": "M_ArcaneBasalt",
        "Pedestal_Recess": "M_ArcaneWeathered",
        "Pedestal_OxidizedBronze": "M_ArcaneTrim",
        "Pedestal_SmokedQuartz": "M_ArcaneRune",
    }
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        name = str(slot.get_editor_property("imported_material_slot_name"))
        if name in materials:
            material = unreal.load_asset(f"{KIT}/{materials[name]}")
            if not material:
                raise RuntimeError(f"Missing material {materials[name]}.")
            mesh.set_material(index, material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
        raise RuntimeError("Could not save the imported pedestal mesh.")

    level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not level.load_level(MAP):
        raise RuntimeError(f"Could not load {MAP}.")
    name = "Staging conduit pedestal"
    if not any(actor.get_actor_label() == name for actor in actors.get_all_level_actors()):
        pedestal = actors.spawn_actor_from_class(
            unreal.StaticMeshActor, unreal.Vector(-35, -340, 0), unreal.Rotator())
        if not pedestal:
            raise RuntimeError("Could not place the pedestal.")
        pedestal.set_actor_label(name)
        pedestal.static_mesh_component.set_static_mesh(mesh)
        pedestal.static_mesh_component.set_collision_profile_name("NoCollision")
        if not level.save_current_level():
            raise RuntimeError("Could not save the staging level.")
    unreal.log(f"Imported and placed the staging conduit pedestal with half extents {extents}.")


if __name__ == "__main__":
    main()
