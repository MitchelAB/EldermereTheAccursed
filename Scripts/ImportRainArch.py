"""Import only the standalone RainArch study. Provide collision separately in the test scene."""
from pathlib import Path
import unreal as u
src=Path(__file__).resolve().parents[1]/"Assets/RainArch/SM_RainArch.fbx"
dest="/Game/WarlockStory/Dev/VisualBenchmark"
job=u.AssetImportTask()
job.filename=str(src)
job.destination_path=dest
job.automated=True
job.replace_existing=True
opt=u.FbxImportUI()
opt.import_as_skeletal=False
opt.import_materials=False
opt.import_textures=False
opt.static_mesh_import_data.auto_generate_collision=False
opt.static_mesh_import_data.generate_lightmap_u_vs=False
job.options=opt
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([job])
mesh=u.load_asset(dest+"/"+src.stem)
assert mesh
palette={"DressedSlate":"Slate","Tangle":"Bark","Leaves":"FirNeedles"}
slots=mesh.get_editor_property("static_materials")
assert len(slots)==3
for i,slot in enumerate(slots):
    key=str(slot.get_editor_property("material_slot_name"))
    mat=u.load_asset("/Game/WarlockStory/Dev/Highland/M_Highland"+palette[key])
    assert mat
    mesh.set_material(i,mat)
assert u.EditorAssetLibrary.save_loaded_asset(mesh,False)
u.log("RainArch imported "+str(mesh.get_bounds()))
