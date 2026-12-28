"""Re-run after rebuilding village or dungeon levels. Decorative, no gameplay collision."""
from pathlib import Path
import unreal as u
import random, sys, math
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import imported, DEST, STUDIES, BENCH, load
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
relief=imported("VillageKit","SM_LancetRelief")
lamp=imported("VillageKit","SM_IronLantern")
stone=load(BENCH+"/M_VigilCross")
trim=load(BENCH+"/M_VigilFloor")
iron=load(STUDIES+"M_GraveIron")
shade=load(STUDIES+"M_GraveShadow")
glass=load("/Game/WarlockStory/Campaign/Opening/M_EverlightAmber")
slots=dict(ReliefStone=stone,ReliefTrim=trim,ReliefIron=iron,ReliefShade=shade,ReliefGlass=glass)
oak=[load(DEST+"/SM_WindOak"+letter) for letter in "AB"]
bark=load(DEST+"/M_HighlandBark")
rock=load(DEST+"/SM_SlateOutcrop")
slate=load(DEST+"/M_HighlandSlate")
post=load("/Engine/BasicShapes/Cylinder")
fir=load(DEST+"/SM_TarnFir")
needles=dict(TarnBark=bark,TarnNeedles=load(DEST+"/M_HighlandFirNeedles"),TarnTips=load(DEST+"/M_HighlandFirSilver"))
tag="VillageCarvingPass"
def begin(path):
    assert levels.load_level("/Game/WarlockStory/Dev/"+path)
    for a in actors.get_all_level_actors():
        if a.actor_has_tag(tag):
            assert actors.destroy_actor(a)
def place(kind,pos,yaw):
    a=actors.spawn_actor_from_class(kind,u.Vector(*pos),u.Rotator(yaw=yaw))
    a.set_editor_property("tags",[tag])
    return a
def detail(model,pos,yaw,s,mat=slots):
    a=place(u.StaticMeshActor,pos,yaw)
    c=a.static_mesh_component
    c.set_static_mesh(model)
    c.set_collision_profile_name("NoCollision")
    if model==fir or model==rock:
        c.set_cast_shadow(False)
    if model==rock:
        c.set_cull_distance(1900.)
    a.set_actor_scale3d(u.Vector(*(s if isinstance(s,tuple) else (s,s,s))))
    for i,k in enumerate(c.get_material_slot_names()):
        c.set_material(i,mat[str(k)] if isinstance(mat,dict) else mat)
def lantern(x,y,z,yaw,lit=True):
    detail(lamp,(x,y,z),yaw,.8)
    if lit:
        r=math.radians(yaw)
        a=place(u.PointLight,(x-26*math.sin(r),y+26*math.cos(r),z+22),0)
        c=a.get_component_by_class(u.PointLightComponent)
        c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_editor_property("intensity",32.)
        c.set_editor_property("attenuation_radius",285.)
        c.set_light_color(u.LinearColor(1,.47,.17,1))
        c.set_cast_shadows(False)
begin("Dungeon/L_DungeonBlockout")
# Seat the sconce and its wick together just outside the new stone surround.
for a in actors.get_all_level_actors():
    if a.get_actor_label() in ("Forged candle 2","Wick 2","Candle bounce 2"):
        p=a.get_actor_location()
        a.set_actor_location(u.Vector(p.x,-263,p.z),False,True)
for x,y,yaw,s in [(285,-148,90,.864),(-870,35,-90,.94),(870,-80,90,.95),
                  (-338,-870,0,.94),(41,870,180,.91),(-26,390,180,.9),(-35,-340,0,.87)]:
    detail(relief,(x,y,5),yaw,s)
for p in [(285,15,151,90),(-305,390,145,180),(-360,-340,156,0),(870,-250,146,90)]:
    lantern(*p)
assert levels.save_current_level()
for village in ("Briarhaven","Stonebrook","Mistwood"):
    begin("Villages/L_Intro_"+village)
    for a in actors.get_all_level_actors():
        if a.get_actor_label()=="Path fill 6":
            a.get_component_by_class(u.PointLightComponent).set_editor_property("intensity",40.)
    rng=random.Random(9042)
    for x,y in [(343,-362),(1340,387),(2550,-324),(5710,321)]:
        side=1 if y>0 else -1
        detail(post,(x,y,99),0,(.15,.15,2.04),bark)
        detail(post,(x,y,201),0,(.185,.185,.06),iron)
        lantern(x,y-side*7,134,180 if side>0 else 0,False)
    for i in range(14):
        x=485+i*490
        y=(-1 if i%2 else 1)*rng.uniform(510,760)
        if x<1850: y*=.79
        detail(oak[i%2],(x,y,-24),rng.randrange(360),rng.uniform(.65,1),bark)
    for i in range(9):
        detail(fir,(rng.uniform(7110,7800),(i-4)*298,-38),rng.randrange(360),rng.uniform(1,1.8),needles)
    for i in range(49):
        x=rng.uniform(220,6100)
        y=rng.choice((-1,1))*rng.uniform(212,428)
        size=rng.uniform(.036,.19)
        detail(rock,(x,y,-22*size),rng.randrange(360),(size,size,size*.71),slate)
    # Continue the village street into a narrower earthen track beyond the last houses.
    if village!="Mistwood":
        for a in actors.get_all_level_actors():
            if not isinstance(a,u.StaticMeshActor): continue
            p=a.get_actor_location()
            if p.x>=2000 and abs(p.y)<1 and abs(p.z)<1 and abs(a.get_actor_scale3d().z-.035)<.001:
                a.static_mesh_component.set_material(0,load(DEST+"/M_HighlandRoad"))
    assert levels.save_current_level()
    u.log("Carving pass saved "+village)
