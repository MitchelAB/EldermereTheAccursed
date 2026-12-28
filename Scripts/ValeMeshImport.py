"""Shared FBX bounds and pigment checks for additive Valemere kits."""
def load_kit(u, path, specs, source, material):
    lib=u.EditorAssetLibrary
    tools=u.AssetToolsHelpers.get_asset_tools()
    meshes={}
    for key,spec in specs.items():
        name=path+'/SM_'+key
        if not lib.does_asset_exist(name):
            task=u.AssetImportTask()
            task.filename=str(source(key))
            task.destination_path=path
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
            tools.import_asset_tasks([task])
        mesh=u.load_asset(name)
        assert mesh and mesh.get_num_sections(0)>0,key
        bounds=mesh.get_bounds()
        for axis,expected,lo in zip('xyz',spec['size'],spec['min']):
            extent=getattr(bounds.box_extent,axis)
            assert abs(extent*2-100*expected)<.6,(key,axis,bounds)
            assert abs(getattr(bounds.origin,axis)-extent-100*lo)<.6,(key,axis,bounds)
        for i in range(len(mesh.get_editor_property('static_materials'))):
            mesh.set_material(i,material)
        assert lib.save_loaded_asset(mesh,False)
        meshes[key]=mesh
        u.log(path+' loaded '+key)
    return meshes
