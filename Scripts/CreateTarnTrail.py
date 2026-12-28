"""Independent non-canon encounter route. Convert with -ConversionSuffix after saving."""
from pathlib import Path
import sys, random
import unreal
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST,LIB,imported,load,surface_material,BENCH
from TarnProfile import route,surface

levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
name=DEST+"/L_TarnTrail"
if LIB.does_asset_exist(name):
    raise RuntimeError("Preserving existing authored trail")
ruin=imported("TarnSanctum","SM_TarnSanctum",True)
from TarnFirCollision import trunk
fir=imported("TarnSanctum","SM_TarnFir")
trunk(fir)
needles=surface_material("FirNeedles","""
float v=field.cloud(m.xy*2+m.z)+.36*field.n(m.xz*37.);
return float4(float3(.033,.059,.045)*v,.89);""",True)
tips=surface_material("FirSilver","""
float v=field.cloud(m.xy*3+m.z)+.35*field.n(m.yz*32.);
return float4(float3(.076,.105,.073)*v,.83);""",True)
if not levels.new_level_from_template(name,DEST+"/L_TarnCliffs"):
    raise RuntimeError("Template unavailable")
rng=random.Random(1703)
def create():
    placed={a.get_actor_label():a for a in actors.get_all_level_actors()}

    def place(kind,label,xyz,yaw=0,pitch=0):
        pos=unreal.Vector(*(100*v for v in xyz))
        rot=unreal.Rotator(yaw=yaw,pitch=pitch)
        obj=placed.get(label)
        if obj:
            obj.set_actor_location(pos,False,True)
            obj.set_actor_rotation(rot,True)
        else:
            obj=actors.spawn_actor_from_class(kind,pos,rot)
            obj.set_actor_label(label)
        return obj

    def prop(label,model,xyz,mat=None,scale=1.,yaw=0,solid=False,shadow=True):
        obj=place(unreal.StaticMeshActor,label,xyz,yaw)
        comp=obj.static_mesh_component
        comp.set_static_mesh(model)
        comp.set_collision_profile_name("BlockAll" if solid else "NoCollision")
        comp.set_cast_shadow(shadow)
        if mat:
            for slot in range(comp.get_num_materials()):
                comp.set_material(slot,mat)
        obj.set_actor_scale3d(unreal.Vector(*(scale if isinstance(scale,tuple) else [scale]*3)))
        return obj

    placed["Pass approach"].set_actor_rotation(unreal.Rotator(yaw=0),True)
    stone=load(BENCH+"/M_VigilCross")
    cut=load(BENCH+"/M_VigilFloor")
    bark=load(DEST+"/M_HighlandBark")
    def dress(obj,mats):
        c=obj.static_mesh_component
        for slot in c.get_material_slot_names():
            c.set_material(c.get_material_index(slot),mats[str(slot)])
    dress(prop("Wayside sanctum",ruin,(228,-12.6,3.04),solid=True),{"TarnAshlar":stone,"TarnCutStone":cut})
    points=[]
    for i in range(300):
        x=rng.uniform(134,259)
        y=route(x)+rng.choice([-1,-1,1])*rng.uniform(4.4,32)
        if y>route(x) and 184<x<246: continue
        if abs(x-228)<9 and abs(y+12.6)<8: continue
        if any((x-a)**2+(y-b)**2<12 for a,b in points): continue
        z=surface(x,y)
        if z<-5: continue
        points.append((x,y))
        size=rng.uniform(.66,1.48)
        dress(prop(f"Mountain fir {i}",fir,(x,y,z-.5),scale=size,yaw=rng.uniform(0,360),solid=True),
              {"TarnBark":bark,"TarnNeedles":needles,"TarnTips":tips})
    cube=load("/Engine/BasicShapes/Cube")
    prop("Flagstone",cube,(228,-12.6,3.52),cut,(11.6,7.7,.32),solid=True)
    prop("Lectern",cube,(230,-12.6,4.07),stone,(.54,.74,.82),solid=True)
    prop("Cornice",cube,(230,-12.6,4.51),cut,(.77,1,.14),solid=True)
    prop("Binding",cube,(230,-12.6,4.6),bark,(.51,.78,.06))
    paper=load("/Game/WarlockStory/Dev/Dungeon/Studies/M_GraveBone")
    for side in (-1,1):
        prop(f"Folio {side}",cube,(230,-12.6+side*.184,4.66),paper,(.46,.347,.07)).set_actor_rotation(unreal.Rotator(roll=side*8),True)
    flame=load(BENCH+"/M_VigilFire")
    plane=load("/Engine/BasicShapes/Plane")
    brazier=load("/Game/WarlockStory/UI/CampaignSetup/SM_TitleBrazier")
    for i,(x,y,z) in enumerate([(221,-15,3.6),(221,-10.2,3.6),(230,-12.6,3.55)]):
        if i!=2:
            prop(f"Beacon {i}",brazier,(x,y,z))
            for j in range(2):
                prop(f"Beacon flame {i} {j}",plane,(x,y,z+1.66),flame,(.74,.97,1),shadow=False).set_actor_rotation(unreal.Rotator(roll=90,yaw=67+j*73),True)
        light=place(unreal.PointLight,f"Beacon glow {i}",(x,y,z+1.71)).get_component_by_class(unreal.PointLightComponent)
        light.set_mobility(unreal.ComponentMobility.MOVABLE)
        light.set_editor_property("intensity",42.)
        light.set_editor_property("attenuation_radius",520.)
        light.set_editor_property("light_color",unreal.Color(r=255,g=158,b=78,a=255))
        light.set_editor_property("cast_shadows",False)
    unreal.log(f"Trail planted {len(points)} firs")
create()
if not levels.save_current_level():
    raise RuntimeError("Trail save failed")
