"""Keep just the two original path meshes readable for the local breakaway at the arch."""
import unreal as u
for key in ("Fold", "Cartway"):
    m = u.load_asset("/Game/Valemere/SM_" + key)
    assert m and m.get_num_lods() >= 1
    if not m.get_editor_property("allow_cpu_access"):
        m.set_editor_property("allow_cpu_access", True)
        assert u.EditorAssetLibrary.save_loaded_asset(m, False)
    assert m.get_editor_property("allow_cpu_access")
    u.log("FRACTURE prepared " + key)
