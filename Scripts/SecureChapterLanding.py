"""Fit the development terminus without recreating the dungeon or its dressing."""
import unreal as u

def secure(by):
    # Full-height returns overlap the stair rails at both corners.
    pieces={'Exterior landing stopping wall':((1350,630,283),(22,352,260))}
    for side,y,rail in [('south',465,504),('north',795,756)]:
        pieces[f'Exterior landing {side} wall']=((1211,y,283),(320,22,260))
        pieces[f'Surface stair {side} retaining wall']=((970,rail,207),(268,22,414))
        pieces[f'Surface outlet {side} approach wall']=((735,rail,175),(346,22,350))
    for label,(centre,size) in pieces.items():
        actor=by[label]
        actor.modify()
        actor.set_actor_location(u.Vector(*centre),False,False)
        actor.set_actor_scale3d(u.Vector(*(v/100 for v in size)))
        actor.static_mesh_component.set_collision_profile_name('BlockAll')
        pos,half=actor.get_actor_bounds(True)
        assert max(abs(getattr(half,k)*2-v) for k,v in zip('xyz',size))<.5,(label,pos,half)
        assert pos.z+half.z>=349.
        u.log('Checked landing barrier '+label)
    centre,extent=by['Exterior rehearsal landing'].get_actor_bounds(True)
    assert abs(centre.z+extent.z-153)<.5 and centre.x+extent.x>=1359

if __name__=='__main__':
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    assert levels.load_level('/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout')
    secure({a.get_actor_label():a for a in actors.get_all_level_actors()})
    assert levels.save_current_level()
    u.log('Chapter landing secured')
