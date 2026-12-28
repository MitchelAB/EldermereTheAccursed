"""Hand-placed burial plan. Coordinates are metres, using UE axes. Only rebuild our generated map."""
import unreal as u
from pathlib import Path
import math,json,random,sys
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
from ValeMeshImport import load_kit
home=here.parent/'Assets'/'Crypt02'
dest='/Game/Crypt02'
layout=dest+'/L_BriarhavenCrypt'
lib=u.EditorAssetLibrary
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
specs=json.loads((home/'Kit.json').read_text())
for v in specs.values():v['min']=[]
meshes=load_kit(u,dest,specs,lambda k:home/('SM_'+k+'.fbx'),u.load_asset('/Game/Valemere/M_Pigment'))
for i in range(3):
    key='RoadStone'+str(i)
    meshes[key]=u.load_asset('/Game/Road02/SM_'+key)
    assert meshes[key]
meshes['Block']=u.load_asset('/Engine/BasicShapes/Cube')
if lib.does_asset_exist(layout):
    assert levels.load_level(layout)
    old=actors.get_all_level_actors()
    assert any(a.actor_has_tag('Crypt02') for a in old)
    assert actors.destroy_actors([a for a in old if a.actor_has_tag('Crypt02')])
else:assert levels.new_level(layout)
def actor(cls,x,y,z,yaw=0,pitch=0):
    p=u.Vector(x*100,y*100,z*100);r=u.Rotator(yaw=yaw,pitch=pitch)
    a=actors.spawn_actor_from_class(cls,p,r)
    a.set_actor_location_and_rotation(p,r,False,False)
    a.tags=['Crypt02']
    return a
def put(key,x,y,z=0,yaw=0,scale=1,fade=False,pitch=0):
    a=actor(u.StaticMeshActor,x,y,z,yaw,pitch)
    c=a.static_mesh_component
    c.set_static_mesh(meshes[key])
    a.set_actor_scale3d(u.Vector(*(scale if isinstance(scale,tuple) else (scale,)*3)))
    a.tags=['Crypt02',key]+(['Sight'] if fade else [])
    if key=='Block':
        c.set_collision_profile_name('BlockAll')
        a.set_actor_hidden_in_game(True)
        c.set_editor_property('cast_shadow',False)
    else:
        c.set_collision_profile_name('NoCollision')
        if key in ('Roots','Spall','Inlay','Pall','Paving0','Paving1','Paving2'):c.set_editor_property('cast_shadow',False)
    return a
def solid(x,y,a,b,z=0,h=6,yaw=0):
    obj=put('Block',x,y,z+h/2,yaw,(a,b,h))
    obj.tags=['Crypt02','TallBlock']
def deck(x,y,a,b,z=0):
    put('Block',x,y,z-.21,0,(a,b,.42))
    # Fold rock strata beneath the cutaway. No collision, no movement or new shadow passes.
    edge=random.Random(f'{x},{y}')
    for flip in [False,True]:
        d,w=(b,a) if flip else (a,b)
        n=math.ceil(d/3)
        for side in [-1,1]:
            for i in range(n):
                u1=(i+.5)*d/n-d/2
                v=side*(w/2+edge.uniform(-.25,.52))
                ox,oy=(v,u1) if flip else (u1,v)
                c=put('RoadStone'+str(edge.randrange(3)),x+ox,y+oy,z-2.46,edge.uniform(0,360),(edge.uniform(3.7,5.1),4.73,6.0),False,edge.uniform(-8,8))
                c.static_mesh_component.set_editor_property('cast_shadow',False)
                # The broken top course falls away into a darker shelf, then disappears in fog.
                if i%2==0:
                    shelf=put('RoadStone'+str(edge.randrange(3)),x+ox*1.19,y+oy*1.19,z-edge.uniform(6.4,8.3),edge.uniform(0,360),(8.5,7.8,11.),False,edge.uniform(-12,12))
                    shelf.static_mesh_component.set_editor_property('cast_shadow',False)
    nx,ny=max(1,round(a/4)),max(1,round(b/4))
    for i in range(nx):
        for j in range(ny):
            put('Paving'+str(random.randrange(3)),x-a/2+(i+.5)*a/nx,y-b/2+(j+.5)*b/ny,z,random.choice([0,180]),(a/nx/4,b/ny/4,1))
def wall(x,y,length,yaw,z=0,broken=False):
    if length<.15:return
    solid(x,y,length,.52,z,6,yaw)
    n=max(1,round(length/3))
    for i in range(n):
        t=(i+.5)*length/n-length/2
        px=x+(0 if yaw else t);py=y+(t if yaw else 0)
        put('Course'+str(random.randrange(3)),px,py,z,0 if not yaw else 90,(length/n/3,1,random.uniform(.67,1.0) if broken else 1),True)
        if i and length>5:
            put('Pier',px-(0 if yaw else length/n/2),py-(length/n/2 if yaw else 0),z,0,(.79,.79,1),True)
def light(x,y,z,intensity=19,r=490,color=(255,157,75)):
    c=actor(u.PointLight,x,y,z).get_component_by_class(u.PointLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    for k,v in [('light_color',u.Color(r=color[0],g=color[1],b=color[2],a=255)),('attenuation_radius',float(r)),('intensity',float(intensity)),('cast_shadows',False)]:c.set_editor_property(k,v)
def lamp(x,y,z=0):
    put('Lantern',x,y,z,fade=True)
    light(x,y,z+1.64,25)
def tomb(x,y,yaw=0,z=0):
    put('Reliquary',x,y,z,yaw,1,True);solid(x,y,2.55,1.18,z,1.15,yaw)
    light(x+.8*math.cos(math.radians(yaw)),y+.8*math.sin(math.radians(yaw)),z+1.35,5,247)
def pier(x,y):
    put('Pier',x,y,fade=True);solid(x,y,1.1,1.1)
def room(name,x1,x2,y1,y2,doors,z=0):
    # openings specify their centre on the varying axis
    x,y=(x1+x2)/2,(y1+y2)/2
    deck(x,y,x2-x1,y2-y1,z)
    for side,pos,lo,hi,rot in [('W',x1,y1,y2,90),('E',x2,y1,y2,90),('S',y1,x1,x2,0),('N',y2,x1,x2,0)]:
        gaps=[(lo,hi)]
        if side in doors:
            mid=doors[side]
            gaps=[(lo,mid-1.5),(mid+1.5,hi)]
            put('Archivolt',pos if rot else mid,mid if rot else pos,z,rot,1,True)
        for a,b in gaps:wall(pos if rot else (a+b)/2,(a+b)/2 if rot else pos,b-a,rot,z,name=='Breach')
    for i,(xx,yy) in enumerate([(x1+.48,y1+.48),(x2-.48,y1+.48),(x1+.48,y2-.48),(x2-.48,y2-.48)]):
        put('Pier',xx,yy,z,0,.96,True)
        put('Spall',xx,yy,z,random.randrange(360),1.36)
        if i%2:put('Roots',xx-.27,yy,z,random.randrange(360),1,True)
    u.log('CRYPT ROOM '+name)
def corridor(x1,x2,y1,y2,vertical=False):
    x=(x1+x2)/2;y=(y1+y2)/2
    deck(x,y,x2-x1,y2-y1)
    if vertical:
        for p in [x1,x2]:wall(p,y,y2-y1,90)
    else:
        for p in [y1,y2]:wall(x,p,x2-x1,0)
random.seed(2002)
# First combat court is the material, framing and combat readability benchmark.
room('Catacombs',-53,-37,-9,9,dict(W=0,E=0,N=-45))
put('Inlay',-45,0,0,0,.91)
for x in [-50,-45,-40]:
    for y in [-5.4,5.4]:
        if x==-45 and y>0:continue
        tomb(x,y,90 if x!=-45 else 0)
        put('Spall',x+.61,y+.87,0,34,.82)
for x in [-51.4,-48.4,-45.4,-42.4,-39.4]:
    put('Niche',x,-8.51,0,180,1,True)
    if x not in (-45.4,-48.4):put('Niche',x,8.5,0,0,1,True)
for x in [-49,-41]:
    for y in [-3.45,3.45]:pier(x,y)
for x,y in [(-51.25,2.65),(-38.65,-2.7),(-46.95,7.8),(-46.4,-7.4)]:lamp(x,y)
for x in [-51,-39]:
    put('Roots',x,-8.41,0,0,1,True)
    put('Pall',-37.64,(-1 if x==-51 else 1)*3,0,0,1,True)
light(-45,0,3.5,22,640,(143,182,206))
room('Breach',-71,-58,-24.5,-11.5,dict(N=-64.5))
corridor(-66.2,-62.8,-11.5,-7,True)
room('Whisper',-71.5,-57.5,-7,7,dict(S=-64.5,E=0))
corridor(-57.5,-53,-1.8,1.8)
corridor(-46.8,-43.2,9,13.75,True)
room('Ossuary',-51.5,-38.5,13.75,26.75,dict(S=-45))
corridor(-37,-31.5,-1.8,1.8)
room('Ritual',-31.5,-16.5,-8.45,8.45,dict(W=0,E=0,S=-24))
corridor(-25.8,-22.2,-13.5,-8.45,True)
room('Vault',-30,-18,-24.8,-13.5,dict(N=-24))
corridor(-16.5,-11,-1.8,1.8)
room('Gallery',-11,5,-8,8,dict(W=0,E=0))
corridor(5,11,-1.8,1.8)
room('Vigil',11,35.5,-13.5,13.5,dict(W=0,E=0))
# The last corridor climbs 1.6 m. Invisible continuous ramp under dressed steps.
deck(36.75,0,2.5,4)
for p in [-2,2]:wall(39.75,p,8.5,0)
put('Block',41,0,.6,0,(6.21,4,.39),False,math.degrees(math.atan2(1.6,6)))
put('Ascent',41,0)
room('Daylight',44,59,-6,6,dict(W=0),1.6)
# A cold shaft from the broken road, buried timber and roots mark the fall.
for i in range(24):
    a=i*.85
    x=-64.5+math.cos(a)*random.uniform(3.4,5.4);y=-18+math.sin(a)*random.uniform(3.4,5.4)
    if y>-18 and abs(x+64.5)<1.7:continue
    put('Spall',x,y,0,i*17,random.uniform(.65,1.83))
    if i%3==0:put('Ruin',x,y,0,i*15,.76,True);solid(x,y,.76,.76)
for i in range(7):put('Roots',-69+i*1.6,-23.9,0,0,1,True)
light(-64.5,-18,3.8,47,825,(144,183,215))
lamp(-66.58,-12.36)
# Paired sarcophagi, a broken funeral procession and a circle at the whisper.
for x in [-69.35,-60.2]:
    for y in [3.9,-3.9]:tomb(x,y)
put('Inlay',-63.62,0,0,0,1.1)
for y in [-2.45,2.45]:lamp(-58.5,y)
light(-62,0,2.5,14,460,(163,123,238))
for x in [-49,-46,-43,-40]:
    for y in [18.5,22.5]:
        if x in (-49,-40):tomb(x,y,90)
    put('Niche',x,26.24,0,0,1.07,True)
for x in [-47,-43]:lamp(x,24)
put('Reliquary',-45,24,0)
put('Inlay',-45,21,0,0,.6)
# Ritual hall, worn processional rings, bronze shroud and branching side-vault.
put('Inlay',-24,0,0,0,1.36)
for y in [-5.8,5.8]:
    for x in [-29,-19]:
        pier(x,y);put('Pall',x-.61,y,0,0,1,True)
    lamp(-17.9,y*.52)
    tomb(-27.7,y,90)
for x in [-27,-21]:
    put('Roots',x,-7.96,0,0,1,True)
    pier(x,7.4)
light(-16.9,0,2.27,15,461,(153,96,214))
for x in [-28,-20]:
    for y in [-16,-19,-22]:put('Niche',x,y,0,90 if x==-28 else -90,1,True)
    lamp(x,-22)
tomb(-24,-22.47)
put('Inlay',-24,-19,0,0,.76)
# Gallery with real cover, then an open arena with perimeter obstacles only.
for x in [-7,1]:
    for y in [-5.74,5.74]:pier(x,y);lamp(x,y*.72)
for x in [-9,-5,-1,3]:put('Niche',x,7.5,0,0,1,True)
for i in range(12):
    a=i*math.pi/6
    x=23.25+math.cos(a)*10.45;y=math.sin(a)*11.78
    if i in (0,6):continue
    pier(x,y)
    put('Spall',x-.52,y-.64,0,i*39,1.65)
    if i%2:lamp(x-.5,y*.85)
    else:put('Pall',x-.61,y,0,0,1,True)
for x in [15,19,23,27,31]:
    put('Roots',x,12.94,0,0,1,True)
    tomb(x,-11.75)
for w in [1.2,2.4]:put('Inlay',23.25,0,0,0,w)
light(23.25,0,5,54,1040,(132,173,214))
for x in [12.3,34.25]:
    for y in [-2.49,2.49]:lamp(x,y)
for y in [-3.85,3.85]:
    for x in [46.5,51,55.5]:
        put('Spall',x,y,1.6,random.randrange(360),1.4)
        put('Roots',x,y,1.6,0,.92,True)
    lamp(46.5,y,1.6)
light(55,0,4.9,94,1010,(191,218,236))
put('Archivolt',56.6,0,1.6,90,1,True)
actor(u.PlayerStart,-64.5,-18,1.1,90)
nav=actor(u.NavMeshBoundsVolume,-6,0,1)
_,size=nav.get_actor_bounds(False)
nav.set_actor_scale3d(u.Vector(6800/size.x,2950/size.y,340/size.z))
for pitch,yaw,col,power,sh in [(-53,-125,(159,185,213),1.32,True),(-55,24,(177,187,209),.53,False)]:
    c=actor(u.DirectionalLight,0,0,14,yaw,pitch).get_component_by_class(u.DirectionalLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_property('intensity',power)
    c.set_editor_property('light_color',u.Color(r=col[0],g=col[1],b=col[2],a=255))
    c.set_editor_property('forward_shading_priority',1 if sh else 0)
    c.set_editor_property('cast_shadows',sh)
fog=actor(u.ExponentialHeightFog,0,0,-2.6).get_component_by_class(u.ExponentialHeightFogComponent)
fog.set_editor_property('fog_density',.16)
fog.set_editor_property('fog_height_falloff',1.45)
fog.set_editor_property('fog_inscattering_luminance',u.LinearColor(.00065,.0011,.00225,1))
fog.set_editor_property('start_distance',615.)
for a in actors.get_all_level_actors():
    if isinstance(a,u.RecastNavMesh):assert actors.destroy_actor(a)
assert levels.save_current_level()
u.log('BURIAL MAP PASS '+str(len(actors.get_all_level_actors())))
