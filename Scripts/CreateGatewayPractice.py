"""Create the standalone gateway practice map and its Niagara assets."""

from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from CreateArcaneNiagaraEffects import create_system

MAP = "/Game/WarlockStory/Maps/L_GatewayPractice"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"
SOURCE = Path(__file__).resolve().parents[1] / "Assets" / "GatewayPrototype" / "SM_EldermereGateway.fbx"

EFFECTS = (
    ("GatewayVoid", "SimpleSpriteBurst", False, (0.48, 0.09, 1.5), False, """
        float seam = p.x - 0.18 * sin(7.5 * p.y + Clock * 5.0);
        float cut = exp(-25.0 * abs(seam)) * edge;
        float fold = exp(-22.0 * abs(length(float2(seam * 2.6, p.y)) - 0.64));
        return saturate(cut * 0.8 + fold * (0.52 + 0.28 * sin(14.0 * p.y - Clock * 8.0)) * edge);
    """),
    ("GatewayMist", "OmnidirectionalBurst", False, (0.21, 0.84, 0.57), True, """
        float curl = p.x - 0.22 * sin(p.y * 7.0 - Clock * 3.5);
        float ghost = exp(-4.5 * (curl * curl * 2.0 + p.y * p.y));
        float bands = 0.53 + 0.32 * sin(p.y * 12.0 - Clock * 5.0 + curl * 3.0);
        return saturate(ghost * bands * edge);
    """),
    ("GatewayBlood", "DirectionalBurst", False, (1.25, 0.045, 0.08), True, """
        float shard = 1.0 - smoothstep(0.08, 0.15, abs(sin(5.0 * angle - Clock * 2.0 + r * 4.0)));
        float cage = exp(-31.0 * abs(r - 0.69 + 0.12 * cos(angle * 5.0)));
        return saturate((shard * smoothstep(0.17, 0.47, r) + cage * 0.52) * edge);
    """),
)


def load(path):
    asset = unreal.load_asset(path)
    if not asset:
        raise RuntimeError(f"Missing asset {path}.")
    return asset


def import_stonework():
    path = f"{KIT}/SM_EldermereGateway"
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        job = unreal.AssetImportTask()
        job.filename = str(SOURCE)
        job.destination_path = KIT
        job.automated = True
        job.save = False
        options = unreal.FbxImportUI()
        options.import_as_skeletal = False
        options.import_materials = False
        options.import_textures = False
        job.options = options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([job])
    mesh = load(path)
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        material = "M_ArcaneTrim" if "trim" in str(slot.get_editor_property("material_slot_name")).lower() else "M_ArcaneBasalt"
        mesh.set_material(index, load(f"{KIT}/{material}"))
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
        raise RuntimeError("Could not save gateway stonework.")
    unreal.log(f"Gateway mesh imported with half extents {mesh.get_bounds().box_extent}.")
    return mesh


def build_map(gateway):
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        return
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.new_level(MAP):
        raise RuntimeError(f"Could not create {MAP}.")

    def place(kind, name, x, y, z, yaw=0.0):
        result = actors.spawn_actor_from_class(kind, unreal.Vector(x, y, z), unreal.Rotator(yaw=yaw))
        if not result:
            raise RuntimeError(f"Could not place {name}.")
        result.set_actor_label(name)
        return result

    floor = load(f"{KIT}/SM_ArcaneFloor")
    for ix in range(-3, 11):
        for iy in range(-3, 4):
            tile = place(unreal.StaticMeshActor, "Practice floor", ix * 400, iy * 400, 0)
            tile.static_mesh_component.set_static_mesh(floor)
            tile.static_mesh_component.set_collision_profile_name("BlockAll")
    for name, target, x, yaw in (("PracticeWest", "PracticeEast", 0, 180), ("PracticeEast", "PracticeWest", 2800, 0)):
        actor = place(unreal.WarlockStoryGateway, name, x, 25, 0, yaw)
        actor.set_editor_property("gateway_id", unreal.Name(name))
        actor.set_editor_property("destination_id", unreal.Name(target))
        actor.set_editor_property("required_story_gate", unreal.Name("Practice.GatewayUnlocked"))
        mesh = actor.get_component_by_class(unreal.StaticMeshComponent)
        mesh.set_static_mesh(gateway)
        extent = gateway.get_bounds().box_extent
        if extent.x > extent.y:
            mesh.set_editor_property("relative_rotation", unreal.Rotator(yaw=90))
    place(unreal.PlayerStart, "Gateway practice start", -195, -50, 110)
    place(unreal.PlayerStart, "Guest practice start", -195, 100, 110)
    light = place(unreal.DirectionalLight, "Late daylight", 1200, 0, 1200)
    light.set_actor_rotation(unreal.Rotator(pitch=-38, yaw=-28), False)
    place(unreal.SkyLight, "Sky fill", 0, 0, 1200)
    fog = place(unreal.ExponentialHeightFog, "Ground mist", 0, 0, 0)
    fog.get_component_by_class(unreal.ExponentialHeightFogComponent).set_editor_property("fog_density", 0.018)
    if not levels.save_current_level():
        raise RuntimeError(f"Could not save {MAP}.")
    unreal.log("Saved gateway practice map and two paired gateways.")


if __name__ == "__main__":
    for effect in EFFECTS:
        create_system(effect)
    build_map(import_stonework())
