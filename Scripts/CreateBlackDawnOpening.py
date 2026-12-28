"""Author a reusable real-time set for the standalone Black Dawn cinematic."""

import unreal
import random
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from DungeonLook import study

FOLDER = "/Game/WarlockStory/Campaign/Opening"
MAP = f"{FOLDER}/L_BlackDawnOpening"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"


def emission(name, color):
    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    graph = unreal.MaterialEditingLibrary
    value = graph.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -250, 0)
    value.set_editor_property("constant", unreal.LinearColor(*color, 1.0))
    if not graph.connect_material_property(value, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError(f"Could not author {name}.")
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError(f"Could not save {name}.")
    return material


def main():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    exists = unreal.EditorAssetLibrary.does_asset_exist(MAP)
    if not (levels.load_level(MAP) if exists else levels.new_level(MAP)):
        raise RuntimeError(f"Could not open {MAP}.")
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.WarlockStoryOpeningGameMode.static_class())
    placed = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}

    def place(kind, name, xyz, yaw=0, pitch=0, tags=()):
        position = unreal.Vector(*xyz)
        rotation = unreal.Rotator(pitch=pitch, yaw=yaw)
        actor = placed.get(name)
        if actor:
            actor.set_actor_location(position, False, True)
            actor.set_actor_rotation(rotation, True)
        else:
            actor = actors.spawn_actor_from_class(kind, position, rotation)
            if not actor:
                raise RuntimeError(f"Could not place cinematic actor {name}.")
            actor.set_actor_label(name)
        actor.set_editor_property("tags", [unreal.Name(tag) for tag in tags])
        return actor

    meshes = {key: unreal.load_asset(f"{KIT}/SM_Arcane{key}")
              for key in ("Floor", "Wall", "RuinedWall", "Pillar", "Ogive", "Debris")}
    meshes["Sphere"] = unreal.load_asset("/Engine/BasicShapes/Sphere")
    meshes["Ogive"] = unreal.load_asset("/Game/WarlockStory/Dev/Dungeon/Studies/SM_DungeonDoorwayStudy")
    bench = "/Game/WarlockStory/Dev/VisualBenchmark"
    high = "/Game/WarlockStory/Dev/Highland"
    meshes["Rain"] = unreal.load_asset(bench + "/SM_RainArch")
    meshes["Lamp"] = unreal.load_asset(high + "/SM_IronLantern")
    meshes["Pool"] = unreal.load_asset("/Engine/BasicShapes/Plane")
    meshes["Block"] = unreal.load_asset("/Engine/BasicShapes/Cube")
    stone = {face: unreal.load_asset(f"{bench}/M_Vigil{face}")
             for face in ("Side", "Floor", "Cross")}
    if not all(meshes.values()) or not all(stone.values()):
        raise RuntimeError("Required cinematic meshes are missing.")

    def prop(mesh, label, xyz, scale=(1, 1, 1), yaw=0, material=None, tags=()):
        actor = place(unreal.StaticMeshActor, label, xyz, yaw, tags=tags)
        component = actor.static_mesh_component
        component.set_static_mesh(meshes[mesh])
        component.set_collision_profile_name("NoCollision")
        if isinstance(material, dict):
            for slot, name in enumerate(component.get_material_slot_names()):
                component.set_material(slot, material[str(name)])
            component.set_cast_shadow(True)
        elif material:
            component.set_material(0, material)
            component.set_cast_shadow(False)
        else:
            if label.startswith("Lantern base"):
                face = "Cross"
            elif mesh in ("Floor", "Subgrade", "Block"):
                face = "Floor"
            else:
                face = "Cross" if abs(yaw) == 90 else "Side"
            for slot in range(component.get_num_materials()):
                component.set_material(slot, stone[face])
        actor.set_actor_scale3d(unreal.Vector(*scale))

    bounds = meshes["Floor"].get_bounds()
    surface = bounds.origin.z + bounds.box_extent.z - 10
    water = unreal.load_asset(high + "/M_HighlandTarn")
    assert water
    prop("Pool", "Rain in the lower street", (600, 0, surface + 1), (38, 11, 1), material=water)
    wet = random.Random(517)
    for row in range(-11, 23):
        for col in range(-4, 5):
            if abs(col) < 2 and wet.random() < .78:
                continue
            prop("Block", f"Causeway {row} {col}",
                 (row * 110, col * 89 + (row % 2) * 24, surface - 6 + wet.uniform(-2, 3)),
                 (1.08, .875, .19), wet.uniform(-.65, .65))
    for x in range(-1200, 2401, 400):
        for y in range(-800, 801, 400):
            prop("Floor", f"Opening street {x} {y}", (x, y, -10))

    for side in (-1, 1):
        for index, x in enumerate((-680, -210, 320, 850, 1400, 1870)):
            y = side * (650 if index < 2 else 550 if index == 2 else 620)
            prop("Wall" if index < 2 else "RuinedWall", f"Opening wall {side} {index}",
                 (x, y, 0), (1.25, 1.65, 1.5 + 0.34 * (index % 3)), side * 15 - 10)
        for index, x in enumerate((270, 660, 1320, 1910)):
            prop("Pillar", f"Opening buttress {side} {index}",
                 (x, side * (510 + index * 34), 0), (1.35, 1.35, 1.5 + 0.4 * index))
    for name, actor in placed.items():
        if name.startswith("Opening fallen stone ") or name == "Opening distant curtain wall":
            actors.destroy_actor(actor)
    rng = random.Random(15)
    for cut in ("Chip", "Spall", "Corner"):
        meshes[cut] = study("DungeonRubbleStudy", "SM_DungeonAshlarRubble_" + cut)
    for i in range(86):
        x = rng.uniform(-305, 1820)
        y = rng.choice((-1, 1)) * rng.uniform(145, 410)
        size = rng.uniform(.38, 1.68) * abs(y)/300
        prop(rng.choice(("Corner", "Spall", "Chip")), f"Shattered ashlar {i}",
             (x, y, 0), (size, size, size), rng.uniform(-180, 180))
    arch_yaw = 90 if meshes["Ogive"].get_bounds().box_extent.x > meshes["Ogive"].get_bounds().box_extent.y else 0
    arch = {name: unreal.load_asset(high + "/M_Highland" + material)
            for name, material in (("DressedSlate","Slate"),("Tangle","Bark"),("Leaves","FirNeedles"))}
    prop("Rain", "Opening ruined gateway", (1320, 0, -4), (1.24, 1.24, 1.04), material=arch)
    for sign in (-1, 1):
        for index, x in enumerate((-250, 200, 650)):
            prop("Ogive", f"Street arcade {sign} {index}", (x, sign * (505 if index == 0 else 430), 0),
                 (1.82, 1.82, 1.65), arch_yaw + 90)
    meshes["Spire"] = study("Everlight", "SM_EverlightSpire")
    surfaces = {"Ashlar": stone["Cross"], "Slate": unreal.load_asset("/Game/WarlockStory/Dev/Dungeon/Studies/M_GraveShadow"),
                "Glass": emission("M_EverlightAmber", (2.15, .62, .115))}
    for i, (x, y, scale) in enumerate((
            (2250, -920, .84), (2450, 1010, .69), (3450, -660, .57),
            (4120, 840, .91), (3650, 1650, 1.26), (4080, -1720, 1.19),
            (4900, -1100, 1.10), (4950, 1330, .76), (5280, -260, .46),
            (5050, 290, .39), (5500, -2440, .92), (5300, 2340, 1.02))):
        tower = place(unreal.StaticMeshActor, f"Everlight belfry {i}", (x,y,0), 22.5)
        component = tower.static_mesh_component
        component.set_static_mesh(meshes["Spire"])
        component.set_collision_profile_name("NoCollision")
        tower.set_actor_scale3d(unreal.Vector(scale, scale, scale))
        for slot, name in enumerate(component.get_material_slot_names()):
            component.set_material(slot, surfaces[str(name)])
    # A continuous slab under the vista closes the joints between the foreground cobbles.
    meshes["Subgrade"] = unreal.load_asset("/Engine/BasicShapes/Cube")
    prop("Subgrade", "Lower precinct", (4200, 0, -77), (450, 450, 1))
    skyline = random.Random(71)
    for i in range(19):
        prop("RuinedWall", f"Far district {i}", (skyline.uniform(6800, 9400), (i-9)*520, -30),
             (2.8, 5, skyline.uniform(.68, 1.85)), 90)
    for i in range(18):
        prop("RuinedWall", f"Lower city {i}", (2800+(i%3)*910, (-1)**i*(420+230*(i//3)), 0),
             (2.25, 3, rng.uniform(.86, 1.65)), 0)
    for i in range(28):
        x = rng.uniform(2250, 7410)
        y = (-1)**i * rng.uniform(1450, 3650)
        prop("RuinedWall", f"Outer wards {i}", (x, y, 0),
             (2.3, 4.1, rng.uniform(1.1, 2.15)), 90)
    prop("Rain", "Inner gate", (3140, 25, -4), (.79, .79, .82), material=arch)
    lamp = {"ReliefIron": unreal.load_asset("/Game/WarlockStory/Dev/Dungeon/Studies/M_GraveIron"),
            "ReliefGlass": surfaces["Glass"], "ReliefTrim": stone["Floor"]}
    for i, (x,y) in enumerate(((-135,-311),(337,316),(1090,-259),(1090,259))):
        prop("Block", f"Lantern base {i}", (x,y,88), (.8,.8,1.9))
        prop("Block", f"Lantern cap {i}", (x,y,187), (.99,.99,.14))
        prop("Lamp", f"Watch lantern {i}", (x-40,y,101),  yaw=90, material=lamp)
        light = place(unreal.PointLight, f"Rain light {i}", (x-87,y,128))
        glow = light.get_component_by_class(unreal.PointLightComponent)
        glow.set_mobility(unreal.ComponentMobility.MOVABLE)
        glow.set_light_color(unreal.LinearColor(1,.32,.085,1))
        glow.set_editor_property("intensity", 12.)
        glow.set_editor_property("attenuation_radius", 340.)
        glow.set_cast_shadows(False)

    prop("Sphere", "Opening black sun", (6090, 0, 2040), (7.1, 7.1, 7.1),
         material=emission("M_OpeningDarkDisc", (0.001, 0.001, 0.001)),
         tags=("OpeningEclipse", "OpeningOccluder"))
    prop("Sphere", "Opening sun halo", (6300, 0, 2098), (7.8, 7.8, 7.8),
         material=emission("M_OpeningSunHalo", (11.0, 2.4, 0.66)), tags=("OpeningEclipse",))

    camera = place(unreal.CameraActor, "Black Dawn cinematic camera", (-1090, -90, 220), tags=("OpeningCamera",))
    camera_settings = camera.camera_component.get_editor_property("post_process_settings")
    camera_settings.set_editor_property("override_auto_exposure_min_brightness", False)
    camera_settings.set_editor_property("override_auto_exposure_max_brightness", False)
    for prop_name, value in (
        ("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL),
        ("auto_exposure_apply_physical_camera_exposure", False),
        ("auto_exposure_bias", -0.25),
        ("vignette_intensity", 0.48),
        ("bloom_intensity", 0.36),
    ):
        camera_settings.set_editor_property(f"override_{prop_name}", True)
        camera_settings.set_editor_property(prop_name, value)
    camera.camera_component.set_editor_property("post_process_settings", camera_settings)
    camera.camera_component.set_editor_property("post_process_blend_weight", 1.0)

    key = place(unreal.DirectionalLight, "Opening changing daylight", (400, 0, 900), -35, -22, ("OpeningKey",))
    key_light = key.get_component_by_class(unreal.DirectionalLightComponent)
    key_light.set_mobility(unreal.ComponentMobility.MOVABLE)
    key_light.set_editor_property("intensity", 0.8)
    key_light.set_editor_property("forward_shading_priority", 1)
    key_light.set_editor_property("atmosphere_sun_light", True)

    fill = place(unreal.DirectionalLight, "Opening cool fill", (-210, 0, 900), 145, -40)
    fill_light = fill.get_component_by_class(unreal.DirectionalLightComponent)
    fill_light.set_mobility(unreal.ComponentMobility.MOVABLE)
    fill_light.set_editor_property("intensity", 0.55)
    fill_light.set_editor_property("light_color", unreal.Color(155, 180, 218, 255))
    fill_light.set_editor_property("cast_shadows", False)

    for name, position, color, intensity, radius in (
        ("Near amber spill", (-540, -270, 210), (244, 156, 105), 14.0, 540.0),
        ("Cold stone bounce", (520, 85, 270), (170, 190, 216), 15.0, 730.0),
        ("Arch amber spill", (1040, -170, 245), (225, 133, 76), 8.0, 510.0),
    ):
        actor = place(unreal.PointLight, name, position)
        bulb = actor.get_component_by_class(unreal.PointLightComponent)
        bulb.set_mobility(unreal.ComponentMobility.MOVABLE)
        bulb.set_editor_property("light_color", unreal.Color(*color, 255))
        bulb.set_editor_property("intensity", intensity)
        bulb.set_editor_property("attenuation_radius", radius)

    place(unreal.SkyAtmosphere, "Opening sky", (0, 0, 0))
    fog = place(unreal.ExponentialHeightFog, "Opening distance mist", (0, 0, -130))
    fog_component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fog_component.set_editor_property("fog_density", .18)
    fog_component.set_editor_property("fog_height_falloff", .32)
    fog_component.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(.085,.117,.151,1))
    fog_component.set_volumetric_fog(True)

    if not levels.save_current_level():
        raise RuntimeError("Could not save the Black Dawn cinematic set.")
    unreal.log("Saved the real-time Black Dawn cinematic set and camera.")


if __name__ == "__main__":
    main()
