"""Import the original dungeon servant without altering the practice arena."""
from pathlib import Path
import unreal

DEST = "/Game/WarlockStory/Dev/Dungeon/Studies"
SOURCE = Path(__file__).resolve().parents[1] / "Assets" / "GraveServant"
GRAPH = unreal.MaterialEditingLibrary
PROP = unreal.MaterialProperty
SURFACES = {
    "GraveCloth": ((0.034, 0.041, 0.053), 0.88, 0.0),
    "GraveSash": ((0.12, 0.014, 0.018), 0.85, 0.0),
    "GraveLeather": ((0.067, 0.03, 0.017), 0.64, 0.0),
    "GraveIron": ((0.161, 0.175, 0.187), 0.43, 0.72),
    "GraveBrass": ((0.4, 0.21, 0.073), 0.39, 0.74),
    "GraveBone": ((0.54, 0.409, 0.261), 0.67, 0.0),
    "GraveShadow": ((0.003, 0.002, 0.002), 0.88, 0.0),
    "GraveEyes": ((2.8, 0.032, 0.009), 0.38, 0.0),
}


def surface(key):
    name = "M_" + key
    path = f"{DEST}/{name}"
    material = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else (
        unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew()))
    GRAPH.delete_all_material_expressions(material)
    material.set_editor_property("two_sided", key in ("GraveCloth", "GraveSash"))
    rgb, rough, metal = SURFACES[key]
    color = GRAPH.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -390, 0)
    color.set_editor_property("constant", unreal.LinearColor(*rgb, 1.0))
    if not GRAPH.connect_material_property(color, "", PROP.MP_EMISSIVE_COLOR if key == "GraveEyes" else PROP.MP_BASE_COLOR):
        raise RuntimeError(name)
    for y, value, field in ((180, rough, PROP.MP_ROUGHNESS), (300, metal, PROP.MP_METALLIC)):
        scalar = GRAPH.create_material_expression(material, unreal.MaterialExpressionConstant, -390, y)
        scalar.set_editor_property("r", value)
        if not GRAPH.connect_material_property(scalar, "", field):
            raise RuntimeError(name)
    # The first rendered load compiles the saved graph, including in offscreen checks.
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError(name)
    return material


def main():
    name = "SM_GraveServant"
    task = unreal.AssetImportTask()
    task.filename = str(SOURCE / f"{name}.fbx")
    task.destination_name = name
    task.destination_path = DEST
    task.automated = True
    task.replace_existing = True
    opts = unreal.FbxImportUI()
    opts.import_as_skeletal = False
    opts.import_materials = False
    opts.import_textures = False
    opts.static_mesh_import_data.auto_generate_collision = False
    task.options = opts
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.load_asset(f"{DEST}/{name}")
    keys = [str(slot.get_editor_property("material_slot_name")) for slot in mesh.get_editor_property("static_materials")]
    if set(keys) != set(SURFACES):
        raise RuntimeError(str(keys))
    for i, key in enumerate(keys):
        mesh.set_material(i, surface(key))
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
        raise RuntimeError(name)
    unreal.log(f"Servant imported with {keys}, half extents {mesh.get_bounds().box_extent}")


if __name__ == "__main__":
    main()
