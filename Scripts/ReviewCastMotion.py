"""Isolated PIE facial pose checks. Never save the modified village."""
import sys,time,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from CreateHighlandWalk import DEST, imported, load
import unreal as u
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
E=u.get_editor_subsystem(u.EditorActorSubsystem)
V,R=u.Vector,u.Rotator

assert L.load_level('/Game/WarlockStory/Dev/Villages/L_Intro_Briarhaven')
def info(*args): u.log("CAST REVIEW "+" ".join(map(str,args)))
for ob in E.get_all_level_actors():
    if ob.get_actor_label()=='Path fill 0':
        ob.set_actor_location(V(389,-277,302),False,True)
        ob.light_component.set_intensity(36)
        ob.light_component.set_light_color(u.LinearColor(1,.84,.68,1))
    if isinstance(ob,u.DirectionalLight):
        ob.set_actor_rotation(R(pitch=-28,yaw=64),False)
        ob.light_component.set_intensity(2.2)
    if ob.actor_has_tag('Companion'): ob.set_actor_hidden_in_game(True)

for role,y,offset,eye in [('Escort',-104,1.65,167.75),('Assailant',-26,1.78,175.68)]:
    for asset,x,z,yaw in [('/Game/WarlockStory/Dev/Cast/SM_'+role+'Face',610-offset,164-eye,90),
                          (DEST+'/SM_VillageRainHood',610,146,180),
                          (DEST+'/SM_TravellerCoatDetail',610,90,180)]:
        ob=E.spawn_actor_from_class(u.StaticMeshActor,V(x,y,z),R(yaw=yaw))
        comp=ob.static_mesh_component
        comp.set_static_mesh(load(asset))
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        if yaw==90: ob.tags=[role+'Study']
        if role=='Assailant' and asset.endswith('Hood'):
            comp.set_material_by_name('GraveCloth',load(DEST+'/Servant/M_WornGraveShadow'))
cam=E.spawn_actor_from_class(u.CameraActor,V(473,-65,161),R())
cam.set_actor_label('VillagerReviewCamera')
cam.tags=['VillagerCamera']
cam.camera_component.set_field_of_view(54)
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
            state=1
            t0=time.monotonic()
        elif age>12 and state<=6:
            if state%2:
                pose=[(0,0,0,0,.03),(1,0,0,0,.08),(0,.23,.04,.82,.67)][state//2]
                for role in ('Escort','Assailant'):
                    ob=u.GameplayStatics.get_all_actors_with_tag(world,role+'Study')[0]
                    values=list(pose)
                    if state==5 and role=='Assailant':
                        values=[0,-.23,-.05,-.74,.35]
                    ob.static_mesh_component.set_custom_primitive_data_float_array(0,values)
            else:
                shot=['Neutral','Blink','React'][state//2-1]
                cmd('HighResShot 1920x1080 filename=E:/Codex/Saved/Artifacts/Face'+shot+'.png')
                info(shot)
            state+=1
            t0=time.monotonic()-10
        elif age>14 and state==7:
            info('done')
            finish()
    except Exception:
        info(traceback.format_exc())
        finish()
handle=u.register_slate_post_tick_callback(tick)
u.EditorPythonScripting.set_keep_python_script_alive(True)
