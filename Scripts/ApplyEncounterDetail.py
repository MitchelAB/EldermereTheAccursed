"""Import the cast and the crypt socket, leaving interactive actors intact."""
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST,STUDIES,BENCH,load,imported,LIB,TOOLS
from CreateVisualBenchmark import vector,scalar,output
def finish(name,base,rough=.68,glow=None):
    path=DEST+'/Village/'+name
    if LIB.does_asset_exist(path): return load(path)
    m=TOOLS.create_asset(name,DEST+'/Village',u.Material,u.MaterialFactoryNew())
    output(vector(m,base,0),u.MaterialProperty.MP_BASE_COLOR)
    output(scalar(m,rough,140),u.MaterialProperty.MP_ROUGHNESS)
    if glow: output(vector(m,glow,290),u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert LIB.save_loaded_asset(m,False)
    return m
palette={key:load(DEST+'/Village/M_Travel'+value) for key,value in
         [('GraveHair','Hair'),('GraveSkin','Skin'),('GraveSclera','Eye'),('GraveIris','Iris'),('GraveLip','Lip')]}
palette.update(FontStone=load(BENCH+'/M_VigilCross'),FontIron=load(STUDIES+'M_GraveIron'),
               FontTrim=load(STUDIES+'M_GraveBrass'),FontLiquid=load(DEST+'/Village/M_ColdWater'))
palette['FontLiquid']=finish('M_CryptAmethyst',(.084,.034,.123),.23,(.116,.035,.17))
for name in ('GuideHeadDetail','OutlawHeadDetail','TravellerCoatDetail','CryptConduit'):
    m=imported('VillageKit','SM_'+name)
    for i,slot in enumerate(m.get_editor_property('static_materials')):
        key=str(slot.get_editor_property('material_slot_name'))
        m.set_material(i,palette[key] if key in palette else load(DEST+'/Servant/M_Worn'+key))
    assert LIB.save_loaded_asset(m,False)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout')
by={a.get_actor_label():a for a in actors.get_all_level_actors()}
pedestal=by['Staging conduit pedestal']
display=pedestal.get_component_by_class(u.StaticMeshComponent)
assert display.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
display.modify()
display.set_static_mesh(m)
for i in range(len(m.get_editor_property('static_materials'))):
    display.set_material(i,m.get_material(i))
origin,extent,_=u.SystemLibrary.get_component_bounds(display)
u.log('Crypt socket centre '+str(origin)+' extent '+str(extent))
assert levels.save_current_level()
u.log('Encounter detail import complete')
