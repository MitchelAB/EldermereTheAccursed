"""Report inherited terrain offsets without modifying any saved actor."""
import unreal,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HighlandProfile import surface as old
from TarnProfile import surface
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
wp=unreal.WorldPartitionBlueprintLibrary
if not levels.load_level('/Game/WarlockStory/Dev/Highland/L_TarnTrail_WP'): raise RuntimeError('trail')
descs=wp.get_actor_descs()
if descs: wp.load_actors([a.guid for a in descs])
n=0
for a in actors.get_all_level_actors():
    label=a.get_actor_label()
    if not label.startswith(('Bedrock ','Outcrop ','Shale ','Oak ','Escarpment ','Shore slate ','Valley oak ')):continue
    n+=1
    p=a.get_actor_location()
    x,y,z=p.x/100,p.y/100,p.z/100
    h=surface(x,y)
    if z-h>.1 or (x>112 and label.startswith(('Bedrock ','Outcrop '))):
        unreal.log(f'GroundGap {label} {x:.2f} {y:.2f} base={z:.2f} soil={h:.2f} air={z-h:.2f} old={old(x,y):.2f}')
unreal.log(f'Checked {n} instances')
