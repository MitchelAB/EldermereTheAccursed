"""Drop only the generated default Recast cache in our own development level."""
import unreal as u
l=u.get_editor_subsystem(u.LevelEditorSubsystem)
a=u.get_editor_subsystem(u.EditorActorSubsystem)
assert l.load_level('/Game/Prototype/L_ArcaneTestingGrounds')
actors=a.get_all_level_actors()
assert any(b.actor_has_tag('TrialKit') for b in actors)
for b in actors:
    if isinstance(b,u.NavMeshBoundsVolume):
        u.log('BOUNDS '+str(b.get_actor_bounds(False)))
    if isinstance(b,u.RecastNavMesh):
        u.log('RECAST '+b.get_name()+' '+str(b.get_editor_property('runtime_generation')))
        assert b.get_name()=='RecastNavMesh-Default'
        assert a.destroy_actor(b)
assert l.save_current_level()
u.log('NAV REFRESHED')
