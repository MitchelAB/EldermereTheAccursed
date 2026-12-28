import unreal as u
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/Prototype/L_ArcaneTestingGrounds')
roof=None
for a in actors.get_all_level_actors():
    if a.actor_has_tag('Lintel'):roof=a
    if isinstance(a,u.PointLight):
        c=a.get_component_by_class(u.PointLightComponent)
        c.set_editor_property('light_color',u.Color(r=255,g=145,b=67,a=255))
        c.set_editor_property('intensity',32.)
    if isinstance(a,u.DirectionalLight):
        c=a.get_component_by_class(u.DirectionalLightComponent)
        c.set_editor_property('intensity',1.65)
        c.set_editor_property('light_color',u.Color(r=157,g=190,b=255,a=255))
    if isinstance(a,u.StaticMeshActor) and a.get_actor_location().z>=165 and a.static_mesh_component.get_collision_profile_name()==u.Name('BlockAll'):
        a.tags=['TrialKit','TallBlock']
if not roof:
    roof=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(0,0,362))
    roof.tags=['TrialKit','Sight','Lintel']
    roof.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
    roof.static_mesh_component.set_material(0,u.load_asset('/Game/Prototype/Fade_M_ArcaneBasalt'))
    roof.static_mesh_component.set_collision_profile_name('NoCollision')
    roof.set_actor_scale3d(u.Vector(1.85,4,.23))
assert levels.save_current_level()
u.log('LIGHT PASS')
