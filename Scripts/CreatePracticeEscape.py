"""Author the standalone practice passage and place its imported egress portal."""

from pathlib import Path

import unreal

MAP = "/Game/WarlockStory/Maps/L_CampaignSetup"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"
NAME = "SM_PracticeEscapePortal"


def import_portal():
    source = Path(__file__).resolve().parents[1] / "Assets" / "PracticeEscape" / f"{NAME}.fbx"
    path = f"{KIT}/{NAME}"
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.filename = str(source)
        task.destination_path = KIT
        task.automated = True
        options = unreal.FbxImportUI()
        options.import_as_skeletal = False
        options.import_materials = False
        options.import_textures = False
        task.options = options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    portal = unreal.load_asset(path)
    if not portal or not 125.0 < portal.get_bounds().box_extent.z < 200.0:
        raise RuntimeError("The escape portal did not import at the expected scale.")
    materials = {
        "EscapePortal_ColdRubble": "M_ArcaneBasalt",
        "EscapePortal_CutLimestone": "M_ArcaneWeathered",
        "EscapePortal_DampMasonry": "M_ArcaneBasalt",
        "EscapePortal_OxidizedIron": "M_ArcaneIron",
    }
    for index, slot in enumerate(portal.get_editor_property("static_materials")):
        name = str(slot.get_editor_property("imported_material_slot_name"))
        if name in materials:
            material = unreal.load_asset(f"{KIT}/{materials[name]}")
            if not material:
                raise RuntimeError(f"Missing material for {name}.")
            portal.set_material(index, material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(portal):
        raise RuntimeError("Could not save the escape portal mesh.")
    return portal


def main():
    portal = import_portal()
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.load_level(MAP):
        raise RuntimeError(f"Could not open {MAP}.")
    placed = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}

    def place(kind, name, position):
        actor = placed.get(name)
        if not actor:
            actor = actors.spawn_actor_from_class(kind, unreal.Vector(*position), unreal.Rotator())
            if not actor:
                raise RuntimeError(f"Could not place {name}.")
            actor.set_actor_label(name)
        return actor

    route = place(unreal.WarlockStoryPracticeEscape, "Practice escape route", (-645, 630, 0))
    route.set_editor_property("tags", [unreal.Name("CampaignPracticeEscape")])

    terminus = place(unreal.StaticMeshActor, "Practice escape portal", (540, 630, 0))
    terminus.static_mesh_component.set_static_mesh(portal)
    terminus.static_mesh_component.set_collision_profile_name("NoCollision")
    extent = portal.get_bounds().box_extent
    terminus.set_actor_rotation(unreal.Rotator(yaw=90.0 if extent.x > extent.y else 0.0), False)

    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    stone = unreal.load_asset(f"{KIT}/M_ArcaneBasalt")

    def wall(name, position, dimensions):
        actor = place(unreal.StaticMeshActor, name, position)
        actor.static_mesh_component.set_static_mesh(cube)
        actor.static_mesh_component.set_material(0, stone)
        actor.static_mesh_component.set_collision_profile_name("BlockAll")
        actor.set_actor_scale3d(unreal.Vector(*(value / 100.0 for value in dimensions)))

    wall("Practice passage south wall", (-54, 450, 147), (1230, 20, 294))
    wall("Practice passage north wall", (-54, 810, 147), (1230, 20, 294))
    wall("Practice passage first obstruction", (-315, 555, 105), (55, 190, 210))
    wall("Practice passage second obstruction", (75, 700, 105), (55, 200, 210))

    def sign(name, position):
        actor = place(unreal.TextRenderActor, name, position)
        actor.set_actor_rotation(unreal.Rotator(yaw=180.0), False)
        font = actor.get_component_by_class(unreal.TextRenderComponent)
        font.set_text(unreal.Text(name))
        font.set_world_size(21.0)
        font.set_text_render_color(unreal.Color(r=220, g=191, b=134, a=255))

    sign("Practice passage", (-645, 630, 197))
    sign("Practice escape", (540, 630, 279))
    for actor in actors.get_all_level_actors():
        if isinstance(actor, unreal.RecastNavMesh) and actor.get_name() == "RecastNavMesh-Default":
            if not actors.destroy_actor(actor):
                raise RuntimeError("Could not clear the generated staging navigation.")
    if not levels.save_current_level():
        raise RuntimeError("Could not save the escape practice route.")
    unreal.log("Saved the escape practice route, collision walls and portal.")


if __name__ == "__main__":
    main()
