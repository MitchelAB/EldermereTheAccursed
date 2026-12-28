"""After ApplyEncounterDetail.py. Limit LOD edits to new village heads."""
from pathlib import Path
import sys
import unreal as u

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Scripts'))
from CreateHighlandWalk import DEST, LIB, imported, load

meshes=u.get_editor_subsystem(u.StaticMeshEditorSubsystem) or u.new_object(u.StaticMeshEditorSubsystem)
for kind in ('Guide','Outlaw'):
    name='SM_'+kind+'HeadDetail'
    face=load(DEST+'/'+name)
    file=root/'Assets'/'VillageKit'/'LOD'/(name+'_LOD1.fbx')
    slots=len(face.get_editor_property('static_materials'))
    if meshes.get_lod_count(face)==1:
        assert meshes.import_lod(face,1,str(file))==1
    assert meshes.get_lod_count(face)==2
    assert len(face.get_editor_property('static_materials'))==slots
    assert face.get_num_sections(0)==face.get_num_sections(1)
    assert LIB.save_loaded_asset(face,False)
    u.log(name+' detail levels verified, slots '+str(slots))

rim=imported('VillageKit','SM_CryptSurround')
socket=load(DEST+'/SM_CryptConduit')
for i,slot in enumerate(rim.get_editor_property('static_materials')):
    assert slot.get_editor_property('material_slot_name')==socket.get_editor_property('static_materials')[i].get_editor_property('material_slot_name')
    rim.set_material(i,socket.get_material(i))
assert LIB.save_loaded_asset(rim,False)

levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout')
by={a.get_actor_label():a for a in actors.get_all_level_actors()}
pos=by['Staging conduit pedestal'].get_actor_location()
label='Crypt conduit paving'
tile=by.get(label) or actors.spawn_actor_from_class(u.StaticMeshActor,pos,u.Rotator())
tile.set_actor_label(label)
tile.set_actor_location(pos,False,False)
display=tile.get_component_by_class(u.StaticMeshComponent)
display.set_collision_profile_name('NoCollision')
display.set_static_mesh(rim)
centre,extent=tile.get_actor_bounds(False)
if centre.y<pos.y:
    tile.set_actor_rotation(u.Rotator(yaw=tile.get_actor_rotation().yaw+180),False)
centre,extent=tile.get_actor_bounds(False)
wall,half=by['South arcade west wall'].get_actor_bounds(False)
gap=centre.y-extent.y-wall.y-half.y
assert gap>7.5 and abs(centre.z-extent.z)<.1 and abs(centre.y-pos.y-12.125)<.2,(gap,centre)
assert display.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
assert levels.save_current_level()
u.log('Crypt paving wall clearance cm '+str(gap))
