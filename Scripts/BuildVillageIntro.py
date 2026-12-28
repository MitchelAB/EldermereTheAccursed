"""Temporary Valemere encounter blockouts. Only authors new L_Intro levels."""
import unreal as u
from pathlib import Path
import sys,random
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import imported,DEST,load,BENCH
import VillageSurfaces

levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
lib=u.EditorAssetLibrary
folder="/Game/WarlockStory/Dev/Villages/"
mats=VillageSurfaces.create()
cottage=imported("VillageKit","SM_WatchCottage",True)
fence=imported("VillageKit","SM_WattleFence",True)
person=load("/Game/WarlockStory/Dev/Dungeon/Studies/SM_GraveServant")
cube=load("/Engine/BasicShapes/Cube")
rock=load(DEST+"/SM_SlateOutcrop")
fir=load(DEST+"/SM_TarnFir")
grass=load(DEST+"/M_HighlandRoad")
slate=load(DEST+"/M_HighlandSlate")
bark=load(DEST+"/M_HighlandBark")
boards=mats["Timber"]


def spawn(kind,xyz,tag="",yaw=0):
    a=actors.spawn_actor_from_class(kind,u.Vector(*xyz),u.Rotator(yaw=yaw))
    if tag:
        a.set_editor_property("tags",[tag])
        a.set_actor_label(tag)
    return a


def prop(model,xyz,s=1,yaw=0,mat=None,solid=False,tag="",movable=False):
    a=spawn(u.StaticMeshActor,xyz,tag,yaw)
    c=a.static_mesh_component
    if movable:
        c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_static_mesh(model)
    c.set_collision_profile_name("BlockAll" if solid else "NoCollision")
    if mat:
        for i,name in enumerate(c.get_material_slot_names()):
            c.set_material(i,mat[str(name)] if isinstance(mat,dict) else mat)
    a.set_actor_scale3d(u.Vector(*(s if isinstance(s,tuple) else (s,s,s))))
    return a


def figure(x,y,tag):
    a=prop(person,(x,y,0),yaw=180,tag=tag,movable=True)
    c=a.static_mesh_component
    for i,key in enumerate(c.get_material_slot_names()):
        if str(key) in ("GraveBone","GraveEyes"):
            c.set_material(i,load("/Game/WarlockStory/Dev/Dungeon/Studies/M_GraveShadow"))
        if str(key)=="GraveSash" and tag=="Companion":
            c.set_material(i,mats["Plaster"])
    h=person.get_bounds().box_extent.z
    a.set_actor_scale3d(u.Vector(89/h,89/h,89/h))
    mid,size=a.get_actor_bounds(False)
    a.add_actor_world_offset(u.Vector(0,0,size.z-mid.z),False,True)
    return a


def animate(seq,a,keys):
    binding=seq.add_possessable(a)
    track=binding.add_track(u.MovieScene3DTransformTrack)
    section=track.add_section()
    section.set_range(0,300)
    section.set_completion_mode(u.MovieSceneCompletionMode.KEEP_STATE)
    channels=section.get_all_channels()
    for frame,xx,yy,zz,pitch,yaw in keys:
        for i,v in enumerate([xx,yy,zz,0,pitch,yaw]):
            channels[i].add_key(u.FrameNumber(frame),float(v),interpolation=u.MovieSceneKeyInterpolation.LINEAR)


def cutscene(name,comp,thief,cam):
    asset="LS_Robbery_"+name
    seq=u.AssetToolsHelpers.get_asset_tools().create_asset(asset,folder.rstrip("/"),u.LevelSequence,u.LevelSequenceFactoryNew())
    seq.set_display_rate(u.FrameRate(30,1))
    seq.set_playback_start(0)
    seq.set_playback_end(300)
    a,b=comp.get_actor_location().z,thief.get_actor_location().z
    animate(seq,comp,[(0,4330,-85,a,0,20),(55,4310,-85,a,0,20),(69,4290,-110,a,16,50),
                      (86,4240,-115,a+25,85,40),(299,4240,-115,a+25,85,40)])
    animate(seq,thief,[(0,4720,80,b,0,200),(47,4440,-25,b,0,207),(61,4390,-60,b,-23,200),
                       (79,4440,-34,b,0,179),(138,4255,25,b,-9,176),(158,4240,18,b,-12,175),
                       (175,4620,90,b+90,59,177),(194,4720,100,b+28,86,180),(299,4720,100,b+28,86,180)])
    animate(seq,cam,[(0,4050,0,162,-5,0),(48,4130,112,150,-6,-31),(82,4150,100,132,-19,-37),
                     (116,4060,0,157,0,2),(157,4060,0,153,0,6),(169,4025,0,149,3,4),
                     (217,4000,12,156,-8,6),(256,4040,6,140,-22,-10),(299,4050,0,160,-6,0)])
    if not lib.save_loaded_asset(seq,False): raise RuntimeError(asset)


def build(name):
    level=folder+"L_Intro_"+name
    if lib.does_asset_exist(level):
        if lib.does_asset_exist(folder+"LS_Robbery_"+name):
            u.log("Preserving "+level)
            return
        if not levels.load_level(level): raise RuntimeError(level)
        by={a.get_actor_label():a for a in actors.get_all_level_actors()}
        cutscene(name,by["Companion"],by["Attacker"],by["SceneCamera"])
        return
    assert levels.new_level(level)
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode",u.WarlockStoryCampaignGameMode.static_class())
    wet=name=="Mistwood"
    stone=name=="Stonebrook"
    rng=random.Random(257)
    spawn(u.PlayerStart,(0,0,110))
    prop(cube,(2200,0,-60),(80,90,1.2),mat=grass,solid=True)
    prop(cube,(6540,0,-40),(6.8,90,.8),mat=boards if wet else grass,solid=True,tag="FallFloor",movable=True)
    prop(cube,(7380,0,-60),(10,90,1.2),mat=grass,solid=True)
    for side in (-1,1):
        for x in (-740,300,1390):
            y=side*rng.randint(864,981)
            if wet or stone:
                prop(cube,(x,y,47),(8.4,6.8,.95),mat=boards if wet else slate,solid=True)
            prop(cottage,(x,y,94 if wet or stone else 0),yaw=180 if side>0 else 0,
                 mat=dict(VillageOak=boards,VillageReed=mats["Thatch"],VillageLime=mats["Stone" if stone else "Plaster"],
                          VillageStone=mats["Stone"],VillageShadow=mats["Iron"]),solid=True)
            prop(fence,(x-210,side*477,0),mat=boards,solid=True)
        for j in range(56):
            x=rng.uniform(-1480,7850)
            y=side*rng.uniform(1350 if x<1900 else 440,3200)
            prop(fir,(x,y,-36),rng.uniform(.72,1.54),rng.uniform(0,360),
                dict(TarnBark=bark,TarnNeedles=load(DEST+"/M_HighlandFirNeedles"),TarnTips=load(DEST+"/M_HighlandFirSilver")))
        for x in range(2070,7400,340):
            prop(rock,(x,side*rng.randint(495,705),-80),rng.uniform(1.5,2.3) if stone else rng.uniform(.6,1.05),rng.uniform(0,360),slate)
        prop(cube,(4100,side*535,136),(46,.2,3),solid=True).set_actor_hidden_in_game(True)
        if wet:
            prop(cube,(4120,side*1830,4),(46,28,.08),mat=load(DEST+"/M_HighlandTarn"))
            for j in range(8):
                prop(cube,(4510,side*(434+j*84),60+j*3),(2.4,.73,.19),yaw=rng.uniform(-6,6),mat=boards)
    for x in range(-1200,6200,400):
        prop(cube,(x,0,0),(4,3.6,.035),mat=boards if wet else load(BENCH+"/M_VigilFloor"))
    for i,xy in enumerate(((1320,-90),(2240,82),(3180,45),(4330,-85))):
        spawn(u.TargetPoint,(*xy,0),"Trail"+str(i))
    for key,x in (("Ambush",4050),("Collapse",6450)):
        trigger=spawn(u.TriggerBox,(x,0,130),key)
        trigger.get_component_by_class(u.BoxComponent).set_box_extent(u.Vector(175,520,260))
    comp=figure(610,-65,"Companion")
    thief=figure(4720,80,"Attacker")
    cam=spawn(u.CameraActor,(4050,0,162),"SceneCamera")
    light=spawn(u.PointLight,(4240,0,205),"BurstLamp").get_component_by_class(u.PointLightComponent)
    light.set_mobility(u.ComponentMobility.MOVABLE)
    light.set_editor_property("intensity",0.)
    light.set_cast_shadows(False)
    spawn(u.SkyAtmosphere,(0,0,0))
    sun=spawn(u.DirectionalLight,(0,0,1800))
    sun.set_actor_rotation(u.Rotator(pitch=-23,yaw=55),False)
    sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
    sun.light_component.set_editor_property("intensity",4.)
    sun.light_component.set_light_color(u.LinearColor(1,.78,.52,1))
    sky=spawn(u.SkyLight,(0,0,450))
    sky.get_component_by_class(u.SkyLightComponent).set_mobility(u.ComponentMobility.MOVABLE)
    fog=spawn(u.ExponentialHeightFog,(0,0,100))
    fog.get_component_by_class(u.ExponentialHeightFogComponent).set_editor_property("fog_density",.075 if wet else .036)
    pp=spawn(u.PostProcessVolume,(0,0,0))
    pp.set_editor_property("unbound",True)
    post=pp.get_editor_property("settings")
    for field,val in (("auto_exposure_method",u.AutoExposureMethod.AEM_MANUAL),("auto_exposure_apply_physical_camera_exposure",False),("auto_exposure_bias",-.85)):
        post.set_editor_property("override_"+field,True)
        post.set_editor_property(field,val)
    pp.set_editor_property("settings",post)
    assert levels.save_current_level()
    cutscene(name,comp,thief,cam)


def lighting(name):
    if not levels.load_level(folder+"L_Intro_"+name): raise RuntimeError(name)
    placed={a.get_actor_label():a for a in actors.get_all_level_actors()}
    for a in list(placed.values()):
        if isinstance(a,u.PostProcessVolume):
            post=a.get_editor_property("settings")
            post.set_editor_property("auto_exposure_bias",.44)
            a.set_editor_property("settings",post)
        if isinstance(a,u.DirectionalLight):
            a.set_actor_rotation(u.Rotator(pitch=-47,yaw=22),False)
            a.light_component.set_editor_property("intensity",5.0)
        if isinstance(a,u.SkyLight):
            a.get_component_by_class(u.SkyLightComponent).set_editor_property("intensity",2.5)
    for i,(x,y,z,colour,power) in enumerate([
            (280,-60,360,(1,.75,.47),135),(1370,24,395,(.98,.66,.35),145),
            (2880,30,410,(.51,.63,1),95),(4080,-160,305,(1,.73,.46),86),
            (4590,210,290,(.46,.57,1),108),(5950,45,415,(.96,.71,.39),99),
            (7020,0,390,(1,.65,.29),147)]):
        key="Path fill "+str(i)
        actor=placed.get(key) or spawn(u.PointLight,(x,y,z),key)
        c=actor.get_component_by_class(u.PointLightComponent)
        c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_editor_property("intensity",power)
        c.set_editor_property("attenuation_radius",910.)
        c.set_light_color(u.LinearColor(*colour,1))
        c.set_cast_shadows(False)
    # A provisional place of work at the entrance to each household path.
    if "Worktable" not in placed:
        prop(cube,(137,-128,88),(1.23,.78,.09),mat=boards,solid=True,tag="Worktable")
        for x in (91,183):
            for y in (-157,-99):
                prop(cube,(x,y,43),(.1,.1,.86),mat=boards,solid=True)
        for i in range(5):
            prop(cube,(122+i*7,-124,99+i*3),(.53,.11,.065),yaw=i*9,mat=bark)
        prop(fence,(1800,-260,0),yaw=46,mat=boards)
        prop(fence,(1800,260,0),yaw=-46,mat=boards)
    assert levels.save_current_level()


build("Briarhaven")
lighting("Briarhaven")
if "VillageVariants" in u.SystemLibrary.get_command_line():
    build("Stonebrook")
    build("Mistwood")
    lighting("Stonebrook")
    lighting("Mistwood")
