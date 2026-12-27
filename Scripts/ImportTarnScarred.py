"""Bind the alternate trail beast mesh to the existing idle, pursuit, strike and death clips."""
from pathlib import Path
import unreal as u
folder="/Game/WarlockStory/Dev/Highland/Beast"
lib=u.EditorAssetLibrary
src=Path(__file__).resolve().parents[1]/"Assets/TarnScarred/SK_TarnScarred.fbx"
rig=u.load_asset(folder+"/SK_TarnBeast_Skeleton")
assert rig
task=u.AssetImportTask()
task.filename=str(src)
task.destination_name=src.stem
task.destination_path=folder
task.automated=True
task.factory=u.FbxFactory()
opt=u.FbxImportUI()
opt.automated_import_should_detect_type=False
opt.import_as_skeletal=True
opt.skeleton=rig
opt.import_mesh=True
opt.import_animations=opt.import_materials=opt.import_textures=opt.create_physics_asset=False
opt.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH
task.options=opt
if not lib.does_asset_exist(folder+"/"+src.stem):
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh=u.load_asset(folder+"/"+src.stem)
assert mesh and mesh.get_editor_property("skeleton")==rig
slots=mesh.get_editor_property("materials")
assert len(slots)==4
for i in range(len(slots)):
    slot=slots[i]
    name=str(slot.get_editor_property("material_slot_name"))
    mat=u.load_asset(folder+"/M_TarnBeast"+name[5:])
    assert mat
    slot.set_editor_property("material_interface",mat)
    slots[i]=slot
mesh.set_editor_property("materials",slots)
assert lib.save_loaded_asset(mesh,False)
u.log(f"Scarred rig {rig} {mesh.get_bounds()}")
