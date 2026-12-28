"""Add the two traveller faces, new boss studies and both station visuals."""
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
mats={'GraveSkin':finish('M_TravelSkin',(.38,.195,.117)),
      'GraveHair':finish('M_TravelHair',(.033,.019,.012)),
      'GraveLip':finish('M_TravelLip',(.194,.062,.046)),
      'GraveIris':finish('M_TravelIris',(.035,.052,.037),.32),
      'GraveSclera':finish('M_TravelEye',(.27,.215,.17),.29),
      'FontIron':load(STUDIES+'M_GraveIron'),'FontStone':load(BENCH+'/M_VigilCross'),
      'FontTrim':load(STUDIES+'M_GraveBrass'),
      'FontLiquid':finish('M_ColdWater',(.013,.071,.082),.16,(.035,.33,.36))}
red=finish('M_FontDrain',(.113,.005,.012),.19,(.54,.009,.004))
for key,surface in [('IntroHide','Leather'),('IntroKeratin','Bone'),('IntroShadow','Shadow'),('IntroEyes','Eyes')]:
    mats[key]=load(STUDIES+'M_Grave'+surface)
for name in ['RamStudy','SpiderStudy','TravellerGuide','TravellerOutlaw','CryptFont']:
    mesh=imported('VillageKit','SM_'+name)
    for i,slot in enumerate(mesh.get_editor_property('static_materials')):
        key=str(slot.get_editor_property('material_slot_name'))
        mesh.set_material(i,mats[key] if key in mats else load(DEST+'/Servant/M_Worn'+key))
    assert LIB.save_loaded_asset(mesh,False)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout')
by={a.get_actor_label():a for a in actors.get_all_level_actors()}
for key,x,y in [('Staging refill',-290,-170),('Tutorial practice drain',-305,145)]:
    for z in [9,24,72,116,127,136]:
        by[f'{key} course {z}'].set_actor_hidden_in_game(True)
    tag=key+' carved font'
    a=by.get(tag) or actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(x,y,0))
    a.set_actor_label(tag)
    c=a.static_mesh_component
    c.set_static_mesh(mesh)
    c.set_collision_profile_name('NoCollision')
    c.set_material_by_name('FontLiquid',red if y>0 else mats['FontLiquid'])
    assert c.get_material_index('FontLiquid')>=0
assert levels.save_current_level()
u.log('Chapter studies saved')
