"""Re-seat only inherited Highland scatter with verified original pivot offsets."""
import unreal,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HighlandProfile import surface as original
from TarnProfile import surface

def ground(actors,repair):
    counts={}
    total=0
    for a in actors:
        kind=a.get_actor_label().split(' ')[0]
        if kind not in ('Bedrock','Outcrop','Oak','Shale'):continue
        total+=1
        p=a.get_actor_location()
        x,y,z=p.x/100,p.y/100,p.z/100
        if x<=112:continue
        scale=a.get_actor_scale3d().x
        sink={'Bedrock':1.9*scale,'Outcrop':.46*scale,'Oak':.32,'Shale':.58*scale}[kind]
        expected=surface(x,y)-sink
        if abs(z-expected)<.001:continue
        if abs(z+sink-original(x,y))>.002:
            raise RuntimeError(f"Unrecognised placement {a.get_actor_label()} {z} vs {expected}")
        counts[kind]=counts.get(kind,0)+1
        if repair:
            a.modify()
            a.set_actor_location(unreal.Vector(p.x,p.y,100*expected),False,True)
    unreal.log(f"Trail anchors {total} differences {counts}")
    if not repair and counts: raise RuntimeError("Stale anchors")
    return sum(counts.values())

if __name__=='__main__':
    repair='RepairTarn' in unreal.SystemLibrary.get_command_line()
    levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    wp=unreal.WorldPartitionBlueprintLibrary
    for suffix in ('','_WP'):
        if not levels.load_level('/Game/WarlockStory/Dev/Highland/L_TarnTrail'+suffix): raise RuntimeError('trail')
        if suffix:
            wp.load_actors([a.guid for a in wp.get_actor_descs()])
        all_actors=actors.get_all_level_actors()
        if len(all_actors)<700: raise RuntimeError("Incomplete trail")
        if ground(all_actors,repair):
            ground(all_actors,False)
            if not unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True): raise RuntimeError("Save failed")
