"""Import the four original practice meshes and fit the existing arena dummies."""

from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from CreateArcaneTestingGrounds import KIT, MAP, make_material

SOURCE = Path(__file__).resolve().parents[1] / "Assets" / "ArcanePrototype" / "FBX"
MODELS = ("StrawTarget", "ArmoredTarget", "UndeadServant", "BloodConstruct")


def import_model(name, materials):
    name = f"SM_Arcane{name}"
    path = f"{KIT}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    file = SOURCE / f"{name}.fbx"
    if not file.is_file():
        raise RuntimeError(f"Missing Blender export {file}.")
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(file))
    task.set_editor_property("destination_path", KIT)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    options = unreal.FbxImportUI()
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.get_editor_property("static_mesh_import_data").set_editor_property(
        "auto_generate_collision", name.endswith("Target")
    )
    task.set_editor_property("options", options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.load_asset(path)
    if not mesh:
        raise RuntimeError(f"Could not import {path}.")
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        key = str(slot.get_editor_property("material_slot_name")).lower()
        mesh.set_material(index, materials.get(key, materials["iron"]))
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
        raise RuntimeError(f"Could not save {path}.")
    unreal.log(f"Imported {name}, world half-extents {mesh.get_bounds().box_extent}.")
    return mesh


if __name__ == "__main__":
    materials = {
        "iron": unreal.load_asset(f"{KIT}/M_ArcaneIron"),
        "practicetimber": make_material("M_PracticeTimber", (0.16, 0.068, 0.028)),
        "practicecanvas": make_material("M_PracticeCanvas", (0.41, 0.28, 0.13)),
        "practicebone": make_material("M_PracticeBone", (0.54, 0.47, 0.32)),
        "practiceblood": make_material("M_PracticeBlood", (0.55, 0.016, 0.03)),
        "practiceobsidian": make_material("M_PracticeObsidian", (0.09, 0.018, 0.027)),
    }
    models = {name: import_model(name, materials) for name in MODELS}
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.load_level(MAP):
        raise RuntimeError(f"Could not load {MAP}.")
    assignments = {
        "Stationary courtyard target": ("StrawTarget", -90.0),
        "Moving courtyard target": ("StrawTarget", -90.0),
        "Summon and ultimate practice target": ("ArmoredTarget", 180.0),
        "Dungeon target": ("ArmoredTarget", 0.0),
    }
    changed = False
    placed_actors = actors.get_all_level_actors()
    for actor in placed_actors:
        if isinstance(actor, unreal.NavMeshBoundsVolume):
            unreal.log(f"Arena navigation bounds: {actor.get_actor_bounds(False)}")
    found = set()
    for actor in placed_actors:
        if isinstance(actor, unreal.WarlockStoryTargetDummy) and actor.get_actor_label() in assignments:
            found.add(actor.get_actor_label())
            name, yaw = assignments[actor.get_actor_label()]
            body = actor.get_component_by_class(unreal.StaticMeshComponent)
            if body.get_editor_property("static_mesh") != models[name]:
                body.set_static_mesh(models[name])
                actor.set_actor_rotation(unreal.Rotator(yaw=yaw), False)
                changed = True
    if found != assignments.keys():
        raise RuntimeError(f"Missing arena targets: {assignments.keys() - found}.")
    # Headless map saves can leave an empty generated cache. Preserve the authored volume.
    recast = [actor for actor in placed_actors if isinstance(actor, unreal.RecastNavMesh)]
    if recast:
        if len(recast) != 1 or recast[0].get_name() != "RecastNavMesh-Default":
            raise RuntimeError("Preserve custom navmeshes for inspection.")
        if not actors.destroy_actor(recast[0]):
            raise RuntimeError("Could not clear the generated navigation cache.")
        changed = True
    if changed and not levels.save_current_level():
        raise RuntimeError("Could not save the target replacements.")
    unreal.log("Arena practice models imported and target variants applied.")
