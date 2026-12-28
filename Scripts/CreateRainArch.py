"""Regenerate only tagged props in the isolated, non-canon rain court."""
import random, sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST, STUDIES, BENCH, load, LIB
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
path=BENCH+"/L_RainArch"
assert levels.load_level(path) if LIB.does_asset_exist(path) else levels.new_level(path)
tag="RainArchLayout"
for a in actors.get_all_level_actors():
    if a.actor_has_tag(tag):
        assert actors.destroy_actor(a)
rng=random.Random(410)
def place(cls,name,pos,yaw=0,pitch=0):
    a=actors.spawn_actor_from_class(cls,u.Vector(*pos),u.Rotator(yaw=yaw,pitch=pitch))
    a.set_actor_label(name)
    a.set_editor_property("tags",[tag])
    return a
def prop(model,pos,scale,mat=None,yaw=0,solid=False,hidden=False):
    a=place(u.StaticMeshActor,model.get_name(),pos,yaw)
    c=a.static_mesh_component
    c.set_static_mesh(model)
    c.set_collision_profile_name("BlockAll" if solid else "NoCollision")
    if hidden:
        a.set_actor_hidden_in_game(True)
        c.set_cast_shadow(False)
    if mat:
        for i,k in enumerate(c.get_material_slot_names()):
            c.set_material(i,mat[str(k)] if isinstance(mat,dict) else mat)
    a.set_actor_scale3d(u.Vector(*(scale if isinstance(scale,tuple) else (scale,)*3)))
    return c
def high(name):
    return load(DEST+"/"+name)
cube=load("/Engine/BasicShapes/Cube")
rock=high("SM_SlateOutcrop")
slate=high("M_HighlandSlate")
pave=load(BENCH+"/M_VigilFloor")
stone=load(BENCH+"/M_VigilCross")
fir=high("SM_TarnFir")
bark=high("M_HighlandBark")
needles=dict(TarnBark=bark,TarnNeedles=high("M_HighlandFirNeedles"),TarnTips=high("M_HighlandFirSilver"))
place(u.PlayerStart,"Court entrance",(-180,0,100))
prop(load("/Engine/BasicShapes/Sphere"),(0,0,0),800,high("M_HighlandClouds")).set_cast_shadow(False)
prop(cube,(505,0,-60),(25,11,1),high("M_HighlandRoad"),solid=True)
# A single continuous moving surface carries the reflections out to the mist.
prop(load("/Engine/BasicShapes/Plane"),(505,0,0),(580,580,1),high("M_HighlandTarn"))
prop(load(BENCH+"/SM_RainArch"),(850,0,-4),1)
for sign in [-1,1]:
    prop(cube,(850,sign*218,150),(1.32,1.46,3.1),solid=True,hidden=True)
    prop(cube,(850,sign*353,60),(.8,1.3,1.3),solid=True,hidden=True)
    prop(cube,(505,sign*530,550),(26,1,12),solid=True,hidden=True)
for x in [-720,1730]:
    prop(cube,(x,0,550),(1,12,12),solid=True,hidden=True)
# Shattered low causeway, stepping stones just above the water.
for i in range(-7,18):
    for j in range(-4,5):
        if 0<=i<=7 and abs(j)<2 or rng.random()<.15: continue
        h=rng.uniform(-1,5)
        prop(cube,(i*95,j*79+(i%2)*18,h-12),(.93,.765,.24),pave,rng.uniform(-1.3,1.3),True)
# Carved backstop under the opening, dressed with a reused lancet.
slots=dict(ReliefStone=stone,ReliefTrim=pave,ReliefIron=load(STUDIES+"M_GraveIron"),
           ReliefShade=load(STUDIES+"M_GraveShadow"),ReliefGlass=load("/Game/WarlockStory/Campaign/Opening/M_EverlightAmber"))
prop(cube,(1230,0,99),(.78,1.44,2.2),stone,solid=True)
for h,w in [(10,1.61),(31,1.45),(205,1.43),(218,1.58)]:
    prop(cube,(1230,0,h),(w*.77,w,.14),pave,solid=True)
prop(high("SM_LancetRelief"),(1190,0,0),.738,slots,90)
oak=high("SM_WindOakA")
# Preserve a narrow wooded frame and leave open sightlines over all four banks.
for x,y,s in [(694,-457,.74),(1160,-446,.92),(1545,-396,.68),
              (921,432,1.13),(1383,446,.88),(1640,324,.72),(-550,431,.67)]:
    prop(fir,(x,y,-20),s,needles,rng.randrange(360))
for x,y,s in [(541,-439,.65),(1040,451,.84),(-538,-430,.53)]:
    prop(oak,(x,y,-19),s,bark,rng.randrange(360))
for i in range(160):
    x=rng.uniform(-700,1900)
    y=rng.choice([-1,1])*rng.uniform(270,541)
    s=rng.uniform(.12,.83)*(abs(y)/700)**2
    prop(rock,(x,y,-12-s*36),(s,s,s*rng.uniform(.6,1.7)),slate,rng.randrange(360))
for i in range(95):
    x=rng.uniform(-140,1500)
    y=rng.choice([-1,1])*rng.uniform(96,250)
    s=rng.uniform(.02,.14)
    prop(rock,(x,y,-4),(s,s,s*.75),slate,rng.randrange(360))
def lamp(pos,radius,power):
    c=place(u.PointLight,"Candle pool",pos).get_component_by_class(u.PointLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity",power)
    c.set_editor_property("attenuation_radius",radius)
    c.set_light_color(u.LinearColor(1,.32,.085,1))
    c.set_cast_shadows(False)

for x,y,h in [(698,-224,150),(663,250,115)]:
    prop(cube,(x,y,h*.5-5),(.74,.74,(h+10)*.01),stone,solid=True)
    prop(cube,(x,y,h),(.85,.85,.12),pave,solid=True)
    prop(high("SM_IronLantern"),(x-37,y,h-75),1,slots,90)
    lamp((x-78,y,h-48),310,14)
for label,yaw,pitch,energy,tint,shadows in (
    ("Break in cloud",145,-26,2.8,(248,232,201),True),
    ("Cool sky",-25,-43,1.38,(151,181,208),False)):
    sun=place(u.DirectionalLight,label,(0,0,1450),yaw,pitch).get_component_by_class(u.DirectionalLightComponent)
    sun.set_mobility(u.ComponentMobility.MOVABLE)
    sun.set_editor_property("intensity",energy)
    sun.set_editor_property("cast_shadows",shadows)
    sun.set_editor_property("light_color",u.Color(*tint,255))
    sun.set_editor_property("forward_shading_priority",int(shadows))
fog=place(u.ExponentialHeightFog,"Woodland mist",(0,0,10)).get_component_by_class(u.ExponentialHeightFogComponent)
fog.set_editor_property("fog_density",.43)
fog.set_editor_property("fog_height_falloff",.72)
fog.set_editor_property("fog_inscattering_luminance",u.LinearColor(.092,.166,.196,1))
fog.set_editor_property("start_distance",420.)
fog.set_editor_property("volumetric_fog_distance",9500.)
fog.set_volumetric_fog(True)
grade=place(u.PostProcessVolume,"Rain court",(0,0,0))
grade.set_editor_property("unbound",True)
post=grade.get_editor_property("settings")
for k,v in (("auto_exposure_method",u.AutoExposureMethod.AEM_MANUAL),
            ("auto_exposure_apply_physical_camera_exposure",False),("auto_exposure_bias",.23),
            ("motion_blur_amount",0.),("vignette_intensity",.44),("bloom_intensity",.33)):
    post.set_editor_property("override_"+k,True)
    post.set_editor_property(k,v)
grade.set_editor_property("settings",post)
assert levels.save_current_level()
u.log("Rain court saved")
