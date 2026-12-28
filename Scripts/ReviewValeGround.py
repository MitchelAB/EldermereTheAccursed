"""Standalone editor process only. Never save the modified level."""
import sys,time,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from CreateHighlandWalk import DEST, imported, load
import unreal as u
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
E=u.get_editor_subsystem(u.EditorActorSubsystem)
V,R=u.Vector,u.Rotator
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Assets/VillageKit'))
from vale_field import height
def info(*args): u.log('VALE '+' '.join(map(str,args)))
assert L.load_level('/Game/WarlockStory/Campaign/L_FirstPassage')
def at(x,y,z):return V(1335+x*100,630+y*100,153+100*(height(x,y)+z))
def pose(x,y,z,tx,ty,tz):
    a=at(x,y,z)
    return a,u.MathLibrary.find_look_at_rotation(a,at(tx,ty,tz))
cam=E.spawn_actor_from_class(u.CameraActor,*pose(85,17,11,94,44,2))
cam.set_actor_label('VillagerReviewCamera')
cam.tags=['VillagerCamera']
cam.camera_component.set_field_of_view(70)
settings=L.get_play_settings()
settings.set_editor_property('play_number_of_clients',1)
settings.set_editor_property('play_net_mode',u.PlayNetMode.PIE_STANDALONE)
info('begin PIE')
L.editor_request_begin_play_with_settings(settings)
t0=time.monotonic()
state=0
def finish():
    u.unregister_slate_post_tick_callback(handle)
    if L.is_in_play_in_editor(): L.editor_request_end_play()
    u.EditorPythonScripting.set_keep_python_script_alive(False)
def tick(dt):
    global state,t0
    try:
        age=time.monotonic()-t0
        if age>150: raise RuntimeError('PIE timeout')
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        if not world: return
        pc=u.GameplayStatics.get_player_controller(world,0)
        if not pc: return
        camera=u.GameplayStatics.get_all_actors_with_tag(world,'VillagerCamera')[0]
        def cmd(s): u.SystemLibrary.execute_console_command(world,s,pc)
        if state==0:
            pc.set_view_target_with_blend(camera,0)
            cmd('DisableAllScreenMessages')
            cmd('ShowHUD')
            cmd('r.ScreenPercentage 100')
            info('PIE world',world,pc)
            state=1
            t0=time.monotonic()
        elif state==1 and age>7:
            cmd('HighResShot 1920x1080 filename=E:/Codex/Saved/Artifacts/ValeCrofts.png')
            state=2
        elif state==2 and age>10:
            camera.set_actor_location_and_rotation(*pose(105,28,6,142,22,16),False,True)
            state=3
        elif state==3 and age>13:
            cmd('HighResShot 1920x1080 filename=E:/Codex/Saved/Artifacts/ValeKeep.png')
            state=4
        elif state==4 and age>16:
            camera.set_actor_location_and_rotation(*pose(87,31,1.7,88,39,2),False,True)
            state=5
        elif state==5 and age>19:
            cmd('HighResShot 1920x1080 filename=E:/Codex/Saved/Artifacts/ValeStreet.png')
            state=6
        elif state==6 and age>22:
            info('done')
            finish()
    except Exception:
        info(traceback.format_exc())
        finish()
handle=u.register_slate_post_tick_callback(tick)
u.EditorPythonScripting.set_keep_python_script_alive(True)
