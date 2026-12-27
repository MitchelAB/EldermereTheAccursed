"""Import original projectile meshes for isolated Stage 6 arena review."""

from pathlib import Path
import unreal

SOURCE = Path(__file__).resolve().parents[1] / "Assets"
FOLDER = "/Game/WarlockStory/Dev/Spellbook/ProjectileStudies"
STUDIES = {
    "VoidBolt": {
        "length": 56.2,
        "slots": {
            "DarkCore": ((0.021, 0.007, 0.033), 0.38, False),
            "ShearSurface": ((0.10, 0.025, 0.16), 0.48, True),
            "FractureEdge": ((0.29, 0.085, 0.34), 0.45, True),
        },
    },
    "BloodLance": {
        "length": 91.6,
        "slots": {
            "DarkFluid": ((0.105, 0.008, 0.016), 0.31, False),
            "CrimsonCrest": ((0.26, 0.016, 0.027), 0.34, False),
            "GoldFilament": ((0.38, 0.16, 0.056), 0.36, True),
        },
    },
}


def get_material(name, rgb, roughness, emissive):
    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    graph = unreal.MaterialEditingLibrary
    color = graph.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -280, 0)
    color.set_editor_property("constant", unreal.LinearColor(*rgb, 1.0))
    if emissive:
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        field = unreal.MaterialProperty.MP_EMISSIVE_COLOR
    else:
        field = unreal.MaterialProperty.MP_BASE_COLOR
        surface = graph.create_material_expression(material, unreal.MaterialExpressionConstant, -280, 140)
        surface.set_editor_property("r", roughness)
        if not graph.connect_material_property(surface, "", unreal.MaterialProperty.MP_ROUGHNESS):
            raise RuntimeError(f"Could not set {name} roughness.")
    if not graph.connect_material_property(color, "", field) or not unreal.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError(f"Could not save {name}.")
    return material


def import_study(spell_id, spec):
    name = f"SM_Stage6{spell_id}Study"
    path = f"{FOLDER}/{name}"
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        filename = SOURCE / f"Stage6{spell_id}Study" / f"{name}.fbx"
        if not filename.is_file():
            raise RuntimeError(f"Missing Blender export {filename}.")
        task = unreal.AssetImportTask()
        task.filename = str(filename)
        task.destination_path = FOLDER
        task.automated = True
        options = unreal.FbxImportUI()
        options.import_mesh = True
        options.import_as_skeletal = False
        options.import_materials = False
        options.import_textures = False
        options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        options.static_mesh_import_data.auto_generate_collision = False
        task.options = options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.load_asset(path)
    spell = unreal.load_asset(f"/Game/WarlockStory/Dev/Spellbook/DA_{spell_id}")
    if not mesh or not spell or not spell.get_editor_property("practice_only"):
        raise RuntimeError(f"Missing mesh or arena-only definition for {spell_id}.")
    extent = mesh.get_bounds().box_extent
    if abs(extent.x * 2.0 - spec["length"]) > 2.0 or extent.x <= max(extent.y, extent.z):
        raise RuntimeError(f"{spell_id} must preserve the FBX size and +X travel axis. Half extents {extent}.")
    materials = {
        f"{spell_id}_{key}".lower(): get_material(f"M_Stage6{spell_id}_{key}", *values)
        for key, values in spec["slots"].items()
    }
    slots = mesh.get_editor_property("static_materials")
    if len(slots) != len(materials):
        raise RuntimeError(f"Unexpected number of material slots for {spell_id}.")
    for index, slot in enumerate(slots):
        key = str(slot.get_editor_property("material_slot_name")).lower()
        if key not in materials:
            raise RuntimeError(f"Unknown material slot {key} for {spell_id}.")
        mesh.set_material(index, materials[key])
    spell.set_editor_property("projectile_mesh", mesh)
    for asset in (mesh, spell):
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=True):
            raise RuntimeError(f"Could not save {asset.get_path_name()}.")
    unreal.log(f"{spell_id} Blender mesh connected to the arena spell. Half extents {extent}.")


if __name__ == "__main__":
    for spell_id, spec in STUDIES.items():
        import_study(spell_id, spec)
