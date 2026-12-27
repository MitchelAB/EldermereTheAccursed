"""Dungeon-only look development. Preserve the original gameplay collision and checkpoints."""
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[1]
BENCH = "/Game/WarlockStory/Dev/VisualBenchmark"
DEST = "/Game/WarlockStory/Dev/Dungeon/Studies"


def study(folder, name):
    path = f"{DEST}/{name}"
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.filename = str(ROOT / "Assets" / folder / f"{name}.fbx")
        task.destination_path = DEST
        task.automated = True
        options = unreal.FbxImportUI()
        options.import_as_skeletal = False
        options.import_materials = False
        options.import_textures = False
        options.static_mesh_import_data.auto_generate_collision = False
        task.options = options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = unreal.load_asset(path)
    if not mesh or not unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=True):
        raise RuntimeError(path)
    return mesh


def seat_candles(placed):
    from math import atan2, degrees
    # Each anchor lies on a wall face and its normal points into the room.
    mounts = ((-390,391,178,0,-1), (-258,-341,182,0,1), (286,-220,182,-1,0),
              (718,-871,182,0,1), (-650,-871,182,0,1), (-540,871,172,0,-1),
              (352,871,172,0,-1), (871,322,168,-1,0))
    for i,(x,y,z,nx,ny) in enumerate(mounts):
        bracket = placed[f"Forged candle {i}"]
        bounds = bracket.static_mesh_component.static_mesh.get_bounds()
        direction = degrees(atan2(bounds.origin.y, bounds.origin.x))
        bracket.set_actor_rotation(unreal.Rotator(yaw=degrees(atan2(ny,nx))-direction), True)
        bracket.set_actor_location(unreal.Vector(x,y,z), False, True)
        wick = placed[f"Wick {i}"]
        wick.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Sphere"))
        wick.set_actor_scale3d(unreal.Vector(.013,.013,.042))
        wick.set_actor_location(unreal.Vector(x+16.94*nx,y+16.94*ny,z+36.7), False, True)
        placed[f"Candle bounce {i}"].set_actor_location(unreal.Vector(x+25*nx,y+25*ny,z+37), False, True)
        unreal.log(f"Candle {i} axis {direction:.2f}, wall {x},{y}")


def clear_lesson_wall(placed):
    wall_centre, wall_extent = placed["South arcade west wall"].get_actor_bounds(False)
    face = wall_centre.y + wall_extent.y
    for name in ("Staging conduit pedestal", "Tutorial trial entry"):
        actor = placed[name]
        mesh = actor.get_component_by_class(unreal.StaticMeshComponent)
        origin, extent, _ = unreal.SystemLibrary.get_component_bounds(mesh)
        location = actor.get_actor_location()
        location.y += face + 8 - (origin.y - extent.y)
        actor.set_actor_location(location, False, True)
        origin, extent, _ = unreal.SystemLibrary.get_component_bounds(mesh)
        gap = origin.y - extent.y - face
        if gap < 7.9:
            raise RuntimeError(f"{name} intersects the south arcade")
        unreal.log(f"{name} clearance {gap:.2f} cm at {location}")
    placed["Tutorial trial entry"].get_component_by_class(unreal.TextRenderComponent).set_hidden_in_game(True)


def dress(placed, place, cube):
    def surface(name):
        result = unreal.load_asset(f"{BENCH}/M_Benchmark{name}")
        if not result:
            raise RuntimeError(name)
        return result

    floor, side, cross, oak, iron, flame = map(surface, ("StoneFloor", "StoneSide", "StoneCross", "Oak", "Iron", "Lantern"))
    arch = study("DungeonDoorwayStudy", "SM_DungeonDoorwayStudy")
    sconce = study("DungeonSconceStudy", "SM_DungeonWroughtIronSconce")
    remains = study("Stage6RaiseDeadRemainsStudy", "SM_Stage6RaiseDeadForearmRemains")
    bone = unreal.load_asset("/Game/WarlockStory/Dev/ArcaneKit/M_PracticeBone")
    yaw = 90 if arch.get_bounds().box_extent.x > arch.get_bounds().box_extent.y else 0

    def detail(name, model, at, material, scale=(1, 1, 1), angle=0):
        actor = place(unreal.StaticMeshActor, name, at, angle)
        component = actor.static_mesh_component
        component.set_static_mesh(model)
        component.set_collision_profile_name("NoCollision")
        actor.set_actor_scale3d(unreal.Vector(*scale))
        for index in range(component.get_num_materials()):
            component.set_material(index, material)
        return actor

    def block(name, at, dimensions, material):
        return detail(name, cube, at, material, tuple(length / 100 for length in dimensions))

    for name in ("Neutral staging floor", "Lesson span east floor", "Lesson span north floor",
                 "Lesson span south floor", "Lesson trench recovery floor"):
        placed[name].static_mesh_component.set_material(0, floor)
    clear_lesson_wall(placed)
    for name in ("Staging key light", "Staging fill"):
        if name in placed:
            placed[name].get_component_by_class(unreal.LightComponentBase).set_editor_property("intensity", 0.0)
    for name in ("Dungeon blockout", "Gravity practice stone", "Necromancy practice remains",
                 "Lesson exit", "Beast chamber", "Escape passage", "Surface access"):
        if name in placed:
            placed[name].set_actor_hidden_in_game(True)
    bones = placed["Tutorial remains"]
    bones.set_actor_rotation(unreal.Rotator(yaw=28), False)
    bones.set_actor_location(unreal.Vector(-210, 65, 1), False, True)
    bones.static_mesh_component.set_static_mesh(remains)
    for index in range(bones.static_mesh_component.get_num_materials()):
        bones.static_mesh_component.set_material(index, bone)
    # Hide the fixture actors but retain their tested hit volumes and interaction prompts.
    placed["Staging target"].set_actor_hidden_in_game(True)
    dummy = unreal.load_asset("/Game/WarlockStory/Dev/ArcaneKit/SM_ArcaneStrawTarget")
    bounds = dummy.get_bounds()
    height = 90.0 / bounds.box_extent.z
    base = (bounds.box_extent.z - bounds.origin.z) * height
    figure = place(unreal.StaticMeshActor, "Practice manikin", (155, 0, base), 180)
    figure.static_mesh_component.set_static_mesh(dummy)
    figure.static_mesh_component.set_collision_profile_name("NoCollision")
    figure.set_actor_scale3d(unreal.Vector(height, height, height))
    for station, x, y, accent in (("Staging refill", -290, -170, iron),
                                   ("Tutorial practice drain", -305, 145, unreal.load_asset("/Game/WarlockStory/Dev/ArcaneKit/M_PracticeBlood"))):
        placed[station].set_actor_hidden_in_game(True)
        for z, width, rise, mat in ((9, 82, 18, floor), (24, 74, 12, iron), (72, 64, 84, cross),
                                    (116, 72, 10, accent), (127, 81, 12, floor), (136, 65, 6, accent)):
            block(f"{station} course {z}", (x, y, z), (width, width, rise), mat)
    grille = study("DungeonDrainGrateStudy", "SM_DungeonWroughtIronDrainGrate")
    ext = grille.get_bounds().box_extent
    centre = grille.get_bounds().origin
    thin = min(range(3), key=lambda axis: (ext.x, ext.y, ext.z)[axis])
    gate = placed["Lesson chamber exit gate"]
    mesh = next(c for c in gate.get_components_by_class(unreal.StaticMeshComponent) if c.get_name() != "BridgeDisplay")
    mesh.set_static_mesh(grille)
    rot = unreal.Rotator(pitch=90 if thin == 2 else 0, yaw=90 if thin == 1 else 0)
    factor = ((7, 116, 122), (116, 7, 122), (122, 116, 7))[thin]
    scale = unreal.Vector(factor[0]/ext.x, factor[1]/ext.y, factor[2]/ext.z)
    mesh.set_relative_scale3d(scale)
    mesh.set_editor_property("relative_rotation", rot)
    x, y, z = centre.x * scale.x, centre.y * scale.y, centre.z * scale.z
    offset = ((-x, -y, -z), (y, -x, -z), (z, -y, -x))[thin]
    mesh.set_editor_property("relative_location", unreal.Vector(*offset))
    mesh.set_material(0, iron)
    block("Vault ceiling", (0, 0, 461), (1800, 1800, 30), floor)
    for y in (-885, 885, 405, -355):
        block(f"High course {y}", (0, y, 364), (1770, 28, 192), side)
    for x in (-885, 300, 885):
        block(f"Clerestory {x}", (x, 0, 360), (28, 1770 if x != 300 else 750, 185), cross)
    for x in (-760, -490, -180, 130, 440, 750):
        block(f"Vault tie {x}", (x, 0, 424), (24, 1740, 36), iron)
        for y in (-325, 375):
            if x in (-760, 440) or (x == 130 and y == -325):
                continue
            block(f"Stone pier {x} {y}", (x, y, 200), (40, 35, 400), floor)
            for z, width, height in ((15, 57, 30), (41, 48, 15), (321, 47, 12), (342, 56, 30), (364, 64, 12)):
                block(f"Capital {x} {y} {z}", (x, y, z), (width, width, height), floor)
    for i, (x, y, rotation) in enumerate(((274, 169, 0), (-785, 385, 90), (635, 630, 0),
                                           (272, -148, 0), (-520, -334, 90), (-188, 383, 90))):
        detail(f"Pointed archivolt {i}", arch, (x, y, 0), side if rotation else cross,
               (1.55, 1.55, 1.38), yaw + rotation)
    for i, (x, y, z) in enumerate(((-490, 340, 178), (-185, -291, 182), (248, -208, 182),
                                  (745, -800, 182), (-650, -796, 182), (-540, 772, 172),
                                  (352, 771, 172), (765, 322, 168))):
        detail(f"Forged candle {i}", sconce, (x, y, z), iron)
        detail(f"Wick {i}", cube, (x, y, z + 36), flame, (0.018, 0.018, 0.055))
        lamp = place(unreal.PointLight, f"Candle bounce {i}", (x-30, y, z + 36))
        light = lamp.get_component_by_class(unreal.PointLightComponent)
        light.set_mobility(unreal.ComponentMobility.MOVABLE)
        light.set_editor_property("light_color", unreal.Color(r=255, g=174, b=103, a=255))
        light.set_editor_property("intensity", 39.0)
        light.set_editor_property("attenuation_radius", 500.0)
        light.set_editor_property("cast_shadows", i in (1, 2))
    seat_candles({a.get_actor_label(): a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()})
    for x, y in ((-335, 90), (488, 157), (40, -640), (-80, 615), (1160, 630)):
        light = place(unreal.PointLight, f"Vault light {x}", (x, y, 364)).get_component_by_class(unreal.PointLightComponent)
        light.set_mobility(unreal.ComponentMobility.MOVABLE)
        light.set_editor_property("light_color", unreal.Color(r=157, g=187, b=220, a=255))
        light.set_editor_property("intensity", 74.0)
        light.set_editor_property("attenuation_radius", 810.0)
        light.set_editor_property("cast_shadows", False)
    grading = place(unreal.PostProcessVolume, "Crypt exposure", (0, 0, 0))
    grading.set_editor_property("unbound", True)
    post = grading.get_editor_property("settings")
    for field, value in (("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL),
                         ("auto_exposure_apply_physical_camera_exposure", False),
                         ("auto_exposure_bias", -1.65), ("bloom_intensity", 0.14)):
        post.set_editor_property(f"override_{field}", True)
        post.set_editor_property(field, value)
    grading.set_editor_property("settings", post)
