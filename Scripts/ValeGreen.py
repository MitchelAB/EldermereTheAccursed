"""Add the well court and open a footway to the southern byre on the verified map."""
import hashlib,json,math,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ValeGreenLayout import base,library,well,lamp,old_fence,fx,fy,ft,fz,tufts,door
from ValeTerrain import rot,on_fold,clearance
from ValeMeshImport import load_kit

path='/Game/Valemere'
name=path+'/L_ValemereStudy'
file=library.parents[1]/'Content/Valemere/L_ValemereStudy.umap'
groups={k:json.loads((library/k/'Kit.json').read_text()) for k in ('Green','Wellhouse','Wattle')}
def validate():
    old,=[w for w in base['walls'] if w[0]==old_fence[1] and w[1]==old_fence[2]]
    assert old[3:6]==[2.96,.15,1.42]
    walls=[w for w in base['walls'] if w!=old]+[[fx,fy,fz+.5,2.96,.15,1.42,ft]]
    assert clearance(*door(4.16),[old])==0
    free=min(clearance(*door(i/20),walls) for i in range(72,121))
    assert free>.96,free
    heights=[on_fold(*rot(fx,fy,ft,j*.01,0))-fz for j in range(-148,149)]
    assert min(heights)>-.30 and max(heights)<.14
    grade=[on_fold(*rot(well[1],well[2],a,1,0))-well[3] for a in range(360)]
    assert min(grade)>groups['Wellhouse']['WindlassWell']['min'][2]+.05
    assert max(grade)<.5
    assert len(tufts)==7 and sum(map(len,groups.values()))==5
    for group,defs in groups.items():
        for key in defs:assert (library/group/('SM_'+key+'.fbx')).is_file()
    print(f'GREEN layout PASS minimum centre clearance {free:.2f} m, well ground {min(grade):.2f} to {max(grade):.2f} m')

def run(u):
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    assert levels.load_level(name)
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    content=actors.get_all_level_actors()
    assert sum(a.actor_has_tag('ValeApproach') for a in content)==8
    def vec(x,y,z):return u.Vector(100*x,100*y,100*z)
    def at(tag,p):
        a,=[o for o in content if o.actor_has_tag(tag) and (o.get_actor_location()-p).length()<.12]
        return a
    def verify():
        items=actors.get_all_level_actors()
        tagged=[o for o in items if o.actor_has_tag('ValeGreen')]
        assert len(tagged)==13,len(tagged)
        for group,defs in groups.items():
            for key in defs:
                a,=[o for o in tagged if o.actor_has_tag(key)]
                mesh=a.static_mesh_component.static_mesh
                assert mesh.get_name()=='SM_'+key and mesh.get_material(0).get_name()=='M_Pigment'
                assert a.actor_has_tag('Sight')==(group!='Green')
        at('WovenHurdle',vec(fx,fy,fz))
        blocker=at('TallBlock',vec(fx,fy,fz+.5))
        assert abs(blocker.get_actor_rotation().yaw-ft)<.01
        for _,x,y in tufts:at('Sedge',vec(x,y,on_fold(x,y)))
        # Keep the nearby point light in the glass, without adding any lights.
        beacon=at('CrookedLantern',vec(*lamp[1:4]))
        light=beacon.get_actor_location()+vec(*rot(0,0,beacon.get_actor_rotation().yaw,-.55,0),1.97)
        lights=[o for o in items if isinstance(o,u.PointLight)]
        assert len(lights)==len(base['lights'])
        assert min((o.get_actor_location()-light).length() for o in lights)<.1
        def ray(p):
            dz=u.Vector(0,0,220)
            hit=u.SystemLibrary.line_trace_single(world,p+dz,p-dz,u.TraceTypeQuery.ECC_VISIBILITY,
                False,[],u.DrawDebugTrace.NONE,True)
            return hit.to_tuple()[9] if hit else None
        assert ray(vec(fx,fy,fz))==blocker
        for i in range(25):
            x,y=door(3.60+i*.10)
            # The commandlet checks for residual blockers. ValeDetails must
            # additionally hit walkable terrain at all 25 points in the game.
            obstacle=ray(vec(x,y,on_fold(x,y)))
            assert not obstacle or obstacle.actor_has_tag('Fold'),i
        u.log('GREEN CHECK PASS 5 meshes, fence collision and light alignment')
    if any(o.actor_has_tag('ValeGreen') for o in content):
        verify()
        u.log('GREEN RELOAD PASS')
        return
    assert hashlib.sha256(file.read_bytes()).hexdigest()=='0ed0648b6536fbaf29286d36b10df7649daf713787d1be7a5a52db3689f632af'
    u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
    material=u.load_asset(path+'/M_Pigment')
    assert material
    meshes={}
    for group,defs in groups.items():
        def source(key):return library/group/('SM_'+key+'.fbx')
        meshes.update(load_kit(u,path+'/'+group,defs,source,material))
    def move(o,x,y,z,t):
        o.set_actor_location_and_rotation(vec(x,y,z),u.Rotator(yaw=t),False,False)
        o.tags=[*o.tags,'ValeGreen']
    for site,key in [(well,'WindlassWell'),(lamp,'CrookedLantern'),(old_fence,'WovenHurdle')]:
        a=at(site[0],vec(*site[1:4]))
        c=a.static_mesh_component
        assert c.static_mesh.get_name()=='SM_'+site[0]
        c.set_static_mesh(meshes[key])
        a.tags=[*a.tags,key]
        if site==old_fence:move(a,fx,fy,fz,ft)
        else:a.tags=[*a.tags,'ValeGreen']
    _,x,y,z,*_=old_fence
    move(at('TallBlock',vec(x,y,z+.5)),fx,fy,fz+.5,ft)
    for site,x,y in tufts:move(at('Sedge',vec(*site[1:4])),x,y,on_fold(x,y),site[4])
    for key in groups['Green']:
        a=actors.spawn_actor_from_class(u.StaticMeshActor,vec(0,0,0),u.Rotator())
        a.set_actor_location_and_rotation(vec(0,0,0),u.Rotator(),False,False)
        c=a.static_mesh_component
        c.set_static_mesh(meshes[key])
        c.set_collision_profile_name('NoCollision')
        c.set_editor_property('cast_shadow',False)
        a.tags=['ValeGreen',key]
    verify()
    for o in actors.get_all_level_actors():
        if isinstance(o,u.RecastNavMesh):assert actors.destroy_actor(o)
    assert levels.save_current_level()
    u.log('GREEN MAP PASS')

if __name__=='__main__':
    validate()
    if 'unreal' in sys.modules:
        import unreal
        run(unreal)
