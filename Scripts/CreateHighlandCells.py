"""Author separate level instances for the automation-only Highland streaming experiment."""
import sys
from pathlib import Path
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST, LIB, imported, load

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for index in range(4):
    path = f"{DEST}/L_HighlandCell{index}"
    if LIB.does_asset_exist(path):
        unreal.log(f"Preserved existing {path}")
        continue
    mesh = imported("HighlandTerrain", f"SM_HighlandCell{index}", True)
    if not levels.new_level(path):
        raise RuntimeError(path)
    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(), unreal.Rotator())
    comp = actor.static_mesh_component
    comp.set_static_mesh(mesh)
    comp.set_collision_profile_name("BlockAll")
    comp.set_material(0, load(DEST+"/M_HighlandRoad"))
    actor.tags = [unreal.Name(f"HighlandCell{index}")]
    if not levels.save_current_level():
        raise RuntimeError(path)
