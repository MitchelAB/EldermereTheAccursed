import unreal as u
m=u.load_asset('/Game/Prototype/M_Wool')
m.set_editor_property('used_with_skeletal_mesh',True)
u.MaterialEditingLibrary.recompile_material(m)
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
u.log("CLOTH PASS")
