"""Refresh the two lesson decorations without rebuilding the dungeon."""
from pathlib import Path
import sys
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from DungeonLook import clear_lesson_wall, seat_candles

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not levels.load_level("/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout"):
    raise RuntimeError("Dungeon unavailable")
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
seat_candles({a.get_actor_label(): a for a in actors.get_all_level_actors()})
clear_lesson_wall({a.get_actor_label(): a for a in actors.get_all_level_actors()})
if not levels.save_current_level():
    raise RuntimeError("Could not save dungeon")
