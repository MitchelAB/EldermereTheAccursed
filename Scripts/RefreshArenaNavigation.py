"""Repair only the generated arena navigation while retaining authored content."""
import sys
from pathlib import Path
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ImprovePracticeInteractions import ARENA, prepare_navigation

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if not levels.load_level(ARENA):
    raise RuntimeError(ARENA)
for actor in actors.get_all_level_actors():
    if isinstance(actor, unreal.NavMeshBoundsVolume):
        unreal.log(f"Arena navigation bounds {actor.get_actor_bounds(False)}")
if prepare_navigation(actors):
    if not levels.save_current_level():
        raise RuntimeError("Failed to save arena")
    unreal.log("Cleared arena generated cache for dynamic navigation.")
else:
    unreal.log("Arena has no generated Recast cache.")
