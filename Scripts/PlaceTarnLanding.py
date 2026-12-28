"""Reversible development-map placement. Run after generating the landing FBX."""
from pathlib import Path
import sys
import unreal as u
sys.path.insert(0, str(Path(__file__).resolve().parent))
from CreateHighlandWalk import BENCH, DEST, imported, load

label = "Tarn lakeside stair"
mesh = imported("TarnLanding","SM_TarnLanding",True)
bounds = mesh.get_bounds()
center = bounds.origin
extent = bounds.box_extent
if not 990 < max(extent.x,extent.y) < 1020 or not 1040 < extent.z < 1070:
    raise RuntimeError(f"Unexpected stair scale {extent}")
yaw = (90 if center.x>0 else -90) if abs(center.x)>abs(center.y) else (0 if center.y>0 else 180)
materials = {"LandingWall": load(BENCH+"/M_VigilCross"),"LandingCut": load(BENCH+"/M_VigilFloor")}
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
wp = u.WorldPartitionBlueprintLibrary
for variant in ("Cliffs","Cliffs_WP","Trail","Trail_WP"):
    path = DEST+"/L_Tarn"+variant
    if not levels.load_level(path):
        raise RuntimeError(path)
    if variant.endswith("_WP"):
        wp.load_actors([row.guid for row in wp.get_actor_descs()])
    found = [a for a in actors.get_all_level_actors() if a.get_actor_label()==label]
    if found:
        if len(found)!=1 or found[0].static_mesh_component.static_mesh!=mesh:
            raise RuntimeError("Unexpected existing stair")
        u.log("Already present "+variant)
        continue
    obj = actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(24200,450,165),u.Rotator(yaw=yaw))
    obj.set_actor_label(label)
    comp=obj.static_mesh_component
    comp.set_static_mesh(mesh)
    comp.set_collision_profile_name("BlockAll")
    for slot in comp.get_material_slot_names():
        comp.set_material(comp.get_material_index(slot),materials[str(slot)])
    mid,size=obj.get_actor_bounds(False)
    if abs(mid.x-24200)>5 or abs(mid.y-1455)>10:
        raise RuntimeError(str(mid))
    if not u.EditorLoadingAndSavingUtils.save_dirty_packages(True,True):
        raise RuntimeError(path)
    u.log(f"Landing saved {variant} yaw {yaw} center {mid}")
