"""Import the Blender kit and create the isolated arcane development level once."""

from pathlib import Path

import unreal


MAP = "/Game/WarlockStory/Maps/L_ArcaneTestingGrounds"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"
SOURCE = Path(__file__).resolve().parents[1] / "Assets" / "ArcanePrototype" / "FBX"
MESHES = (
    "Wall", "RuinedWall", "Floor", "Pillar", "Ogive", "Altar", "TrainingDummy", "Debris", "Projectile",
)


def make_material(name, color, glow=False):
    current = unreal.load_asset(f"{KIT}/{name}") if unreal.EditorAssetLibrary.does_asset_exist(f"{KIT}/{name}") else None
    if current:
        return current
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, KIT, unreal.Material, unreal.MaterialFactoryNew()
    )
    if not material:
        raise RuntimeError(f"Could not create {name}.")
    graph = unreal.MaterialEditingLibrary
    expression = graph.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -280, 0)
    expression.set_editor_property("constant", unreal.LinearColor(*color, 1.0))
    field = unreal.MaterialProperty.MP_EMISSIVE_COLOR if glow else unreal.MaterialProperty.MP_BASE_COLOR
    if glow:
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    if not graph.connect_material_property(expression, "", field):
        raise RuntimeError(f"Could not connect {name}.")
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError(f"Could not save {name}.")
    return material


def import_meshes():
    meshes = {}
    stone = make_material("M_ArcaneBasalt", (0.075, 0.085, 0.11))
    weathered = make_material("M_ArcaneWeathered", (0.035, 0.044, 0.055))
    trim = make_material("M_ArcaneTrim", (0.14, 0.112, 0.085))
    iron = make_material("M_ArcaneIron", (0.095, 0.067, 0.041))
    rune = make_material("M_ArcaneRune", (0.90, 0.28, 1.65), glow=True)
    materials = {"basalt": stone, "weathered": weathered, "trim": trim, "iron": iron, "rune": rune}
    for suffix in MESHES:
        name = f"SM_Arcane{suffix}"
        path = f"{KIT}/{name}"
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            meshes[suffix] = unreal.load_asset(path)
            continue
        source = SOURCE / f"{name}.fbx"
        if not source.is_file():
            raise RuntimeError(f"Generate the Blender kit first. Missing {source}.")
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(source))
        task.set_editor_property("destination_path", KIT)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", False)
        options = unreal.FbxImportUI()
        options.set_editor_property("import_mesh", True)
        options.set_editor_property("import_as_skeletal", False)
        options.set_editor_property("import_materials", False)
        options.set_editor_property("import_textures", False)
        options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
        options.get_editor_property("static_mesh_import_data").set_editor_property(
            "auto_generate_collision", suffix not in ("Ogive", "Projectile")
        )
        task.set_editor_property("options", options)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        mesh = unreal.load_asset(path)
        if not mesh:
            raise RuntimeError(f"Could not import {path}.")
        for index, slot in enumerate(mesh.get_editor_property("static_materials")):
            slot_name = str(slot.get_editor_property("material_slot_name")).lower()
            mesh.set_material(index, materials.get(slot_name, stone))
        if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
            raise RuntimeError(f"Could not save {path}.")
        meshes[suffix] = mesh
        unreal.log(f"Arcane kit imported {name}, world size {mesh.get_bounds().box_extent * 2.0}.")
    extent = meshes["Floor"].get_bounds().box_extent
    if not (195.0 < extent.x < 205.0 and 195.0 < extent.y < 205.0):
        raise RuntimeError(f"Expected a 4m square floor module. Unreal imported half-extents {extent}.")
    return meshes


def create_level(meshes):
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        if not levels.load_level(MAP):
            raise RuntimeError(f"Could not load {MAP}.")
        existing = actors.get_all_level_actors()
        if any(actor.actor_has_tag("ArcaneGeneratedLevel") for actor in existing):
            unreal.log(f"Preserving existing {MAP}.")
            return
        if existing:
            raise RuntimeError(f"{MAP} already contains actors. Preserve the existing map.")
    elif not levels.new_level(MAP):
        raise RuntimeError(f"Could not create {MAP}.")

    def place(kind, label, position, yaw=0.0, tags=()):
        actor = actors.spawn_actor_from_class(kind, unreal.Vector(*position), unreal.Rotator(yaw=yaw))
        if not actor:
            raise RuntimeError(f"Could not place {label}.")
        actor.set_actor_label(label)
        if tags:
            actor.set_editor_property("tags", [unreal.Name(tag) for tag in tags])
        return actor

    def prop(mesh_id, label, position, yaw=0.0, scale=(1.0, 1.0, 1.0), physics=False):
        actor_class = unreal.WarlockStoryArcanePhysicsProp if physics else unreal.StaticMeshActor
        actor = place(actor_class, label, position, yaw)
        component = actor.get_editor_property("static_mesh_component")
        component.set_static_mesh(meshes[mesh_id])
        component.set_collision_profile_name("NoCollision" if mesh_id in ("Ogive", "Projectile") else "BlockAll")
        actor.set_actor_scale3d(unreal.Vector(*scale))
        if physics:
            component.set_mobility(unreal.ComponentMobility.MOVABLE)
            component.set_collision_profile_name("PhysicsActor")
            component.set_simulate_physics(True)
        return actor

    def light(label, position, color, intensity, radius):
        actor = place(unreal.PointLight, label, position)
        component = actor.get_component_by_class(unreal.PointLightComponent)
        component.set_mobility(unreal.ComponentMobility.MOVABLE)
        component.set_editor_property("light_color", unreal.Color(*color, 255))
        component.set_editor_property("intensity", intensity)
        component.set_editor_property("attenuation_radius", radius)
        component.set_editor_property("cast_shadows", False)

    place(unreal.PlayerStart, "Courtyard arrival", (0, -580, 105), yaw=90, tags=("ArcaneGeneratedLevel",))
    place(unreal.PlayerStart, "Co-op courtyard arrival", (130, -580, 105), yaw=90)
    for x in range(-2000, 2401, 400):
        for y in range(-800, 801, 400):
            prop("Floor", "Stone paving", (x, y, 0))

    for x in (-400, 0, 400):
        for y in (-975, 975):
            prop("RuinedWall", "Broken courtyard enclosure", (x, y, 0), yaw=180 if y < 0 else 0)
    for x in (-575, 575):
        for y in (-690, 690):
            prop("Pillar", "Courtyard pier", (x, y, 0))
    prop("Ogive", "Ritual gateway", (800, 0, 0), 90)
    prop("Ogive", "Dungeon gateway", (-800, 0, 0), 90)

    for x in (1000, 1400, 1800, 2200, -1000, -1400, -1800, -2200):
        for y in (-600, 600):
            prop("Wall", "Chamber enclosure", (x, y, 0), scale=(1.0, 1.0, 1.6))
        for y in (-400, 0, 400):
            prop("Floor", "Vault ceiling", (x, y, 540), scale=(1.0, 1.0, 1.0))
    for x in (-2190, 2390):
        for y in (-400, 0, 400):
            prop("Wall", "Chamber end wall", (x, y, 0), 90, (1.0, 1.0, 1.6))
    for x in (-800, 800):
        for y in (-410, 410):
            prop("Wall", "Gateway flanking wall", (x, y, 0), 90, (0.8, 1.0, 1.6))

    prop("Altar", "Ritual altar", (2020, 0, 0), 90)
    for y in (-320, 320):
        prop("Pillar", "Ritual chamber pier", (1650, y, 0))
        prop("Debris", "Ritual anchor", (1900, y, 135), 20, (0.65, 0.65, 1.4))
    for index, x in enumerate((-1120, -1450, -1780)):
        prop("RuinedWall", "Dungeon obstacle", (x, -230 if index % 2 else 225, 0), 90, (0.45, 1.0, 0.43))
    for index in range(4):
        prop("Debris", "Gravity test stone", (-960 - index * 120, -300, 80), index * 36, physics=True)

    for label, position, patrol in (
        ("Stationary courtyard target", (-240, 450, 92), (0, 0, 0)),
        ("Moving courtyard target", (215, 375, 92), (140, 0, 0)),
        ("Summon and ultimate practice target", (1720, 200, 92), (0, 0, 0)),
        ("Dungeon target", (-1900, -200, 92), (0, 0, 0)),
    ):
        target = place(unreal.WarlockStoryTargetDummy, label, position)
        target.set_editor_property("patrol_offset", unreal.Vector(*patrol))
        body = target.get_component_by_class(unreal.StaticMeshComponent)
        body.set_static_mesh(meshes["TrainingDummy"])
        body.set_relative_scale3d(unreal.Vector(1.0, 1.0, 1.0))
        body.set_editor_property("relative_location", unreal.Vector(0.0, 0.0, -92.0))
    place(unreal.TargetPoint, "Courtyard enemy spawn marker", (400, 480, 100), tags=("ArcaneEnemySpawn",))
    place(unreal.TargetPoint, "Dungeon enemy spawn marker", (-1870, 260, 100), tags=("ArcaneEnemySpawn",))
    place(unreal.TargetPoint, "Ritual summon test marker", (1420, -230, 100), tags=("ArcaneSummonSpawn",))

    bounds = place(unreal.NavMeshBoundsVolume, "Arcane enemy navigation bounds", (0, 0, 240))
    _, extent = bounds.get_actor_bounds(False)
    if min(extent.x, extent.y, extent.z) <= 0:
        raise RuntimeError("The Arcane navigation volume has no brush bounds.")
    bounds.set_actor_scale3d(unreal.Vector(2500.0 / extent.x, 980.0 / extent.y, 360.0 / extent.z))

    light("Courtyard ember", (-340, 580, 260), (255, 163, 112), 3300.0, 850.0)
    light("Ritual violet", (1860, 10, 245), (168, 101, 255), 5600.0, 880.0)
    light("Ritual threshold", (1120, -380, 220), (230, 133, 99), 2800.0, 620.0)
    light("Dungeon entrance lantern", (-1000, 290, 240), (255, 174, 116), 2900.0, 640.0)
    light("Dungeon cold light", (-1830, -100, 240), (94, 160, 202), 4300.0, 750.0)
    directional = place(unreal.DirectionalLight, "Cold moonlight", (0, 0, 650))
    directional.set_actor_rotation(unreal.Rotator(pitch=-45.0, yaw=-30.0), False)
    directional.get_component_by_class(unreal.DirectionalLightComponent).set_editor_property("intensity", 0.65)
    sky = place(unreal.SkyLight, "Courtyard sky fill", (0, 0, 400))
    sky_component = sky.get_component_by_class(unreal.SkyLightComponent)
    sky_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky_component.set_editor_property("intensity", 0.4)
    sky_component.set_editor_property("real_time_capture", True)
    place(unreal.SkyAtmosphere, "Night sky atmosphere", (0, 0, 0))
    fog = place(unreal.ExponentialHeightFog, "Arcane ground mist", (0, 0, 0))
    fog.get_component_by_class(unreal.ExponentialHeightFogComponent).set_editor_property("fog_density", 0.027)

    if not levels.save_current_level():
        raise RuntimeError(f"Could not save {MAP}.")
    unreal.log(f"Arcane courtyard, ritual chamber, and dungeon saved to {MAP}.")


if __name__ == "__main__":
    create_level(import_meshes())
