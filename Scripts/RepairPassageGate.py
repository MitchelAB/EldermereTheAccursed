"""Repair the existing campaign seal without regenerating the level."""
import unreal as u
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level("/Game/WarlockStory/Campaign/L_FirstPassage")
gates = [a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
         if a.actor_has_tag("GalleryGate")]
assert len(gates) == 1
gate = gates[0]
key = "required_practice_gate"
old = str(gate.get_editor_property(key))
u.log(f"Gallery gate previously required {old}")
assert old in ("Practice.Tutorial.Complete", "Practice.Tutorial.Finished")
gate.set_editor_property(key, u.Name("Practice.Tutorial.Finished"))
assert levels.save_current_level()
u.log("Gallery gate now requires Practice.Tutorial.Finished")
