"""Standalone editor process only. Never save the modified level."""
import sys,time,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from CreateHighlandWalk import DEST, imported, load
import unreal as u
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
E=u.get_editor_subsystem(u.EditorActorSubsystem)
V,R=u.Vector,u.Rotator
hood=imported("VillageKit","SM_VillageMantle")
for i,slot in enumerate(hood.get_editor_property('static_materials')):
    hood.set_material(i,load(DEST+'/Servant/M_Worn'+str(slot.get_editor_property('material_slot_name'))))
u.EditorAssetLibrary.save_loaded_asset(hood,False)
assert L.load_level('/Game/WarlockStory/Dev/Villages/L_Intro_Briarhaven')
import unreal as u
def info(*args): u.log("PORTRAIT "+" ".join(map(str,args)))
lib=u.EditorAssetLibrary
root='/Game/WarlockStory/Dev/Cast/'
sub=u.get_editor_subsystem(u.MetaHumanCharacterEditorSubsystem)
asset=root+'MH_VillagerWool'
fresh=not lib.does_asset_exist(asset)
c=lib.load_asset(asset) if lib.does_asset_exist(asset) else lib.duplicate_asset('/MetaHumanCharacter/Optional/Presets/Walter',asset)
assert c
info(c)

if fresh:
    wardrobe=c.internal_collection
    for slot,folder,style in [('Hair','Hair','S_RecedeMessy'),('Eyebrows','Eyebrows','M_Unruly'),('Beard','Beards','S_Full'),('Mustache','Mustaches','S_Full')]:
        item=load('/MetaHumanCharacter/Optional/Grooms/Bindings/'+folder+'/WI_'+slot+'_'+style)
        key=wardrobe.try_add_item_from_wardrobe_item(slot,item)
        choice=u.MetaHumanPipelineSlotSelection(slot_name=slot,selected_item=key)
        info(slot,wardrobe.default_instance.try_add_slot_selection(choice))
assert sub.try_add_object_to_edit(c)
sub.assemble_for_preview(c)
skin=c.skin_settings
skin.freckles.density=.32
skin.freckles.strength=.38
skin.skin.roughness=.88
sub.commit_skin_settings(c,skin)
assert lib.save_loaded_asset(c,False)
a=sub.spawn_meta_human_actor(c)
a.set_actor_location_and_rotation(V(610,-65,0),R(yaw=90),False,True)
for m in a.get_components_by_class(u.MeshComponent):
    if m.get_name()=='Face': face=m
    info('layer',m.get_name(),m.get_class().get_name())
    if m.get_name() not in ('Face','Hair','Eyebrows','Mustache','Beard','Eyelashes','Peachfuzz'):
        m.set_visibility(False,False)
        m.set_hidden_in_game(True,False)
eye=face.get_socket_location('FACIAL_L_Eye')
info('eye',eye,face.get_socket_location('head'),face.get_socket_location('FACIAL_R_Eye'))
if eye.z>100:
    eyes=(eye+face.get_socket_location('FACIAL_R_Eye'))*.5
    a.set_actor_location(a.get_actor_location()+V(599,-65,164)-eyes,False,True)
for ob in E.get_all_level_actors():
    if ob.get_actor_label()=='Path fill 0':
        ob.set_actor_location(V(389,-277,302),False,True)
        ob.light_component.set_intensity(36)
        ob.light_component.set_light_color(u.LinearColor(1,.84,.68,1))
    if isinstance(ob,u.DirectionalLight):
        ob.set_actor_rotation(R(pitch=-28,yaw=64),False)
        ob.light_component.set_intensity(2.2)
    if ob.actor_has_tag('Companion'): ob.set_actor_hidden_in_game(True)
def part(name,x,y,z,pitch=0,roll=0):
    mesh=load(DEST+'/'+('' if '/' in name else 'SM_')+name)
    o=E.spawn_actor_from_class(u.StaticMeshActor,V(610-x,-65-y,z),R(pitch=pitch,yaw=180,roll=roll))
    comp=o.static_mesh_component
    comp.set_static_mesh(mesh)
    comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return o
part('TravellerCoatDetail',0,0,90)
part('VillageMantle',1,0,146).set_actor_scale3d(V(.99,.97,.966))
# FBX handedness can swap sides. Match FVillagePerformance::Bind and
# transform the authored elbow from the actual shoulder pose (centimetres).
for k in ('A','B'):
    sleeve_name='TravellerSleeve'+k+'Detail'
    side=1 if load(DEST+'/SM_'+sleeve_name).get_bounds().origin.y>0 else -1
    sleeve=part(sleeve_name,0,19.4*side,139.4,-5,-3*side)
    elbow=u.MathLibrary.transform_location(sleeve.get_actor_transform(),V(0,4.9*side,-25.1))
    glove=part('TravellerGlove'+k,610-elbow.x,-65-elbow.y,elbow.z,13,7*side)
    gap=(glove.get_actor_location()-elbow).length()
    info('elbow',k,side,elbow,gap)
    assert gap<.1
    for bone,z in [('Thigh',90),('Shin',46),('Foot',8)]:
        part('Servant/SM_Walker'+bone+k,0,side*10,z)
cam=E.spawn_actor_from_class(u.CameraActor,V(518,-77,162),R(yaw=8))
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
            for villager in u.GameplayStatics.get_all_actors_of_class(world,a.get_class()):
                for m in villager.get_components_by_class(u.MeshComponent):
                    if m.get_name() not in ('Face','Hair','Eyebrows','Mustache','Beard','Eyelashes','Peachfuzz'):
                        m.set_hidden_in_game(True,False)
            pc.set_view_target_with_blend(camera,0)
            cmd('DisableAllScreenMessages')
            cmd('ShowHUD')
            cmd('r.ScreenPercentage 100')
            info('PIE world',world,pc)
            state=1
            t0=time.monotonic()
        elif state==1 and age>18:
            cmd('HighResShot 1920x1080 filename=E:/Codex/Saved/Artifacts/VillagerPortrait.png')
            state=2
        elif state==2 and age>22:
            camera.set_actor_location_and_rotation(V(405,-161,155),R(pitch=-6,yaw=25),False,True)
            state=3
        elif state==3 and age>26:
            cmd('HighResShot 1920x1080 filename=E:/Codex/Saved/Artifacts/VillagerLane.png')
            state=4
        elif state==4 and age>30:
            camera.set_actor_location_and_rotation(V(399,-65,141),R(pitch=-5),False,True)
            state=5
        elif state==5 and age>33:
            cmd('HighResShot 1920x1080 filename=E:/Codex/Saved/Artifacts/VillagerFront.png')
            state=6
        elif state==6 and age>37:
            info('done')
            finish()
    except Exception:
        info(traceback.format_exc())
        finish()
handle=u.register_slate_post_tick_callback(tick)
u.EditorPythonScripting.set_keep_python_script_alive(True)
