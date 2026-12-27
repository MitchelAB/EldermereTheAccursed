"""Place the non-canon entry, lesson markers, and exit on Campaign Setup."""

from pathlib import Path

import unreal

MAP = "/Game/WarlockStory/Maps/L_CampaignSetup"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"
GATE = "SM_StagingTutorialGate"
SOURCE = Path(__file__).resolve().parents[1] / "Assets" / "TutorialGate" / f"{GATE}.fbx"


def import_gate():
    path = f"{KIT}/{GATE}"
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.filename = str(SOURCE)
        task.destination_path = KIT
        task.automated = True
        options = unreal.FbxImportUI()
        options.import_as_skeletal = False
        options.import_materials = False
        options.import_textures = False
        task.options = options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    gate = unreal.load_asset(path)
    if not gate or not 145.0 < gate.get_bounds().box_extent.z < 175.0:
        raise RuntimeError("The practice gate did not import at the expected scale.")
    materials = {
        "TutorialGate_WeatheredLimestone": "M_ArcaneBasalt",
        "TutorialGate_BlueSlate": "M_ArcaneWeathered",
        "TutorialGate_BlackIron": "M_ArcaneIron",
        "TutorialGate_PaleBrass": "M_ArcaneTrim",
    }
    for index, slot in enumerate(gate.get_editor_property("static_materials")):
        name = str(slot.get_editor_property("imported_material_slot_name"))
        if name in materials:
            material = unreal.load_asset(f"{KIT}/{materials[name]}")
            if not material:
                raise RuntimeError(f"Missing material for {name}.")
            gate.set_material(index, material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(gate):
        raise RuntimeError("Could not save the imported trial gate.")
    return gate


def main():
    gate = import_gate()
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.load_level(MAP):
        raise RuntimeError(f"Could not load {MAP}.")
    placed = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}

    def place(kind, name, x, y, z):
        if name in placed:
            return placed[name]
        actor = actors.spawn_actor_from_class(kind, unreal.Vector(x, y, z), unreal.Rotator())
        if not actor:
            raise RuntimeError(f"Could not place {name}.")
        actor.set_actor_label(name)
        return actor

    def mark(actor, tag):
        tags = list(actor.get_editor_property("tags"))
        label = unreal.Name(tag)
        if label not in tags:
            actor.set_editor_property("tags", tags + [label])

    def label(title, x, y, z):
        actor = place(unreal.TextRenderActor, title, x, y, z)
        actor.set_actor_rotation(unreal.Rotator(yaw=180.0), False)
        font = actor.get_component_by_class(unreal.TextRenderComponent)
        font.set_text(unreal.Text(title))
        font.set_world_size(22.0)
        font.set_text_render_color(unreal.Color(r=220, g=191, b=134, a=255))

    entry = place(unreal.WarlockStoryTutorialCheckpoint, "Tutorial trial entry", -350, -305, 0)
    mark(entry, "CampaignTutorialEntry")
    entry.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(
        unreal.load_asset(f"{KIT}/SM_ArcaneAltar"))
    exit_actor = place(unreal.WarlockStoryTutorialCheckpoint, "Tutorial trial exit", 535, 170, 0)
    mark(exit_actor, "CampaignTutorialExit")
    exit_actor.set_editor_property("exit_checkpoint", True)
    exit_actor.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(gate)
    if gate.get_bounds().box_extent.x > gate.get_bounds().box_extent.y:
        exit_actor.get_component_by_class(unreal.StaticMeshComponent).set_editor_property(
            "relative_rotation", unreal.Rotator(yaw=90.0))

    marker = place(unreal.TargetPoint, "Tutorial remains marker", -210, 65, 20)
    mark(marker, "CampaignTutorialRemains")
    remains = place(unreal.StaticMeshActor, "Tutorial remains", -210, 65, 32)
    remains.static_mesh_component.set_static_mesh(unreal.load_asset(f"{KIT}/SM_ArcaneUndeadServant"))
    remains.static_mesh_component.set_collision_profile_name("NoCollision")
    remains.set_actor_rotation(unreal.Rotator(pitch=90.0), False)

    mark(placed["Staging Gravity stone"], "CampaignTutorialStone")
    mark(placed["Staging target"], "CampaignTutorialBloodTarget")
    drain = place(unreal.WarlockStoryResourceStation, "Tutorial practice drain", -305, 145, 72)
    mark(drain, "CampaignTutorialDrain")
    drain.set_editor_property("mode", unreal.WarlockStoryResourceStationMode.DRAIN)
    label("Gravity practice stone", -40, 205, 150)
    label("Necromancy practice remains", -210, 65, 88)

    for actor in actors.get_all_level_actors():
        if isinstance(actor, unreal.RecastNavMesh) and actor.get_name() == "RecastNavMesh-Default":
            if not actors.destroy_actor(actor):
                raise RuntimeError("Could not remove the generated staging navigation cache.")
    if not levels.save_current_level():
        raise RuntimeError("Could not save the tutorial fixtures.")
    unreal.log("Saved the staged tutorial entry, three lesson targets, and imported practice exit gate.")


if __name__ == "__main__":
    main()
