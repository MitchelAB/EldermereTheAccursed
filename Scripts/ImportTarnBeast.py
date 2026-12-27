"""Import the trail-only rig and its fixed-root clips into an isolated folder."""
from pathlib import Path
import unreal as u
import sys
src=Path(__file__).resolve().parents[1]/"Assets/TarnBeastMotion"
dest="/Game/WarlockStory/Dev/Highland/Beast"
lib=u.EditorAssetLibrary
def ingest(name,skeleton=None):
    path=dest+"/"+name
    if lib.does_asset_exist(path):return u.load_asset(path)
    task=u.AssetImportTask()
    task.filename=str(src/(name+".fbx"))
    task.destination_name=name
    task.destination_path=dest
    task.automated=True
    task.save=True
    task.factory=u.FbxFactory()
    opt=u.FbxImportUI()
    opt.automated_import_should_detect_type=False
    opt.import_as_skeletal=True
    opt.import_mesh=skeleton is None
    opt.import_animations=skeleton is not None
    opt.import_materials=opt.import_textures=False
    opt.create_physics_asset=False
    opt.mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION if skeleton else u.FBXImportType.FBXIT_SKELETAL_MESH
    if skeleton:
        opt.skeleton=skeleton
    task.options=opt
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    u.log(f"Beast import {task.imported_object_paths}")
    if not lib.does_asset_exist(path):raise RuntimeError(name)
    return u.load_asset(path)
mesh=ingest("SK_TarnBeast")
skeleton=mesh.get_editor_property("skeleton")
assert skeleton and lib.save_loaded_asset(skeleton,False)
assert lib.save_loaded_asset(mesh,False)
u.log(f"Beast bounds {mesh.get_bounds()} skeleton {skeleton}")
for k,seconds in [("Idle",3.2),("Run",.6),("Attack",1.1),("Death",1.5)]:
    name="AN_TarnBeast_"+k
    if not (src/(name+".fbx")).exists() and k=="Death":continue
    clip=ingest(name,skeleton)
    u.log(f"Beast clip {name} {clip.get_play_length()}")
    assert clip.get_editor_property("skeleton")==skeleton and abs(clip.get_play_length()-seconds)<.04
if "DressTarnBeast" in u.SystemLibrary.get_command_line():
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    import TarnBeastMaterials
    if 'ReuseBeastSurfaces' in u.SystemLibrary.get_command_line():
        mats={key:u.load_asset(dest+"/M_TarnBeast"+key[5:]) for key in TarnBeastMaterials.SURFACES}
    else:
        mats=TarnBeastMaterials.create()
    for mat in mats.values():
        mat.set_editor_property("used_with_skeletal_mesh",True)
        assert lib.save_loaded_asset(mat,False)
    slots=mesh.get_editor_property('materials')
    for index in range(len(slots)):
        slot=slots[index]
        key=str(slot.get_editor_property('material_slot_name'))
        u.log("Beast surface "+key)
        slot.set_editor_property('material_interface',mats[key])
        slots[index]=slot
    mesh.set_editor_property('materials',slots)
    for assigned in mesh.get_editor_property('materials'):
        assert assigned.get_editor_property('material_interface')==mats[str(assigned.get_editor_property('material_slot_name'))]
    if not lib.save_loaded_asset(mesh,False):raise RuntimeError("Material save failed")
