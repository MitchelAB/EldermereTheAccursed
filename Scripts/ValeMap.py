"""Compose only the separate development map. Never mutate a previous or campaign level."""
import unreal as u
from pathlib import Path
import json
folder='/Game/Valemere'
level=folder+'/L_ValemereStudy'
root=Path(__file__).resolve().parents[1]/'Assets'/'Valemere'
d=json.loads((root/'Layout.json').read_text())
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
if u.EditorAssetLibrary.does_asset_exist(level):
    assert levels.load_level(level)
    content=actors.get_all_level_actors()
    assert any(a.actor_has_tag('Valemere') for a in content)
    assert any(a.actor_has_tag('Fold') for a in content)
    import hashlib
    previous=Path(__file__).resolve().parents[1]/"Content"/"Valemere"/"L_ValemereStudy.umap"
    assert hashlib.sha256(previous.read_bytes()).hexdigest()=='197e70a83f98121e819c75440404b745a8a69875deb737f540db5d54750cca78', 'Keep unverified map changes'
    generated=[a for a in content if isinstance(a,(u.PlayerStart,u.NavMeshBoundsVolume,u.StaticMeshActor,u.PointLight,u.DirectionalLight,u.SkyLight,u.SkyAtmosphere,u.ExponentialHeightFog))]
    assert actors.destroy_actors(generated)
else:
    assert levels.new_level(level)
def place(cls,x,y,z,yaw=0):
    p=u.Vector(100*x,100*y,100*z)
    a=actors.spawn_actor_from_class(cls,p,u.Rotator(yaw=yaw))
    a.set_actor_location_and_rotation(p,u.Rotator(yaw=yaw),False,False)
    return a
cache={k:u.load_asset(folder+'/SM_'+k) for k in d['parts']}
def put(mesh,x,y,z,yaw,scale):
    a=place(u.StaticMeshActor,x,y,z,yaw)
    c=a.static_mesh_component
    c.set_static_mesh(mesh)
    a.set_actor_scale3d(u.Vector(*scale))
    return a,c
x,y,z=d['start']
start=place(u.PlayerStart,x,y,z+1.08,33)
start.tags=['Valemere','GeneratedStudy']
nav=place(u.NavMeshBoundsVolume,0,0,3)
_,size=nav.get_actor_bounds(False)
nav.set_actor_scale3d(u.Vector(4260/size.x,3050/size.y,1600/size.z))
for i,(key,x,y,z,yaw,s,fade) in enumerate(d['sites']):
    actor,m=put(cache[key],x,y,z,yaw,[s]*3)
    actor.tags=[key,'Sight'] if fade else [key]
    m.set_collision_profile_name('BlockAll' if key=='Fold' else 'NoCollision')
    if key in ('Bramble','Sedge','Fir','Thorn0','Thorn1','Crag'):
        detail=key in ('Bramble','Sedge')
        if detail:m.set_editor_property('cast_shadow',False)
        m.set_editor_property('ld_max_draw_distance',3100. if detail else 5200.)
    if i%300==0:u.log('VALE placed '+str(i))
cube=u.load_asset('/Engine/BasicShapes/Cube')
for sign in (-1,1):
    d['walls'].extend([[sign*41,0,3,1,68,36,0],[0,sign*29,3,86,1,36,0]])
for x,y,z,a,b,c,yaw in d['walls']:
    actor,m=put(cube,x,y,z,yaw,(a,b,c))
    actor.set_actor_hidden_in_game(True)
    actor.tags=['TallBlock']
    m.set_editor_property('cast_shadow',False)
    m.set_collision_profile_name('BlockAll')
for x,y,z in d['lights']:
    l=place(u.PointLight,x,y,z).get_component_by_class(u.PointLightComponent)
    l.set_mobility(u.ComponentMobility.MOVABLE)
    l.set_editor_property('light_color',u.Color(r=255,g=161,b=78,a=255))
    l.set_editor_property('intensity',16.)
    l.set_editor_property('attenuation_radius',537.)
    l.set_editor_property('cast_shadows',False)
def sun(pitch,yaw,color,power,shadow):
    a=place(u.DirectionalLight,0,0,18)
    a.set_actor_rotation(u.Rotator(pitch=pitch,yaw=yaw),False)
    c=a.get_component_by_class(u.DirectionalLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_property('light_color',u.Color(r=color[0],g=color[1],b=color[2],a=255))
    c.set_editor_property('forward_shading_priority',1 if shadow else 0)
    c.set_editor_property('intensity',power)
    c.set_editor_property('cast_shadows',shadow)
sun(-48,-119,(185,204,223),1.87,True)
sun(-57,42,(174,188,216),.78,False)
sky=place(u.SkyLight,0,0,14).get_component_by_class(u.SkyLightComponent)
sky.set_mobility(u.ComponentMobility.MOVABLE)
sky.set_editor_property('intensity',.82)
place(u.SkyAtmosphere,0,0,10)
fog=place(u.ExponentialHeightFog,0,0,7).get_component_by_class(u.ExponentialHeightFogComponent)
fog.set_editor_property('fog_density',.134)
fog.set_editor_property('fog_height_falloff',.23)
fog.set_editor_property('fog_inscattering_luminance',u.LinearColor(.155,.185,.205,1))
fog.set_editor_property('start_distance',410.)
for item in actors.get_all_level_actors():
    if isinstance(item,u.RecastNavMesh):assert actors.destroy_actor(item)
assert levels.save_current_level()
u.log("VALE MAP PASS "+str(len(actors.get_all_level_actors())))
