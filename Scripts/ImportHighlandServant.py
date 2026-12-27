"""Import only the rigid-jointed viewer servant, reusing the original grave materials."""
from pathlib import Path
import unreal


SOURCE = Path(__file__).resolve().parents[1] / "Assets/GraveServant/Articulated"
DEST = "/Game/WarlockStory/Dev/Highland/Servant"
SURFACES = "/Game/WarlockStory/Dev/Dungeon/Studies"


def main():
    names = ["Torso"] + [part+side for side in "AB" for part in ("Arm","Thigh","Shin","Foot")]
    for part in names:
        name = "SM_Walker"+part
        task = unreal.AssetImportTask()
        task.filename = str(SOURCE / (name+".fbx"))
        task.destination_path = DEST
        task.destination_name = name
        task.automated = task.replace_existing = True
        opts = unreal.FbxImportUI()
        opts.import_as_skeletal = opts.import_materials = opts.import_textures = False
        opts.static_mesh_import_data.auto_generate_collision = False
        task.options = opts
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        mesh = unreal.load_asset(f"{DEST}/{name}")
        if not mesh:
            raise RuntimeError(f"Missing {name}")
        for i, slot in enumerate(mesh.get_editor_property("static_materials")):
            key = str(slot.get_editor_property("material_slot_name"))
            mat = unreal.load_asset(f"{SURFACES}/M_{key}")
            if not mat or not key.startswith("Grave"):
                raise RuntimeError(f"{name} needs original material {key}")
            mesh.set_material(i, mat)
        if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
            raise RuntimeError(name)
        unreal.log(f"Imported {name} with half extents {mesh.get_bounds().box_extent}")


if __name__ == "__main__":
    main()
