"""Create the isolated co-op admission map and its synthetic character records."""

from pathlib import Path

import unreal

FOLDER = "/Game/WarlockStory/Dev/CoopAdmission"
MAP = f"{FOLDER}/L_CoopAdmissionFixture"
DEFINITION = "DA_CoopAdmissionFixture"
MESH = "SM_CoopWaystation"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"


def create_definition():
    path = f"{FOLDER}/{DEFINITION}"
    definition = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if not definition:
        kind = unreal.WarlockStoryCoopAdmissionDefinition
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", kind)
        definition = unreal.AssetToolsHelpers.get_asset_tools().create_asset(DEFINITION, FOLDER, kind, factory)
    if not definition:
        raise RuntimeError("Could not create the admission fixture data asset.")

    def character(entity, chapter, escaped):
        profile = unreal.WarlockStoryAdmissionFixtureCharacter()
        profile.set_editor_property("entity_id", unreal.Name(entity))
        profile.set_editor_property("chapter_id", unreal.Name(chapter))
        profile.set_editor_property("escaped_dungeon", escaped)
        return profile

    profiles = {
        unreal.Name("ReadyHost"): character("UnboundVoid", "Fixture.Chapter.A", True),
        unreal.Name("ReadyPeer"): character("WitheredKing", "Fixture.Chapter.A", True),
        unreal.Name("EarlyPeer"): character("CrimsonSovereign", "Fixture.Chapter.A", False),
        unreal.Name("OtherChapter"): character("CrimsonSovereign", "Fixture.Chapter.B", True),
    }
    definition.set_editor_property("default_host_profile", unreal.Name("ReadyHost"))
    definition.set_editor_property("profiles", profiles)
    if not unreal.EditorAssetLibrary.save_loaded_asset(definition):
        raise RuntimeError("Could not save the admission fixture data asset.")


def import_waystation():
    path = f"{FOLDER}/{MESH}"
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.filename = str(Path(__file__).resolve().parents[1] / "Assets" / "CoopWaystation" / f"{MESH}.fbx")
        task.destination_path = FOLDER
        task.automated = True
        options = unreal.FbxImportUI()
        options.import_as_skeletal = False
        options.import_materials = False
        options.import_textures = False
        task.options = options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.load_asset(path)
    if not mesh or not 70.0 < mesh.get_bounds().box_extent.z < 125.0:
        raise RuntimeError("The waystation beacon did not import at the expected scale.")
    materials = {
        "CoopWaystation_DressedStone": "M_ArcaneWeathered",
        "CoopWaystation_ShadowStone": "M_ArcaneBasalt",
        "CoopWaystation_WroughtIron": "M_ArcaneIron",
        "CoopWaystation_LanternAmber": "M_ArcaneTrim",
    }
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        name = str(slot.get_editor_property("imported_material_slot_name"))
        if name in materials:
            material = unreal.load_asset(f"{KIT}/{materials[name]}")
            if not material:
                raise RuntimeError(f"Missing material for {name}.")
            mesh.set_material(index, material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
        raise RuntimeError("Could not save the waystation beacon.")
    return mesh


def main():
    create_definition()
    beacon = import_waystation()
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    exists = unreal.EditorAssetLibrary.does_asset_exist(MAP)
    if not (levels.load_level(MAP) if exists else levels.new_level(MAP)):
        raise RuntimeError(f"Could not open {MAP}.")
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.WarlockStoryCoopAdmissionGameMode.static_class())
    placed = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}

    def place(kind, name, position, rotation=None):
        actor = placed.get(name)
        if not actor:
            actor = actors.spawn_actor_from_class(kind, unreal.Vector(*position), rotation or unreal.Rotator())
            if not actor:
                raise RuntimeError(f"Could not place {name}.")
            actor.set_actor_label(name)
        return actor

    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    basalt = unreal.load_asset(f"{KIT}/M_ArcaneBasalt")
    ground = place(unreal.StaticMeshActor, "Waystation foundation", (0, 0, -20))
    ground.static_mesh_component.set_static_mesh(cube)
    ground.static_mesh_component.set_material(0, basalt)
    ground.static_mesh_component.set_collision_profile_name("BlockAll")
    ground.set_actor_scale3d(unreal.Vector(12, 10, 0.4))
    place(unreal.PlayerStart, "Waystation approach one", (-320, -145, 104))
    place(unreal.PlayerStart, "Waystation approach two", (-320, 145, 104))
    marker = place(unreal.StaticMeshActor, "Admission waystation beacon", (150, 0, 0), unreal.Rotator(yaw=-90.0))
    marker.static_mesh_component.set_static_mesh(beacon)
    marker.static_mesh_component.set_collision_profile_name("NoCollision")
    sign = place(unreal.TextRenderActor, "Local co-op admission fixture", (152, 110, 221), unreal.Rotator(yaw=180.0))
    font = sign.get_component_by_class(unreal.TextRenderComponent)
    font.set_text(unreal.Text("Local co-op admission fixture"))
    font.set_world_size(23.0)
    font.set_text_render_color(unreal.Color(r=223, g=192, b=129, a=255))
    place(unreal.DirectionalLight, "Waystation key light", (0, 0, 800), unreal.Rotator(pitch=-45, yaw=25))
    place(unreal.SkyLight, "Waystation fill", (0, 0, 400))
    if not levels.save_current_level():
        raise RuntimeError("Could not save the co-op admission fixture map.")
    unreal.log("Saved the co-op admission map, fixture profiles, and waystation beacon.")


if __name__ == "__main__":
    main()
