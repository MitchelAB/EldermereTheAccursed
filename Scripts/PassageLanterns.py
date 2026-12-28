"""Refresh only the four lanterns and three lancets in the campaign gallery."""
import math
from pathlib import Path
import sys
import unreal as u

LEVEL = "/Game/WarlockStory/Campaign/L_FirstPassage"


def dress_gallery():
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from CreateHighlandWalk import load, DEST, BENCH, STUDIES
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    assert world.get_path_name().startswith(LEVEL + ".")
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    by = {a.get_actor_label(): a for a in actors.get_all_level_actors()}
    lamp = load(DEST + "/SM_IronLantern")
    relief = load(DEST + "/SM_LancetRelief")
    slots = dict(ReliefStone=load(BENCH+"/M_VigilCross"), ReliefTrim=load(BENCH+"/M_VigilFloor"),
                 ReliefIron=load(STUDIES+"M_GraveIron"), ReliefShade=load(STUDIES+"M_GraveShadow"),
                 ReliefGlass=load("/Game/WarlockStory/Campaign/Opening/M_EverlightAmber"))

    def detail(label, model, pos, yaw, size):
        loc, rot = u.Vector(*pos), u.Rotator(yaw=yaw)
        obj = by.get(label) or actors.spawn_actor_from_class(u.StaticMeshActor, loc, rot)
        obj.set_actor_label(label)
        obj.set_actor_location_and_rotation(loc, rot, False, True)
        obj.set_actor_scale3d(u.Vector(size, size, size))
        c = obj.static_mesh_component
        c.set_static_mesh(model)
        c.set_collision_profile_name("NoCollision")
        for i, key in enumerate(c.get_material_slot_names()):
            c.set_material(i, slots[str(key)])

    # The iron wall plate is at local Y zero. Offset the bounce into the
    # corridor so that the cage stays readable without lighting the whole aisle.
    for i, x, y, yaw in [(0,-871,-746,-90), (1,-865,-1460,-90),
                         (3,865,-1460,90), (4,17.5,-878,-90)]:
        detail(f"Gallery iron lantern {i}", lamp, (x,y,191), yaw, .98)
        light = by[f"Gallery lamp {i}"]
        assert isinstance(light, u.PointLight)
        tags = list(light.get_editor_property("tags"))
        if not light.actor_has_tag("GalleryPractical"):
            light.set_editor_property("tags", tags + [u.Name("GalleryPractical")])
        light.set_actor_location(u.Vector(x-65*math.sin(math.radians(yaw)),y,216), False, True)
    for i, (x,y,yaw) in enumerate([(-865,-1003,-90), (865,-1022,90), (-276.5,-1670,-90)]):
        detail(f"Gallery carved lancet {i}", relief, (x,y,4), yaw, .93)


if __name__ == "__main__":
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.load_level(LEVEL)
    dress_gallery()
    assert levels.save_current_level()
    u.log("Gallery lanterns and lancets saved")
