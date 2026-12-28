import unreal as u
from pathlib import Path
import json
root=Path(__file__).resolve().parents[1]/'Assets'/'Valemere'
dest='/Game/Valemere'
data=json.loads((root/'Layout.json').read_text())
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
for key,defn in data['parts'].items():
    name='SM_'+key
    file=dest+'/'+name
    if (root/(name+'.fbx')).exists():
        task=u.AssetImportTask()
        task.filename=str(root/(name+'.fbx'))
        task.destination_path=dest
        task.automated=True
        task.replace_existing=True
        task.replace_existing_settings=True
        options=u.FbxImportUI()
        options.import_as_skeletal=False
        options.import_materials=False
        options.import_textures=False
        options.static_mesh_import_data.auto_generate_collision=False
        options.static_mesh_import_data.generate_lightmap_u_vs=False
        options.static_mesh_import_data.combine_meshes=True
        task.options=options
        tools.import_asset_tasks([task])
    mesh=u.load_asset(file)
    assert mesh,key
    assert mesh.get_num_sections(0)>0
    u.log('VALE imported '+key+' '+str(mesh.get_bounds()))
    if key=='Fold':
        mesh.get_editor_property('body_setup').set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    assert lib.save_loaded_asset(mesh,False)
u.log('VALE IMPORT PASS')
