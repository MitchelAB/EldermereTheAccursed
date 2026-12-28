"""Fit garment parts and purely decorative supports without moving gameplay fixtures."""
from pathlib import Path
import sys
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST,BENCH,STUDIES,LIB,load,imported

palette={'CryptOak':load(BENCH+'/M_BenchmarkOak'),'FontIron':load(STUDIES+'M_GraveIron'),
         'FontTrim':load(STUDIES+'M_GraveBrass'),'GraveCloth':load(DEST+'/Servant/M_WornGraveCloth')}
def fitted(name):
    mesh=imported('VillageKit','SM_'+name)
    for i,slot in enumerate(mesh.get_editor_property('static_materials')):
        mesh.set_material(i,palette[str(slot.get_editor_property('material_slot_name'))])
    assert LIB.save_loaded_asset(mesh,False)
    return mesh

for side in 'AB':
    fitted('TravellerSleeve'+side+'Detail')
stand=fitted('CryptStand')
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout')
by={a.get_actor_label():a for a in actors.get_all_level_actors()}
for kind in ('Void','Blood'):
    pickup=by['Staging '+kind+' conduit']
    pos=pickup.get_actor_location()
    assert abs(pos.z-102)<.1 and abs(pickup.get_actor_rotation().yaw)<.1
    anchor=u.Vector(pos.x+10.1,pos.y,0)
    label=kind+' conduit stand'
    support=by.get(label) or actors.spawn_actor_from_class(u.StaticMeshActor,anchor,u.Rotator())
    support.set_actor_label(label)
    support.set_actor_location(anchor,False,False)
    display=support.get_component_by_class(u.StaticMeshComponent)
    display.set_collision_profile_name('NoCollision')
    display.set_static_mesh(stand)
    assert display.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
    centre,extent=support.get_actor_bounds(False)
    assert abs(centre.z-extent.z)<.1 and abs(centre.z+extent.z-103.27)<.1
    u.log(label+' verified '+str(anchor))
assert levels.save_current_level()
