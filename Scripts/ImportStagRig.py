"""Import the weighted stag and retain the static study as fallback."""
import unreal as u
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST,STUDIES,ROOT,load
lib=u.EditorAssetLibrary
def import_creature(kind, refresh=False):
    path=DEST+'/SK_'+kind
    if refresh or not lib.does_asset_exist(path):
        task=u.AssetImportTask()
        task.filename=str(ROOT/'Assets/VillageKit'/('SK_'+kind+'.fbx'))
        task.destination_path=DEST
        task.destination_name='SK_'+kind
        task.automated=True
        task.replace_existing=refresh
        task.replace_existing_settings=refresh
        task.save=True
        opt=u.FbxImportUI()
        opt.automated_import_should_detect_type=False
        opt.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH
        if refresh:
            opt.skeleton=load(path+'_Skeleton')
        opt.import_as_skeletal=True
        opt.import_mesh=True
        opt.import_materials=opt.import_textures=opt.import_animations=opt.create_physics_asset=False
        task.options=opt
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        u.log(str(task.imported_object_paths))
        if not task.imported_object_paths: raise RuntimeError(path)
    mesh=load(path)
    assert isinstance(mesh,u.SkeletalMesh)
    mapping={'IntroHide':'Leather','IntroKeratin':'Bone','IntroShadow':'Shadow','IntroEyes':'Eyes'}
    slots=mesh.get_editor_property('materials')
    for index,slot in enumerate(slots):
        name=str(slot.get_editor_property('material_slot_name'))
        dest=DEST+'/M_Stag'+mapping[name]
        # Retain chapter material overrides when refreshing geometry.
        surface={'IntroHide':'Chitin' if kind=='Spider' else 'Pelt','IntroKeratin':'Horn'}.get(name)
        if surface and lib.does_asset_exist(DEST+'/Creature/M_Chapter'+surface):
            dest=DEST+'/Creature/M_Chapter'+surface
        mat=load(dest) if lib.does_asset_exist(dest) else lib.duplicate_asset(STUDIES+'M_Grave'+mapping[name],dest)
        mat.set_editor_property('used_with_skeletal_mesh',True)
        assert lib.save_loaded_asset(mat,False)
        slot.set_editor_property('material_interface',mat)
        slots[index]=slot
    mesh.set_editor_property('materials',slots)
    for assigned in mesh.get_editor_property('materials'):
        assert assigned.get_editor_property('material_interface').get_name().startswith(('M_Stag','M_Chapter'))
    assert lib.save_loaded_asset(mesh,False)
    u.log(kind+' bounds '+str(mesh.get_bounds()))

if __name__=='__main__':
    import_creature('Stag')
