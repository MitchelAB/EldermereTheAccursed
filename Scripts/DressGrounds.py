import unreal as u
import math
lib=u.EditorAssetLibrary
mel=u.MaterialEditingLibrary
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
base='/Game/Prototype/'
kit='/Game/WarlockStory/Dev/ArcaneKit/'
level=base+'L_ArcaneTestingGrounds'
assert levels.load_level(level)
assert any(a.actor_has_tag('PavingProof') for a in actors.get_all_level_actors())
assert not any(a.actor_has_tag('TrialKit') for a in actors.get_all_level_actors()), 'Preserve finished level'
def node(mat,typ,x,y):
    return mel.create_material_expression(mat,typ,x,y)
def mask(src):
    name=base+'Fade_'+src.get_name()
    if lib.does_asset_exist(name): return u.load_asset(name)
    mat=lib.duplicate_asset(src.get_path_name().split('.')[0],name)
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
    a=node(mat,u.MaterialExpressionScalarParameter,-800,720)
    a.set_editor_property('parameter_name','Sight')
    a.set_editor_property('default_value',1.0)
    fn=node(mat,u.MaterialExpressionMaterialFunctionCall,-480,720)
    fn.set_material_function(u.load_asset('/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA'))
    assert mel.connect_material_expressions(a,'',fn,'Alpha Threshold')
    assert mel.connect_material_property(fn,'',u.MaterialProperty.MP_OPACITY_MASK)
    mel.recompile_material(mat)
    assert lib.save_loaded_asset(mat)
    return mat

def colour(name,rgb,gain):
    if lib.does_asset_exist(base+name):return
    m=u.AssetToolsHelpers.get_asset_tools().create_asset(name,base[:-1],u.Material,u.MaterialFactoryNew())
    c=node(m,u.MaterialExpressionVectorParameter,-440,0)
    c.set_editor_property('parameter_name','Tint')
    c.set_editor_property('default_value',u.LinearColor(*rgb,1.0))
    assert mel.connect_material_property(c,'',u.MaterialProperty.MP_BASE_COLOR)
    if gain:
        s=node(m,u.MaterialExpressionScalarParameter,-440,240)
        s.set_editor_property('parameter_name','Glow')
        s.set_editor_property('default_value',gain)
        mult=node(m,u.MaterialExpressionMultiply,-220,80)
        assert mel.connect_material_expressions(c,'',mult,'A')
        assert mel.connect_material_expressions(s,'',mult,'B')
        assert mel.connect_material_property(mult,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    assert lib.save_loaded_asset(m)
colour('M_Cinder',(1.,0.28,0.04),7.)
colour('M_Wool',(0.07,0.04,0.065),0.)
def place(typ,pos):
    a=actors.spawn_actor_from_class(typ,u.Vector(*pos))
    a.tags=['TrialKit']
    return a
def item(kind,pos,scale=(1,1,1),yaw=0,roll=0,fade=False,block=False,mat=None):
    a=place(u.StaticMeshActor,pos)
    c=a.static_mesh_component
    mesh=u.load_asset(kit+'SM_Arcane'+kind if not kind.startswith('/') else kind)
    assert mesh,kind
    c.set_static_mesh(mesh)
    a.set_actor_scale3d(u.Vector(*scale))
    a.set_actor_rotation(u.Rotator(roll=roll,yaw=yaw),False)
    c.set_collision_profile_name('BlockAll' if block else 'NoCollision')
    if mat:c.set_material(0,u.load_asset(mat))
    if fade:
        a.tags=['TrialKit','Sight']
        for i in range(c.get_num_materials()):
            c.set_material(i,mask(c.get_material(i)))
    return a
cube='/Engine/BasicShapes/Cube'
def solid(pos,size,hidden=True,roll=0):
    a=item(cube,pos,tuple(v/100 for v in size),roll=roll,block=True,mat=kit+'M_ArcaneWeathered')
    a.set_actor_hidden_in_game(hidden)
    if hidden: a.static_mesh_component.set_editor_property('cast_shadow',False)
    return a
for a in actors.get_all_level_actors():
    if isinstance(a,u.PlayerStart):a.set_actor_location(u.Vector(-720,-260,100),False,False)
    if isinstance(a,u.DirectionalLight):
        c=a.get_component_by_class(u.DirectionalLightComponent)
        c.set_editor_property('intensity',3.4)
        c.set_editor_property('light_color',u.Color(185,205,255,255))
        a.set_actor_rotation(u.Rotator(pitch=-45,yaw=103),False)
    if a.actor_has_tag('PavingProof'):a.static_mesh_component.set_collision_profile_name('NoCollision')
# Continuous collision underneath inset joints and irregular cobbles.
solid((0,0,-30),(4400,3600,60))
for x in range(-2000,2001,400):
    for y in range(-1600,1601,400):
        if (x,y)!=(0,0):item('Floor',(x,y,0),yaw=90*((x//400+2*y//400)%4))
for sign in (-1,1):
    for i in range(-5,6):
        item('RuinedWall' if i%3 else 'Wall',(400*i,sign*1770,0),fade=True)
    for i in range(-4,5):
        item('RuinedWall',(sign*2170,400*i,0),yaw=90,fade=True)
    solid((0,sign*1770,180),(4400,60,360))
    solid((sign*2170,0,180),(60,3600,360))
    solid((0,sign*955,186),(60,1650,372))
    for i in range(4):
        item('Wall',(0,sign*(335+400*i),0),yaw=90,fade=True)
    for x in (-1750,-950,950,1750):
        item('Pillar',(x,sign*1660,0),fade=True)
        solid((x,sign*1660,170),(76,76,340))
    for y in (-810,810):
        item('Pillar',(sign*650,y,0),fade=True)
        solid((sign*650,y,175),(82,82,350))
item('Ogive',(0,0,0),yaw=90,fade=True)
# West gallery. Two walkable approaches to the same elevated landing.
for i in range(9):
    solid((-1550,620+i*42,9*(i+1)),(430,42,18*(i+1)),False)
solid((-1390,1320,81),(1020,686,162),False)
rise=162
length=520
theta=math.atan2(rise,length)
solid((-1080,717,81-10/math.cos(theta)),(370,math.hypot(length,rise),20),False,-math.degrees(theta))
for x,y in [(-1550,1450),(1630,1270),(-1740,-1300),(1710,-1190)]:
    item('Altar',(x,y,162 if y==1450 else 0),fade=True)
    solid((x,y,42+(162 if y==1450 else 0)),(165,104,84))
for x,y in [(-112,-198),(-112,198),(112,-198),(112,198),(-650,-740),(650,-740),(650,740),(-650,740),(-1680,-1200),(1650,1160),(1620,-1110),(-1940,300)]:
    item(cube,(x,y,58),(.16,.16,1.16),mat=kit+'M_ArcaneIron')
    item('/Engine/BasicShapes/Sphere',(x,y,128),(.15,.15,.36),mat=base+'M_Cinder')
    l=place(u.PointLight,(x,y,152)).get_component_by_class(u.PointLightComponent)
    l.set_mobility(u.ComponentMobility.MOVABLE)
    l.set_editor_property('light_color',u.Color(255,154,79,255))
    l.set_editor_property('intensity',4100.)
    l.set_editor_property('attenuation_radius',570.)
    l.set_editor_property('cast_shadows',False)
sky=place(u.SkyLight,(0,0,850)).get_component_by_class(u.SkyLightComponent)
sky.set_mobility(u.ComponentMobility.MOVABLE)
sky.set_editor_property('intensity',0.7)
place(u.SkyAtmosphere,(0,0,0))
fog=place(u.ExponentialHeightFog,(0,0,40)).get_component_by_class(u.ExponentialHeightFogComponent)
fog.set_editor_property('fog_density',0.014)
assert levels.save_current_level()
u.log('GROUNDS PASS '+str(len(actors.get_all_level_actors())))
