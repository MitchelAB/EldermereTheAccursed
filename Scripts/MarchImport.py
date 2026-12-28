"""Import the extension kit only, leaving all study assets intact."""
from pathlib import Path
import unreal as u
root=Path(__file__).resolve().parents[1]/'Assets'/'Marches'
for key in ['Span','Watch']:
    folder='/Game/Marches'
    name=folder+'/SM_'+key
    if not u.EditorAssetLibrary.does_asset_exist(name):
        task=u.AssetImportTask()
        task.filename=str(root/('SM_'+key+'.fbx'))
        task.destination_path=folder
        task.automated=True
        task.replace_existing=False
        options=u.FbxImportUI()
        options.import_as_skeletal=False
        options.import_materials=False
        options.import_textures=False
        options.static_mesh_import_data.auto_generate_collision=False
        options.static_mesh_import_data.generate_lightmap_u_vs=False
        options.static_mesh_import_data.combine_meshes=True
        task.options=options
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh=u.load_asset(name)
    assert mesh and mesh.get_num_sections(0)>0
    for i in range(len(mesh.get_editor_property("static_materials"))):
        mesh.set_material(i,u.load_asset('/Game/Valemere/M_Pigment'))
    assert u.EditorAssetLibrary.save_loaded_asset(mesh,False)
    u.log('MARCH IMPORT '+key+' '+str(mesh.get_bounds().box_extent))
