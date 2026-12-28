"""Temporary route-specific silhouettes. Preserve encounter tuning and the default practice enemy."""
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import imported,load,STUDIES

palette={
    "IntroHide":load(STUDIES+"M_GraveLeather"),
    "IntroKeratin":load(STUDIES+"M_GraveBone"),
    "IntroShadow":load(STUDIES+"M_GraveShadow"),
    "IntroEyes":load(STUDIES+"M_GraveEyes")
}
for key in ("Stag","Ram","Spider"):
    model=imported("VillageKit","SM_Intro"+key)
    for i,slot in enumerate(model.get_editor_property("static_materials")):
        model.set_material(i,palette[str(slot.get_editor_property("material_slot_name"))])
    assert u.EditorAssetLibrary.save_loaded_asset(model,False)
