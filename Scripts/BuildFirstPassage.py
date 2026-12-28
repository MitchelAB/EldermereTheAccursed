"""Campaign-only version of the tutorial with a contiguous provisional Valemere approach."""
import sys,random,math
from pathlib import Path
import unreal as u
root=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(root/'Scripts'),str(root/'Assets/VillageKit')]
from CreateHighlandWalk import load,imported,DEST,LIB,STUDIES,BENCH,surface_material
from vale_field import path,height,crofts,keep,keep_base

src='/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout'
dest='/Game/WarlockStory/Campaign/L_FirstPassage'
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level(dest) if LIB.does_asset_exist(dest) else levels.new_level_from_template(dest,src)
assert u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world().get_path_name().startswith(dest+'.')
by={a.get_actor_label():a for a in actors.get_all_level_actors()}
for label,a in list(by.items()):
    if label.startswith(('Corruption trial','Staging Void conduit','Staging Blood conduit')) or label in (
        'Void conduit stand','Blood conduit stand','Staging conduit pedestal','Exterior landing stopping wall') or isinstance(a,u.TextRenderActor):
        assert actors.destroy_actor(a)
        continue
    for c in a.get_components_by_class(u.TextRenderComponent):
        c.set_hidden_in_game(True)
def place(cls,label,pos,yaw=0):
    obj=by.get(label) or actors.spawn_actor_from_class(cls,u.Vector(*pos),u.Rotator(yaw=yaw))
    obj.set_actor_label(label)
    obj.set_actor_location(u.Vector(*pos),False,False)
    obj.set_actor_rotation(u.Rotator(yaw=yaw),False)
    return obj
def prop(label,mesh,pos,scale=1,mat=None,block=False,yaw=0):
    a=place(u.StaticMeshActor,label,pos,yaw)
    c=a.static_mesh_component
    c.set_static_mesh(mesh)
    c.set_collision_profile_name('BlockAll' if block else 'NoCollision')
    if mat:
        for i,slot in enumerate(c.get_material_slot_names()):
            c.set_material(i,mat[str(slot)] if isinstance(mat,dict) else mat)
    a.set_actor_scale3d(u.Vector(*(scale if isinstance(scale,tuple) else [scale]*3)))
    return a
stone=load(BENCH+'/M_VigilCross')
slate=load(DEST+'/M_HighlandSlate')
palette={'FontStone':stone,'FontIron':load(STUDIES+'M_GraveIron'),'FontTrim':load(STUDIES+'M_GraveBrass'),'CryptOak':load(BENCH+'/M_BenchmarkOak')}
dagger=imported('VillageKit','SM_OutlawDagger')
for i,slot in enumerate(dagger.get_editor_property('static_materials')):
    key=str(slot.get_editor_property('material_slot_name'))
    dagger.set_material(i,load(STUDIES+'M_'+key))
assert LIB.save_loaded_asset(dagger,False)
arch=imported('VillageKit','SM_CryptExitArch')
prop('West pass arch',arch,(1140,630,153),1,palette)
cube=load('/Engine/BasicShapes/Cube')
def block(label,p,size,mat=stone):
    return prop(label,cube,p,tuple(v/100 for v in size),mat,True)
block('Stair canopy',(985,630,442),(335,322,48))
# Turn the south arcade into a dogleg. The path to the boss runs down
# the east aisle, across the low gallery and back up to the altar.
by['Dungeon outer side -885'].set_actor_location(u.Vector(0,-1900,150),False,False)
block('Undercroft floor',(0,-1410,-21),(1800,1030,40),load(BENCH+'/M_VigilFloor'))
block('Undercroft vault',(0,-1370,460),(1830,1120,44))
for side in (-1,1):
    block('Undercroft flank '+str(side),(885*side,-1370,215),(40,1080,446))
block('South upper course',(0,-1900,360),(1800,34,180))
block('Gallery return',(0,-1200,215),(1120,38,450))
block('Gallery divide',(-295,-1680,215),(37,415,450))
# Leave a west-side passage around the return and a north-side gap at the divide.
by['South arcade east wall'].set_actor_scale3d(u.Vector(7.1,.28,2.66))
by['South arcade east wall'].set_actor_location(u.Vector(526,-355,133),False,False)
# Keep boss chamber separate until the player comes around the gallery.
block('Chancel screen',(0,-678,215),(35,684,440))
block('Chancel lock',(0,-1090,215),(35,220,440))
by['South arcade west wall'].set_actor_scale3d(u.Vector(6.3,.28,2.66))
by['South arcade west wall'].set_actor_location(u.Vector(-159,-355,133),False,False)
block('West jamb',(-791,-355,140),(174,28,280))
gate=place(u.WarlockStoryDungeonBlockoutDoor,'Gallery seal',(-589,-355,122),90)
gate.set_editor_property('required_practice_gate',u.Name('Practice.Tutorial.Finished'))
gate.set_editor_property('tags',[u.Name('GalleryGate')])
door=gate.get_component_by_class(u.StaticMeshComponent)
door.set_static_mesh(cube)
door.set_material(0,palette['CryptOak'])
door.set_relative_scale3d(u.Vector(.29,2.32,2.44))
for i,(x,y,yaw) in enumerate([(-589,-355,90),(-715,-1160,90),(713,-1160,90),(200,-1456,0)]):
    prop('Gallery vault '+str(i),arch,(x,y,0),(.9,.92,.96),palette,False,yaw)
for i,x in enumerate(range(-740,810,220)):
    block('Gallery rib '+str(i),(x,-1550,413),(31,665,32))
    block('Gallery pier '+str(i),(x,-1847,204),(38,48,409))
    block('Gallery plinth '+str(i),(x,-1847,32),(56,68,64))
# Gate-shaped gaps lead around a western pier to the south-east approach.
for i,(x,y) in enumerate([(-690,-770),(-720,-1460),(80,-1630),(620,-1460),(130,-880)]):
    lamp=place(u.PointLight,'Gallery lamp '+str(i),(x,y,227)).light_component
    lamp.set_mobility(u.ComponentMobility.MOVABLE)
    lamp.set_light_color(u.LinearColor(1,.54,.22,1))
    lamp.set_editor_property('intensity',57.)
    lamp.set_editor_property('attenuation_radius',520.)
    lamp.set_cast_shadows(False)
# Exterior. One metre per terrain sample, a path down to a lake and high ridge.
ground=surface_material('ValeGrass',"""
float2 q=m.xy-float2(13.35,6.30);
float lane=abs(q.y-9*sin(q.x*.056)+4*sin(q.x*.125));
float n=field.cloud(q*.36);
float d=field.cloud(q*4.8);
float3 turf=lerp(float3(.038,.082,.018),float3(.35,.40,.093),saturate(n*1.4+d*.5-.42));
float3 dirt=lerp(float3(.11,.072,.042),float3(.56,.37,.19),d);
float3 col=lerp(dirt,turf,smoothstep(1.1,2.1,lane+d*.54));
return float4(col*(.69+.36*field.n(q*52)),.86);
""")
grass=surface_material('ValeBlade',"""
float t=field.cloud(m.xy*.61);
return float4(lerp(float3(.052,.14,.029),float3(.44,.47,.095),t),.76);
""",True)
def at(x,y,z=0):return (1335+x*100,630+y*100,153+(height(x,y)+z)*100)
prop('Valemere meadow',imported('VillageKit','SM_ValeApproachGraded',True),at(0,0),1,ground,True)
prop('Wind grasses',imported('VillageKit','SM_ValeGrassesGraded'),at(0,0),1,grass)
prop('Vale water',load('/Engine/BasicShapes/Plane'),(10335,-3170,-1470),(65,48,1),load(DEST+'/M_HighlandTarn'))
rng=random.Random(651)
fir=load(DEST+'/SM_TarnFir')
needles={'TarnBark':load(DEST+'/M_HighlandBark'),'TarnNeedles':load(DEST+'/M_HighlandFirNeedles'),'TarnTips':load(DEST+'/M_HighlandFirSilver')}
rock=load(DEST+'/SM_SlateOutcrop')
for i in range(185):
    x=rng.uniform(6,193);y=rng.uniform(-94,94)
    if abs(y-path(x))<5 or (x<52 and abs(y)<x*.30+6) or height(x,y)<-16:continue
    prop('Woodland '+str(i),fir,at(x,y,-.28),rng.uniform(.85,1.7),needles,False,rng.uniform(0,360))
for i in range(78):
    x=rng.uniform(2,175);y=rng.choice([-1,1])*rng.uniform(12,95)
    if abs(y-path(x))>6:
        prop('Vale shale '+str(i),rock,at(x,y,-1.4),rng.uniform(.6,3.6),slate,False,rng.uniform(0,360))
# Reserve each building footprint and approach. Cull only generated scatter
# after placement to preserve the deterministic distribution elsewhere.
for item in actors.get_all_level_actors():
    if not item.get_actor_label().startswith(('Woodland ','Vale shale ')): continue
    loc=item.get_actor_location()
    x,y=(loc.x-1335)/100,(loc.y-630)/100
    dim=item.get_actor_scale3d().x
    margin=dim*(4 if item.get_actor_label().startswith('Vale shale ') else 2.4)
    if (any(math.hypot(x-cx,y-cy)<6*s+margin for cx,cy,s in crofts)
        or (abs(x-keep[0])<22+margin and abs(y-keep[1])<34+margin)
        or (78<x<100 and 21<y<35)):
        assert actors.destroy_actor(item)
for side in (-1,1):
    for i in range(18):
        prop('Exit crags '+str((side,i)),rock,at(.2,side*(15+6*i),-2), (4,4,6),slate)
    block('Backstop '+str(side),(1310,630+side*6200,0),(45,12024,6200)).set_actor_hidden_in_game(True)
    block('Rim '+str(side),(11900,630+side*10800,0),(22000,60,16000)).set_actor_hidden_in_game(True)
block('East rim',(22200,630,0),(60,23400,16000)).set_actor_hidden_in_game(True)
for i,(x,y,s) in enumerate(crofts):
    prop('Croft '+str(i),load(DEST+'/SM_WatchCottage'),at(x,y,-.12),s,
        dict(VillageStone=stone,VillageShadow=slate,VillageOak=load(DEST+'/Village/M_VillageTimber'),VillageReed=load(DEST+'/Village/M_VillageThatch'),VillageLime=load(DEST+'/Village/M_VillagePlaster')),False,-80+i*12)
if (root/'Assets/VillageKit/SM_RidgeKeep.fbx').exists():
    prop('Hilltop silhouette',imported('VillageKit','SM_RidgeKeep'),at(*keep,keep_base-height(*keep)),1,palette)
prop('Distant ranges',load(DEST+'/SM_HighlandSkyline'),(10000,0,-3500),(1.15,1.15,.86),load(DEST+'/M_HighlandPeaks'))
place(u.SkyAtmosphere,'Vale atmosphere',(0,0,0))
sun=by['Staging key light']
sun.set_actor_rotation(u.Rotator(pitch=-41,yaw=122),False)
sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sun.light_component.set_light_color(u.LinearColor(1,.81,.54,1))
sun.light_component.set_editor_property('intensity',8.)
sun.light_component.set_editor_property('atmosphere_sun_light',True)
sky=by['Staging fill'].get_component_by_class(u.SkyLightComponent)
sky.set_mobility(u.ComponentMobility.MOVABLE)
sky.set_editor_property('intensity',1.25)
fog=place(u.ExponentialHeightFog,'Valley mist',(6000,0,-1900)).get_component_by_class(u.ExponentialHeightFogComponent)
fog.set_editor_property('fog_density',.015)
fog.set_editor_property('start_distance',2100.)
clouds=surface_material('SpringSky',"""
float3 ray=normalize(m);
float2 st=ray.xy/(max(.01,ray.z)+.18);
float cloud=field.cloud(st*2.1);
float mist=field.cloud(st*8.+cloud);
float3 sky=lerp(float3(.27,.86,1.72),float3(2.4,2.1,1.57),1.-smoothstep(0.,.46,ray.z));
sky+=smoothstep(.47,.72,cloud*.77+mist*.23)*float3(2.8,2.5,2.2);
return float4(sky,1.);
""",True,True)
prop('Vale sky',load('/Engine/BasicShapes/Sphere'),(0,0,0),4100,clouds).static_mesh_component.set_cast_shadow(False)
for tag,a in by.items():
    if tag=='Practice manikin' or tag.startswith('Tutorial practice drain '):
        a.set_editor_property('tags',[u.Name('BloodProp')])
    if tag=='Tutorial remains':
        a.set_editor_property('tags',[u.Name('KingProp')])
bounds=by['Staging summon navigation']
_,ext=bounds.get_actor_bounds(False)
sc=bounds.get_actor_scale3d()
bounds.set_actor_location(u.Vector(1000,-500,200),False,False)
bounds.set_actor_scale3d(u.Vector(sc.x*2100/ext.x,sc.y*1530/ext.y,sc.z*420/ext.z))
for a in actors.get_all_level_actors():
    if isinstance(a,u.RecastNavMesh) and a.get_name()=='RecastNavMesh-Default':
        assert actors.destroy_actor(a)
from PassageLanterns import dress_gallery
dress_gallery()
assert levels.save_current_level()
u.log('First passage world saved')
