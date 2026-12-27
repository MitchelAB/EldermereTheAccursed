"""Label live practice stations and connect the arena altar to the existing refill action."""

import unreal

ARENA = "/Game/WarlockStory/Maps/L_ArcaneTestingGrounds"
STAGING = "/Game/WarlockStory/Maps/L_CampaignSetup"


def prepare_navigation(actors):
    # A commandlet save can serialize an empty generated Recast cache.
    # Retain the authored volume and let the project's dynamic nav rebuild in-game.
    all_actors = actors.get_all_level_actors()
    if not any(isinstance(actor, unreal.NavMeshBoundsVolume) for actor in all_actors):
        raise RuntimeError("Expected authored navigation bounds.")
    generated = [actor for actor in all_actors if isinstance(actor, unreal.RecastNavMesh)]
    if not generated:
        return False
    if len(generated) != 1 or generated[0].get_name() != "RecastNavMesh-Default":
        raise RuntimeError("Custom navigation found. Preserve it for inspection.")
    if not actors.destroy_actor(generated[0]):
        raise RuntimeError("Could not clear generated Recast cache.")
    return True


def update_level(path):
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.load_level(path):
        raise RuntimeError(f"Could not open {path}.")
    placed = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}

    def label(name, text, position, yaw, size=22):
        actor = placed.get(name)
        if not actor:
            actor = actors.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(*position), unreal.Rotator(yaw=yaw))
            if not actor:
                raise RuntimeError(f"Could not place {name}.")
            actor.set_actor_label(name)
        component = actor.get_component_by_class(unreal.TextRenderComponent)
        component.set_text(unreal.Text(text))
        component.set_world_size(size)
        component.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
        component.set_text_render_color(unreal.Color(237, 219, 175, 255))

    if path == STAGING:
        label("Staging practice guide", "CAMPAIGN PRACTICE\nTab: arrange spells  |  E: use stations\nCast on the training target",
              (-178, 118, 209), 180, 16)
        label("Staging lesson guide", "ENTITY LESSON\nUse the marked Trial entry",
              (-161, 322, 210), 180, 16)
    else:
        label("Courtyard practice guide", "ARCANE TESTING GROUNDS\nTab: spell loadout  |  E: use stations\nWest: Gravity stones  |  East: refill altar",
              (0, -260, 230), -90, 21)
        label("Gravity practice guide", "GRAVITY STONES\nAim at a stone. Cast to grab, then cast again to throw.",
              (-1080, -325, 219), 0, 16)
        label("Combat practice guide", "TRAINING TARGETS\nCast to deal damage. Interact to reset.",
              (120, 470, 275), -90, 20)
        altar = placed.get("Arcane ritual refill altar")
        if not altar:
            display = placed.get("Ritual altar")
            if not display:
                raise RuntimeError("The saved arena does not contain its ritual altar.")
            altar = actors.spawn_actor_from_class(unreal.WarlockStoryResourceStation, display.get_actor_location(),
                display.get_actor_rotation())
            if not altar:
                raise RuntimeError("Could not create the ritual refill station.")
            altar.set_actor_label("Arcane ritual refill altar")
            altar.set_editor_property("mode", unreal.WarlockStoryResourceStationMode.REFILL)
            altar.set_editor_property("tags", [unreal.Name("ArcaneRitualRefill")])
            source = display.static_mesh_component
            mesh = altar.get_component_by_class(unreal.StaticMeshComponent)
            mesh.set_static_mesh(source.static_mesh)
            mesh.set_relative_scale3d(unreal.Vector(1, 1, 1))
            sign = altar.get_component_by_class(unreal.TextRenderComponent)
            sign.set_editor_property("relative_location", unreal.Vector(0, 0, 190))
            sign.set_text(unreal.Text("Refill health and mana"))
            sign.set_text_render_color(unreal.Color(140, 215, 250, 255))
            if not actors.destroy_actor(display):
                raise RuntimeError("Could not remove the decorative duplicate of the ritual altar.")
    prepare_navigation(actors)
    if not levels.save_current_level():
        raise RuntimeError(f"Could not save the practice changes to {path}.")
    unreal.log(f"Saved labelled practice interactions in {path}.")


if __name__ == "__main__":
    update_level(STAGING)
    update_level(ARENA)
