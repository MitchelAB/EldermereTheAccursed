"""Clone the existing staging fixtures into a separate standalone dungeon blockout."""

import unreal
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import DungeonLook

SOURCE = "/Game/WarlockStory/Maps/L_CampaignSetup"
MAP = "/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"


def main():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    exists = unreal.EditorAssetLibrary.does_asset_exist(MAP)
    if not (levels.load_level(MAP) if exists else levels.new_level_from_template(MAP, SOURCE)):
        raise RuntimeError(f"Could not create or load {MAP}.")
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not world.get_path_name().startswith(MAP + "."):
        raise RuntimeError("The editor did not open the isolated dungeon copy.")
    placed = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}

    def place(kind, name, position, yaw=0.0):
        actor = placed.get(name)
        if not actor:
            actor = actors.spawn_actor_from_class(kind, unreal.Vector(*position), unreal.Rotator(yaw=yaw))
            if not actor:
                raise RuntimeError(f"Could not place {name}.")
            actor.set_actor_label(name)
        else:
            actor.set_actor_location(unreal.Vector(*position), False, True)
            actor.set_actor_rotation(unreal.Rotator(yaw=yaw), True)
        return actor

    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    stone = unreal.load_asset(f"{KIT}/M_ArcaneWeathered")
    door_material = unreal.load_asset(f"{DungeonLook.BENCH}/M_BenchmarkOak")
    if not (cube and stone and door_material):
        raise RuntimeError("Required blockout surfaces are missing.")

    def walls(name, position, dimensions):
        actor = place(unreal.StaticMeshActor, name, position)
        actor.static_mesh_component.set_static_mesh(cube)
        face = ("Cross", "Side", "Floor")[dimensions.index(min(dimensions))]
        actor.static_mesh_component.set_material(0, unreal.load_asset(f"{DungeonLook.BENCH}/M_BenchmarkStone{face}"))
        actor.static_mesh_component.set_collision_profile_name("BlockAll")
        actor.set_actor_scale3d(unreal.Vector(*(axis / 100.0 for axis in dimensions)))

    def gate(name, position, marker, prerequisite, yaw=0.0):
        actor = place(unreal.WarlockStoryDungeonBlockoutDoor, name, position, yaw)
        actor.set_editor_property("required_practice_gate", unreal.Name(prerequisite))
        actor.set_editor_property("tags", [unreal.Name(marker)])
        mesh = actor.get_component_by_class(unreal.StaticMeshComponent)
        mesh.set_static_mesh(cube)
        mesh.set_material(0, door_material)
        mesh.set_relative_scale3d(unreal.Vector(0.29, 2.32, 2.44))
        return actor

    def sign(title, position, yaw=180.0):
        actor = place(unreal.TextRenderActor, title, position, yaw)
        label = actor.get_component_by_class(unreal.TextRenderComponent)
        label.set_text(unreal.Text(title))
        label.set_world_size(21.0)
        label.set_text_render_color(unreal.Color(r=216, g=196, b=161, a=255))

    # Maintain the tested staging floor and move the beast's spawn behind the south arcade.
    placed["Practice beast encounter marker"].set_editor_property("encounter_spawn_offset", unreal.Vector(320, -75, 94))
    walls("Dungeon outer end -885", (-885, 0, 150), (28, 1770, 300))
    walls("Dungeon outer end 885", (885, -191.5, 150), (28, 1387, 300))
    walls("Dungeon east end north of surface outlet", (885, 821.5, 150), (28, 127, 300))
    for end in (-885, 885):
        walls(f"Dungeon outer side {end}", (0, end, 150), (1770, 28, 300))

    walls("Lesson wall south of opening", (300, -149, 134), (28, 404, 268))
    walls("Lesson wall north of opening", (300, 345, 134), (28, 120, 268))
    gate("Lesson chamber exit gate", (300, 169, 122), "DungeonLessonGate", "Practice.Tutorial.EntityLesson")
    lesson_door = next(actor for actor in actors.get_all_level_actors() if actor.actor_has_tag("DungeonLessonGate"))
    lesson_door.set_editor_property("use_entity_mechanism", True)
    lesson_door.set_editor_property("lesson_stone", placed["Staging Gravity stone"])
    lesson_door.set_editor_property("blood_bridge_material", unreal.load_asset(f"{KIT}/M_PracticeBlood"))
    bridge = next(component for component in lesson_door.get_components_by_class(unreal.StaticMeshComponent)
                  if component.get_name() == "BridgeDisplay")
    bridge.set_static_mesh(cube)
    bridge.set_material(0, stone)
    bridge.set_relative_scale3d(unreal.Vector(2.32, 2.00, 0.24))
    walls("Neutral staging floor", (-315, 0, -20), (1370, 2000, 40))
    walls("Lesson span east floor", (795, 0, -20), (410, 2000, 40))
    walls("Lesson span north floor", (480, 634, -20), (220, 732, 40))
    walls("Lesson span south floor", (480, -465, -20), (220, 1070, 40))
    walls("Lesson trench recovery floor", (480, 169, -86), (220, 202, 20))
    walls("Lesson span south rail", (452, 61, 51), (286, 17, 104))
    walls("Lesson span north rail", (452, 277, 51), (286, 17, 104))
    placed["Tutorial trial exit"].set_actor_location(unreal.Vector(668, 170, 0), False, True)
    sign("Lesson exit", (300, 169, 255))

    walls("South arcade west wall", (-370, -355, 133), (1025, 28, 266))
    walls("South arcade east wall", (700, -355, 133), (370, 28, 266))
    sign("Beast chamber", (265, -355, 218), 90.0)
    approach = place(unreal.TargetPoint, "Beast chamber playable approach", (455, -555, 94))
    approach.set_editor_property("tags", [unreal.Name("DungeonBeastApproach")])

    walls("North return east wall", (108, 405, 135), (1556, 28, 270))
    gate("North return escape gate", (-785, 405, 122), "DungeonEscapeGate", "Practice.Boss.Victory", 90.0)
    sign("Escape passage", (-785, 405, 255), -90.0)
    sign("Dungeon blockout", (-202, -135, 215))

    # Put the last climb beyond the existing saved escape threshold.
    gate("Surface access gate", (655, 630, 122), "DungeonSurfaceGate", "Practice.Dungeon.Escaped")
    sign("Surface access", (655, 630, 260))
    for side, y in (("south", 502), ("north", 758)):
        walls(f"Surface outlet {side} approach wall", (735, y, 135), (346, 22, 270))

    run_start, tread, rise, step_count = 742, 32, 17, 9
    for step in range(step_count):
        top = (step + 1) * rise
        walls(f"Surface stair step {step + 1:02d}", (run_start + (step + 0.5) * tread, 630, top / 2),
              (tread, 252, top))
    landing_start = run_start + step_count * tread
    landing_height = step_count * rise
    walls("Exterior rehearsal landing", ((landing_start + 1360) / 2, 630, landing_height - 20),
          (1360 - landing_start, 352, 40))
    for side, y in (("south", 504), ("north", 756)):
        walls(f"Surface stair {side} retaining wall", (970, y, 134), (268, 22, 268))
    for side, y in (("south", 465), ("north", 795)):
        walls(f"Exterior landing {side} wall", (1234, y, landing_height + 58), (274, 22, 116))
    walls("Exterior landing stopping wall", (1350, 630, landing_height + 58), (22, 352, 116))
    sign("Dungeon rehearsal complete", (1330, 630, 321))

    DungeonLook.dress(placed, place, cube)
    from SecureChapterLanding import secure
    secure({a.get_actor_label():a for a in actors.get_all_level_actors()})
    for actor in actors.get_all_level_actors():
        if isinstance(actor, unreal.RecastNavMesh) and actor.get_name() == "RecastNavMesh-Default":
            if not actors.destroy_actor(actor):
                raise RuntimeError("Could not remove generated navigation from the blockout copy.")
    if not levels.save_current_level():
        raise RuntimeError("Could not save the dungeon blockout.")
    unreal.log("Saved the isolated dungeon blockout with reused lesson, beast and escape mechanics.")


if __name__ == "__main__":
    main()
