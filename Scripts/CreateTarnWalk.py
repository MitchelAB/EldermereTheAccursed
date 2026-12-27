"""Separate non-canon valley study. Keep the control map untouched."""
import sys, random
from pathlib import Path
import unreal
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST, MAP, LIB, imported, load, surface_material, STUDIES, BENCH
from TarnProfile import route, surface, WATER

target=DEST+"/L_TarnWalk"
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if LIB.does_asset_exist(target):
    raise RuntimeError("Preserving existing tarn map")
basin=imported("HighlandTerrain","SM_TarnBasin",True)
sedge=imported("HighlandTerrain","SM_TarnSedge")
lake=surface_material("Tarn","""
float2 uv=m.xy;
float waves=field.cloud(uv*float2(.47,4.6)+field.n(uv*1.3));
float ripples=field.n(uv*float2(2.,31.));
float glint=smoothstep(.63,.85,waves*.65+ripples*.35);
return float4(lerp(float3(.011,.031,.033),float3(.095,.149,.154),waves)+.09*glint,.16+.13*ripples);
""")
if not levels.new_level_from_template(target,MAP):
    raise RuntimeError("Unable to create independent terrain study")
from GroundTarn import ground
ground(actors.get_all_level_actors(),True)
placed={a.get_actor_label():a for a in actors.get_all_level_actors()}
def move(actor,x,y,z):
    actor.set_actor_location(unreal.Vector(x*100,y*100,z*100),False,True)
def resize(actor,x,y,z):
    actor.set_actor_scale3d(unreal.Vector(x,y,z))
for label,mesh,mat in (("Pass surface",basin,"Road"),("Roadside rushes",sedge,"Sedge")):
    comp=placed[label].static_mesh_component
    comp.set_static_mesh(mesh)
    comp.set_material(0,load(DEST+"/M_Highland"+mat))
for label,scale,z in (("Background ranges",1.86,-8),("Outer escarpment",2.3,-30)):
    move(placed[label],128,0,z)
    resize(placed[label],scale,scale,.84 if z==-8 else 1.1)
move(placed["Study boundary 1 0"],406,0,46)
for sign in (-1,1):
    edge=placed[f"Study boundary {sign} 1"]
    move(edge,128,150*sign,46)
    resize(edge,559,1,158)
rng=random.Random(892)
def prop(name,mesh,mat,x,y,z,s,yaw=0,solid=True):
    obj=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(x*100,y*100,z*100),unreal.Rotator(yaw=yaw))
    obj.set_actor_label(name)
    c=obj.static_mesh_component
    c.set_static_mesh(mesh)
    c.set_collision_profile_name("BlockAll" if solid else "NoCollision")
    if mat:
        for i in range(c.get_num_materials()):
            c.set_material(i,mat)
    resize(obj,*(s if isinstance(s,tuple) else (s,s,s)))
    return obj
prop("Mountain tarn",load("/Engine/BasicShapes/Plane"),lake,233,69,WATER,(223,135,1),solid=False)
stone=load(DEST+"/M_HighlandSlate")
bark=load(DEST+"/M_HighlandBark")
masonry=load(BENCH+"/M_VigilCross")
oak=[load(DEST+"/SM_WindOak"+v) for v in "AB"]
rock=load(DEST+"/SM_SlateCrag")
shale=load(DEST+"/SM_SlateOutcrop")
for i in range(505):
    x=rng.uniform(138,396)
    y=route(x)+rng.choice([-1,1])*rng.uniform(6,123)
    z=surface(x,y)
    if abs(z-WATER)<2.8 or z<WATER:
        continue
    s=rng.uniform(.5,1.25)
    if i%4==0 and abs(y-route(x))>27:
        prop(f"Escarpment {i}",rock,stone,x,y,z-3*s,s*2.1,rng.uniform(-50,50))
    elif i%3==0:
        prop(f"Shore slate {i}",shale,stone,x,y,z-.5*s,s,rng.uniform(-180,180))
    elif y<0 or x<182 or x>304:
        prop(f"Valley oak {i}",oak[i%2],bark,x,y,z-.4,s,rng.uniform(0,360))
spire=load(STUDIES+"SM_EverlightSpire")
slots={"Ashlar":masonry,"Slate":load(STUDIES+"M_GraveShadow"),"Glass":load("/Game/WarlockStory/Campaign/Opening/M_EverlightAmber")}
for i,(x,y,s) in enumerate(((244,67,2.5),(250,67,1.4),(240,62,1.1),(349,19,1.7),(345,22,1.2))):
    z=surface(x,y)
    prop(f"Basalt base {i}",rock,stone,x,y,z-3*s,s,27)
    c=prop(f"Spire {i}",spire,None,x,y,z,s,22.5,False).static_mesh_component
    for k,slot in enumerate(c.get_material_slot_names()):
        c.set_material(k,slots[str(slot)])
for i,x in enumerate((158,202,275,317,359)):
    y=route(x)
    for side in (-1,1):
        b=y+side*4.2
        prop(f"Wayside {i} {side}",shale,stone,x,b,surface(x,b)-.37,(.6,.68,1.35),rng.uniform(-25,25))
# Start on the ridge overlooking the new stretch. The old pass is behind the player.
move(placed["Pass approach"],147,route(147),surface(147,route(147))+1.35)
placed["Pass approach"].set_actor_rotation(unreal.Rotator(yaw=27,pitch=-4),False)
if not levels.save_current_level():
    raise RuntimeError("Could not save the tarn study")
