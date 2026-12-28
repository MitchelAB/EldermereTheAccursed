"""Apply the local cast studies without changing gameplay meshes or collision."""
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import imported,load,STUDIES,DEST,BENCH

palette={"IntroHide":STUDIES+"M_GraveLeather","IntroKeratin":STUDIES+"M_GraveBone",
         "IntroShadow":STUDIES+"M_GraveShadow","IntroEyes":STUDIES+"M_GraveEyes",
         "TargetOak":BENCH+"/M_BenchmarkOak","TargetBrass":STUDIES+"M_GraveBrass",
         "TargetCord":DEST+"/Village/M_VillageThatch","TargetOxide":STUDIES+"M_GraveSash",
         "TargetIron":STUDIES+"M_GraveIron"}
def study(name):
    m=imported("VillageKit","SM_"+name)
    for i,element in enumerate(m.get_editor_property("static_materials")):
        key=str(element.get_editor_property("material_slot_name"))
        path=DEST+"/Servant/M_Worn"+key if key.startswith("Grave") else palette[key]
        m.set_material(i,load(path))
    assert u.EditorAssetLibrary.save_loaded_asset(m,False)
    return m
for suffix in ("Coat","Cowl","SleeveA","SleeveB","GloveA","GloveB"):
    study("Traveller"+suffix)
study("StagStudy")
target=study("CryptTarget")
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level("/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout")
by={a.get_actor_label():a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
visual=by["Practice manikin"]
visual.static_mesh_component.set_static_mesh(target)
visual.static_mesh_component.set_collision_profile_name("NoCollision")
visual.set_actor_location_and_rotation(u.Vector(155,0,0),u.Rotator(yaw=180),False,True)
visual.set_actor_scale3d(u.Vector(1,1,1))
assert by["Staging target"].actor_has_tag("CampaignTutorialBloodTarget")
# Restrict the warm bounce to the manikin so the face reads against the grille.
key="Manikin bounce"
lamp=by.get(key) or u.get_editor_subsystem(u.EditorActorSubsystem).spawn_actor_from_class(u.PointLight,u.Vector(22,-54,178))
lamp.set_actor_label(key)
light=lamp.get_component_by_class(u.PointLightComponent)
light.set_mobility(u.ComponentMobility.MOVABLE)
light.set_editor_property("intensity",18.)
light.set_editor_property("attenuation_radius",215.)
light.set_light_color(u.LinearColor(1,.72,.43,1))
light.set_cast_shadows(False)
# Side light catches the face of the beast as it approaches the south arcade.
key="South arcade spill"
lamp=by.get(key) or u.get_editor_subsystem(u.EditorActorSubsystem).spawn_actor_from_class(u.PointLight,u.Vector(440,-706,236))
lamp.set_actor_label(key)
light=lamp.get_component_by_class(u.PointLightComponent)
light.set_mobility(u.ComponentMobility.MOVABLE)
light.set_editor_property("intensity",158.)
light.set_editor_property("attenuation_radius",540.)
light.set_light_color(u.LinearColor(.74,.82,1,1))
light.set_cast_shadows(False)
assert levels.save_current_level()
u.log("Cast and manikin pass saved")
