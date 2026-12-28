"""Fit the hillside crypt and cottage workyard to the existing Valemere study."""
from pathlib import Path
import hashlib,json,math,sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ValeTerrain import rot,on_fold,buildings,dist,clearance
from ValeDressing import folder,level,map_name,path,base,placements
from ValeMeshImport import load_kit

yard=json.loads((folder/'Workyard/Kit.json').read_text())
feet=json.loads((folder/'Workyard/Ground.json').read_text())
crypt=json.loads((folder/'Threshold/Kit.json').read_text())
steps=json.loads((folder/'Threshold/Steps.json').read_text())
(_,cx,cy,cz,yaw,scale,_),=[s for s in base['sites'] if s[0]=='Crypt']
toe,start,n=steps['toe'],steps['start'],steps['count']
travel=n*steps['run']
climb=n*steps['rise']
angle=math.atan2(climb,travel)
def source(key):
    return folder/('Workyard' if key in yard else 'Threshold')/('SM_'+key+'.fbx')

def sample(a,b):
    x,y=rot(cx,cy,yaw,a,b)
    return x,y,cz+toe+(a-start)*climb/travel

def check():
    # Along and across each byre wall, then the solid core (excluding tools and chips).
    choices=[('Woodpile',2,.91,2.75,0,0,1.70,.57),
             ('ChoppingBlock',2,-1.17,3.32,-29,-.08,.55,.55),
             ('RainTub',0,-.82,2.85,-6,-.06,.68,.68)]
    walls=base['walls']+[p[-1] for p in placements]
    result=[]
    for name,index,a,b,turn,offset,width,depth in choices:
        _,bx,by,t=buildings[index]
        x,y=rot(bx,by,t,a,b)
        t+=turn
        supports=[on_fold(*rot(x,y,t,i,j))-h for i,j,h in feet[name]]
        z=min(supports)-.003
        w,d,h=yard[name]['size']
        probes=[rot(x,y,t,w*i/10,d*j/10) for i in range(-5,6) for j in range(-5,6)]
        edge=min(dist(*p) for p in probes)
        space=min(clearance(*p,walls) for p in probes)
        assert max(supports)-z<.035 and edge>1.4 and space>.15,(name,edge,space,max(supports)-z)
        foot=(*rot(x,y,t,offset,0),z+(h-.24)/2,width,depth,h+.24,t)
        assert clearance(*base['start'][:2],[foot])>1.2
        walls.append(foot)
        result.append((name,x,y,z,t,foot))
        print(f'{name} support depth {(max(supports)-z)*100:.1f} cm, road offset {edge:.2f} m')
    assert all(source(k).exists() for k in [*yard,*crypt])
    assert scale==1 and math.degrees(angle)<37 and steps['rise']<.19
    # Check the walking plane against Fold and the centre of each tread.
    deltas=[]
    for i in range(91):
        for j in range(-6,7):
            px,py,pz=sample(start+i*travel/90,j*.21)
            deltas.append(pz-on_fold(px,py))
    print(f'Approach {math.degrees(angle):.2f} deg, terrain delta {min(deltas):.3f} to {max(deltas):.3f} m')
    assert min(deltas)>-.02 and max(deltas)<.48
    return result

def verify(u,actors):
    group=[a for a in actors.get_all_level_actors() if a.actor_has_tag('ValeApproach')]
    assert len(group)==8
    assert sum(a.actor_has_tag('TallBlock') for a in group)==3
    for name in [*yard,*crypt]:
        a,=[a for a in group if a.actor_has_tag(name)]
        m=a.static_mesh_component.static_mesh
        assert m.get_name()=='SM_'+name and m.get_material(0).get_name()=='M_Pigment'
    ramp,=[a for a in group if a.actor_has_tag('CryptSlope')]
    assert ramp.actor_has_tag('Fold')
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    # Measure real editor collision at 3 positions across each of 9 steps.
    # The closed door extends 3.5 cm over the last tread centre. Check
    # it separately and mirror AtScreen's TallBlock filtering for floor picks.
    blockers=[a for a in actors.get_all_level_actors() if a.actor_has_tag('TallBlock')]
    door,=[a for a in blockers if math.hypot(a.get_actor_location().x-100*cx,a.get_actor_location().y-100*cy)<1]
    p=u.Vector(100*cx,100*cy,100*(cz+1.0))
    d=u.Vector(130*math.cos(math.radians(yaw)),130*math.sin(math.radians(yaw)),0)
    closed=u.SystemLibrary.line_trace_single(world,p-d,p,u.TraceTypeQuery.ECC_VISIBILITY,
            False,[],u.DrawDebugTrace.NONE,True)
    assert closed and door in closed.to_tuple()
    errors=[]
    for i in range(n):
        for offset in (-.78,0,.78):
            x,y,z=sample(start+(i+.5)*steps['run'],offset)
            p=u.Vector(100*x,100*y,100*z)
            dz=u.Vector(0,0,80)
            hit=u.SystemLibrary.line_trace_single(world,p+dz,p-dz,u.TraceTypeQuery.ECC_VISIBILITY,
                False,blockers,u.DrawDebugTrace.NONE,True)
            assert hit is not None,(i,offset)
            info=hit.to_tuple()
            assert ramp in info or ramp.static_mesh_component in info,(i,offset,str(info))
            errors.append(abs(info[5].z-p.z))
    assert max(errors)<.25,errors
    u.log('APPROACH closed door collision PASS')
    u.log(f'APPROACH CHECK PASS 4 meshes, 3 blockers, {len(errors)} collision hits, max error {max(errors):.4f} cm')

def apply(u,sites):
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    assert levels.load_level(map_name)
    content=actors.get_all_level_actors()
    assert sum(a.actor_has_tag('ValeRoadside') for a in content)==9
    if any(a.actor_has_tag('ValeApproach') for a in content):
        verify(u,actors)
        u.log('APPROACH existing level verified without writes')
        return
    assert hashlib.sha256(level.read_bytes()).hexdigest()=='b773c5fb6403c314366b2094d01e0dd8290d880d519f7f8ccd7b3e038f57fac3'
    portal,=[a for a in content if a.actor_has_tag('Crypt')]
    assert portal.static_mesh_component.static_mesh.get_name()=='SM_Crypt'
    assert (portal.get_actor_location()-u.Vector(100*cx,100*cy,100*cz)).length()<.1
    assert abs(portal.get_actor_rotation().yaw-yaw)<.01
    u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
    mat=u.load_asset(path+'/M_Pigment')
    cube=u.load_asset('/Engine/BasicShapes/Cube')
    assert mat and cube
    meshes={}
    for directory,defs in [('Workyard',yard),('Threshold',crypt)]:
        meshes.update(load_kit(u,path+'/'+directory,defs,source,mat))
    portal.static_mesh_component.set_static_mesh(meshes['HillsideCrypt'])
    portal.tags=[*portal.tags,'ValeApproach','HillsideCrypt']
    def spawn(mesh,x,y,z,t,tags,box=None,pitch=0):
        p=u.Vector(100*x,100*y,100*z)
        r=u.Rotator(pitch=pitch,yaw=t)
        a=actors.spawn_actor_from_class(u.StaticMeshActor,p,r)
        a.set_actor_location_and_rotation(p,r,False,False)
        a.tags=['ValeApproach',*tags]
        c=a.static_mesh_component
        c.set_static_mesh(mesh)
        if box:
            a.set_actor_scale3d(u.Vector(*box))
            a.set_actor_hidden_in_game(True)
            c.set_editor_property('cast_shadow',False)
        c.set_collision_profile_name('BlockAll' if box else 'NoCollision')
    for key,x,y,z,t,foot in sites:
        spawn(meshes[key],x,y,z,t,[key,'Sight'])
        a,b,h,w,d,height,t=foot
        spawn(cube,a,b,h,t,['TallBlock'],(w,d,height))
    # Offset the collision cube beneath its top face along the rotated normal.
    half=.12
    x,y,z=sample(start+travel*.5,0)
    x,y=rot(x,y,yaw,half*math.sin(angle),0)
    spawn(cube,x,y,z-half*math.cos(angle),yaw,['Fold','CryptSlope'],
        (math.hypot(travel,climb),steps['width'],2*half),math.degrees(angle))
    verify(u,actors)
    for a in actors.get_all_level_actors():
        if isinstance(a,u.RecastNavMesh):assert actors.destroy_actor(a)
    assert levels.save_current_level()
    u.log('APPROACH MAP PASS')

sites=check()
if 'unreal' in sys.modules and __name__=='__main__':
    import unreal
    apply(unreal,sites)
