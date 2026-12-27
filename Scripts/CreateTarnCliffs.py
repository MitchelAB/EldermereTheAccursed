"""Build the independent cliff pass from the original saved tarn template."""
from pathlib import Path
import sys
import unreal
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST,LIB,imported,load

levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
name=DEST+"/L_TarnCliffs"
if LIB.does_asset_exist(name):
    raise RuntimeError("Preserving existing authored cliff study")
parts=["SM_TarnScarp"+str(i) for i in range(4)]+["SM_TarnIsland"]
meshes=[imported("TarnCliffs",part,True) for part in parts]
if not levels.new_level_from_template(name,DEST+"/L_TarnWalk"):
    raise RuntimeError("Template unavailable")
stone=load(DEST+"/M_HighlandSlate")
for obj in actors.get_all_level_actors():
    label=obj.get_actor_label()
    p=obj.get_actor_location()
    if label.startswith("Escarpment ") and p.y>4500 and 11300<p.x<36000:
        actors.destroy_actor(obj)
for mesh in meshes:
    obj=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(),unreal.Rotator())
    obj.set_actor_label(mesh.get_name())
    c=obj.static_mesh_component
    c.set_static_mesh(mesh)
    c.set_collision_profile_name("BlockAll")
    c.set_material(0,stone)
if not levels.save_current_level():
    raise RuntimeError("Failed to save cliff study")
