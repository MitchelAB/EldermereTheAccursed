"""Local terrain variant, low shingle and four warm pools of light."""
import sys
from pathlib import Path
import unreal as u

sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST, BENCH, load, imported, surface_material, GROUND

banks=imported("TarnShore","SM_TarnBanks",True)
shingle=imported("TarnShore","SM_TarnShingle")
slate=load(DEST+"/M_HighlandSlate")
# A wet, roughness-graded gravel band follows world height on the basin.
ground=surface_material("TarnBank",GROUND.replace("return float4(colour", """
float wetEdge=1.-smoothstep(-5.96,-5.25,m.z+.19*(chips-.5));
float margin=smoothstep(126.,147.,m.x)*(1.-smoothstep(-5.6,-3.25,m.z+.65*(patches-.5)));
float grit=smoothstep(.41,.71,grain*.48+chips*.52);
float3 gravel=lerp(float3(.039,.034,.029),float3(.225,.215,.197),grit)*(.55+.62*dirt);
colour=lerp(colour,gravel*(1.-.46*wetEdge),margin);
water=max(water,.77*margin*wetEdge);
return float4(colour"""))
bowl=load("/Game/WarlockStory/UI/CampaignSetup/SM_TitleBrazier")
flame=load(BENCH+"/M_VigilFire")
plane=load("/Engine/BasicShapes/Plane")
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
wp=u.WorldPartitionBlueprintLibrary
for variant in ("Cliffs","Cliffs_WP","Trail","Trail_WP"):
    if not levels.load_level(DEST+"/L_Tarn"+variant):
        raise RuntimeError(variant)
    if variant.endswith("_WP"):
        wp.load_actors([row.guid for row in wp.get_actor_descs()])
    placed={a.get_actor_label():a for a in actors.get_all_level_actors()}
    base=placed["Pass surface"]
    if base.static_mesh_component.static_mesh.get_name() not in ("SM_TarnBasin","SM_TarnBanks"):
        raise RuntimeError("Unexpected terrain")
    base.modify()
    comp=base.static_mesh_component
    comp.modify()
    comp.set_static_mesh(banks)
    comp.set_material(0,ground)

    def place(kind,name,pos,rot=u.Rotator()):
        obj=placed.get(name)
        if obj is None:
            obj=actors.spawn_actor_from_class(kind,u.Vector(*pos),rot)
            obj.set_actor_label(name)
        elif not isinstance(obj,kind):
            raise RuntimeError(name)
        else:
            obj.modify()
            obj.set_actor_location_and_rotation(u.Vector(*pos),rot,False,True)
        return obj

    def decorate(name,model,pos,scale,mat=None,rot=u.Rotator()):
        obj=place(u.StaticMeshActor,name,pos,rot)
        c=obj.static_mesh_component
        c.modify()
        c.set_static_mesh(model)
        c.set_collision_profile_name("NoCollision")
        c.set_cast_shadow(False)
        obj.set_actor_scale3d(u.Vector(*scale))
        if mat: c.set_material(0,mat)
        return obj

    decorate("Tarn gravel fans",shingle,(0,0,0),(1,1,1),slate)
    # Sit on the outer coping between finials. Keep the full width of the walking line.
    for i,(x,y,z) in enumerate(((24054,540,211),(24346,1215,-113),(23987,2270,-473),(24054,1656,-293))):
        key=f"Shore beacon {i}"
        obj=decorate(key,bowl,(x,y,z),(.62,.62,.62))
        mid,size=obj.get_actor_bounds(False)
        obj.add_actor_world_offset(u.Vector(x-mid.x,y-mid.y,z-mid.z+size.z),False,True)
        rim=z+2*size.z
        for j in range(2):
            decorate(key+f" flame {j}",plane,(x,y,rim+14),(.47,.56,1),flame,u.Rotator(roll=90,yaw=40+90*j))
        lamp=place(u.PointLight,key+" amber",(x+(.35*(24200-x)),y,rim+29))
        light=lamp.get_component_by_class(u.PointLightComponent)
        light.modify()
        light.set_mobility(u.ComponentMobility.MOVABLE)
        light.set_editor_property("intensity",36. if i==3 else 56.)
        light.set_editor_property("attenuation_radius",570.)
        light.set_editor_property("light_color",u.Color(r=255,g=167,b=92,a=255))
        light.set_cast_shadows(False)
    if not u.EditorLoadingAndSavingUtils.save_dirty_packages(True,True):
        raise RuntimeError(variant)
    u.log("Shore dressed "+variant)
