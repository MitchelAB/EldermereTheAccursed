"""Reset the Movement Gym's generated nav cache for a runtime rebuild."""

import unreal


if __name__ == "__main__":
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not levels.load_level("/Game/WarlockStory/Maps/L_MovementGym"):
        raise RuntimeError("Could not load L_MovementGym.")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    recast = [
        actor for actor in actors.get_all_level_actors()
        if isinstance(actor, unreal.RecastNavMesh)
    ]
    if not recast:
        unreal.log("Movement Gym already generates its navmesh on game load.")
    elif len(recast) == 1 and recast[0].get_name() == "RecastNavMesh-Default":
        if not actors.destroy_actor(recast[0]) or not levels.save_current_level():
            raise RuntimeError("Could not remove the stale generated navmesh.")
        unreal.log("Removed the stale generated navmesh. The original bounds are ready for runtime generation.")
    else:
        raise RuntimeError("Movement Gym has non-default nav actors. Preserve them for inspection.")
