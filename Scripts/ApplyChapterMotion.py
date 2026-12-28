"""Shared dungeon and village rehearsal only, no collision or saved-game changes."""
from pathlib import Path
import sys
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ImportStagRig import import_creature
from CreateHighlandWalk import imported,load,DEST,BENCH,STUDIES,LIB
for kind in ('Ram','Spider'):
    import_creature(kind,kind=="Spider" and "-RefreshSpider" in u.SystemLibrary.get_command_line())
palette={key:load(DEST+'/Village/M_Travel'+value) for key,value in
         [('GraveHair','Hair'),('GraveSkin','Skin'),('GraveSclera','Eye'),('GraveIris','Iris'),('GraveLip','Lip')]}
palette.update(FontStone=load(BENCH+'/M_VigilCross'),FontIron=load(STUDIES+'M_GraveIron'),
               FontTrim=load(STUDIES+'M_GraveBrass'),FontLiquid=load(DEST+'/Village/M_ColdWater'))
for name in ('GuideHead','GuideLids','OutlawHead','OutlawLids','CryptAltar'):
    m=imported('VillageKit','SM_'+name)
    for i,slot in enumerate(m.get_editor_property('static_materials')):
        key=str(slot.get_editor_property('material_slot_name'))
        m.set_material(i,palette[key] if key in palette else load(DEST+'/Servant/M_Worn'+key))
    assert LIB.save_loaded_asset(m,False)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout')
by={a.get_actor_label():a for a in actors.get_all_level_actors()}
for tag in ('Tutorial trial entry','Practice beast encounter marker'):
    actor=by[tag]
    display=actor.get_component_by_class(u.StaticMeshComponent)
    display.set_static_mesh(m)
    actor.get_component_by_class(u.TextRenderComponent).set_hidden_in_game(True)
    if tag.startswith('Practice'):
        display.set_material_by_name('FontLiquid',load(DEST+'/Village/M_FontDrain'))
    else:
        origin,extent,_=u.SystemLibrary.get_component_bounds(display)
        centre,wall=by['South arcade west wall'].get_actor_bounds(False)
        clearance=origin.y-extent.y-centre.y-wall.y
        assert clearance>7.5, clearance
        u.log('Carved altar wall clearance cm '+str(clearance))
assert levels.save_current_level()
u.log('Chapter motion import complete')
