"""Standalone, non-canon dusk watch rehearsal. Distances in cm."""
import unreal as u

levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
level = "/Game/WarlockStory/Dev/Opening/L_Awakening"
if u.EditorAssetLibrary.does_asset_exist(level):
    assert levels.load_level(level)
    for actor in actors.get_all_level_actors():
        if actor.get_actor_label().startswith("Watch_"):
            actors.destroy_actor(actor)
else:
    assert levels.new_level(level)
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property("default_game_mode", u.WarlockStoryCampaignGameMode.static_class())
dev = "/Game/WarlockStory/Dev/"
kit = dev + "ArcaneKit/SM_Arcane"


def spawn(kind, xyz, tag="", yaw=0):
    a = actors.spawn_actor_from_class(kind, u.Vector(*xyz), u.Rotator(yaw=yaw))
    a.set_actor_label("Watch_" + (tag or a.get_name()))
    if tag:
        a.set_editor_property("tags", [tag])
    return a


def mesh(asset, xyz, dims, tag="", yaw=0, solid=False, material=""):
    a = spawn(u.StaticMeshActor, xyz, tag, yaw)
    c = a.static_mesh_component
    if tag:
        c.set_mobility(u.ComponentMobility.MOVABLE)
    m = u.load_asset(asset)
    if not m:
        raise RuntimeError(asset)
    c.set_static_mesh(m)
    c.set_collision_profile_name("BlockAll" if solid else "NoCollision")
    if material:
        c.set_material(0, u.load_asset(dev + "VisualBenchmark/M_" + material))
    b = m.get_bounds().box_extent
    a.set_actor_scale3d(u.Vector(*(v / (2 * e) for v, e in zip(dims, (b.x,b.y,b.z)))))
    center, _ = a.get_actor_bounds(False)
    a.set_actor_location(a.get_actor_location() + (u.Vector(*xyz) - center), False, True)
    return a


def lamp(xyz, intensity, color, radius, tag=""):
    a = spawn(u.PointLight, xyz, tag)
    c = a.get_component_by_class(u.PointLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity", intensity)
    c.set_editor_property("attenuation_radius", radius)
    c.set_light_color(u.LinearColor(*color, 1))
    c.set_cast_shadows(False)


cube = "/Engine/BasicShapes/Cube"
fire = "/Game/WarlockStory/UI/CampaignSetup/SM_TitleBrazier"
spawn(u.PlayerStart, (-700, 0, 100))
mesh(cube, (0,0,-15), (1800,740,30), "TrapFloor", solid=True, material="VigilFloor")
for side in (-1,1):
    for y in range(-300,301,200):
        for z in (140,420):
            mesh(cube, (side*920,y,z), (48,200,280), solid=True, material="BenchmarkStoneCross")
    mesh(cube, (0,side*378,40), (1800,32,1200), solid=True, material="BenchmarkStoneSide")
    for x in range(-800,801,400):
        mesh(kit+"Pillar", (x,side*314,260), (86,86,520), solid=True)
        mesh(kit+"Ogive", (x,side*319,252), (360,56,504))
    for x in (-536,548):
        mesh(fire, (x,side*256,69), (82,82,138))
        lamp((x,side*236,162), 39, (1,.36,.095), 510)
mesh(dev+"VisualBenchmark/SM_BenchmarkTimberDoor", (883,0,173), (264,32,346), yaw=90)
mesh(fire, (65,-95,65), (82,82,130), "Hearth", solid=True)
figure = mesh(dev+"Dungeon/Studies/SM_GraveServant", (752,55,94), (50,80,188), "Stranger", yaw=180)
body = figure.static_mesh_component
for index, slot in enumerate(body.get_material_slot_names()):
    if str(slot) in ("GraveBone", "GraveEyes"):
        body.set_material(index, u.load_asset(dev + "Dungeon/Studies/M_GraveShadow"))
lamp((70,-92,149), 0, (1,.32,.065), 590, "Embers")
lamp((90,0,470), 66, (.38,.55,1), 1250)
lamp((770,0,300), 43, (.36,.56,1), 610)
spawn(u.SkyAtmosphere,(0,0,0))
sun = spawn(u.DirectionalLight,(0,0,600))
sun.set_actor_rotation(u.Rotator(pitch=-9,yaw=140),False)
sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sun.light_component.set_editor_property("intensity",1.1)
spawn(u.ExponentialHeightFog,(0,0,0))
grading = spawn(u.PostProcessVolume,(0,0,0))
grading.set_editor_property("unbound", True)
post = grading.get_editor_property("settings")
for field, value in (("auto_exposure_method", u.AutoExposureMethod.AEM_MANUAL),
                     ("auto_exposure_apply_physical_camera_exposure", False),
                     ("auto_exposure_bias", -1.65), ("bloom_intensity", 0.14)):
    post.set_editor_property(f"override_{field}", True)
    post.set_editor_property(field, value)
grading.set_editor_property("settings", post)
assert levels.save_current_level()
