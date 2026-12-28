"""Check the baked eye shells in mesh space before setting facial motion centres."""
import unreal as u
for role in ("Escort","Assailant"):
    src=u.load_asset("/Game/WarlockStory/Dev/Cast/SM_"+role+"Face")
    dyn=u.DynamicMesh()
    u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(src,dyn,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
    for mid in (0,3,4,5):
        _,sel=u.GeometryScript_MeshSelection.select_mesh_elements_by_material_id(dyn,mid)
        u.log("EYE "+role+" "+str(mid)+" "+str(u.GeometryScript_MeshSelectionQueries.get_mesh_selection_bounding_box(dyn,sel)))
