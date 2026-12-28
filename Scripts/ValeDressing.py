"""Validate placements and apply the isolated roadside pass in UE's Python commandlet.
Run under regular Python to check measurements only. No package writes outside UE.
"""
import hashlib
import json
import sys
from pathlib import Path
from math import hypot
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ValeTerrain import on_fold, rot, dist, clearance, ground

project=Path(__file__).resolve().parents[1]
folder=project/'Assets'/'Valemere'
base=json.loads((folder/'Layout.json').read_text())
kit=json.loads((folder/'Roadside/Kit.json').read_text())
feet=json.loads((folder/'Roadside/Ground.json').read_text())
banks=json.loads((folder/'Banks/Banks.json').read_text())['parts']
level=project/'Content/Valemere/L_ValemereStudy.umap'
path='/Game/Valemere'
map_name=path+'/L_ValemereStudy'
# key, position, yaw, local XY and sizes of collision proxy in metres
sites=[
    ('Handcart',-7.83,-.87,157,.35,0,2.38,1.49),
    ('Waypost',-1,-3.79,20,-.046,-.05,.24,.24),
    ('BrokenWheel',16,-4.98,-90,0,0,.94,.46),
]

def validate():
    assert len(set(kit)|set(banks))==6
    walls=list(base['walls'])
    for name,x,y,z,*_ in base['sites']:
        if name not in ('Fold','Cartway','Fir') and abs(x)<40 and abs(y)<28:
            assert abs(ground(x,y)-z)<.0001,(name,x,y,z)
    placed=[]
    for key,x,y,yaw,px,py,width,depth in sites:
        # Sink the lowest support 4 mm, keeping other contacts within five cm.
        terrain=[on_fold(*rot(x,y,yaw,i,j))-h for i,j,h in feet[key]]
        z=min(terrain)-.004
        assert max(terrain)-z<.05,key
        sx,sy,sz=kit[key]['size']
        grid=[rot(x,y,yaw,sx*i/10,sy*j/10) for i in range(-5,6) for j in range(-5,6)]
        lane=min(dist(a,b) for a,b in grid)
        space=min(clearance(a,b,walls) for a,b in grid)
        assert lane>1.28 and space>.15,(key,lane,space)
        cx,cy=rot(x,y,yaw,px,py)
        wall=[cx,cy,z+(sz-.25)/2,width,depth,sz+.25,yaw]
        assert clearance(*base['start'][:2],[wall])>1.2
        walls.append(wall)
        placed.append((key,x,y,z,yaw,wall))
        print(f'{key} min road offset {lane:.2f} m, clearance {space:.2f} m, max embed {100*(max(terrain)-z):.1f} cm')
    for key,spec in banks.items():
        assert spec['roadDistance']>1.12 and spec['tris']<15000
    for key in (*kit,*banks):
        assert source(key).is_file()
    return placed

def source(key):
    return folder/('Roadside' if key in kit else 'Banks')/('SM_'+key+'.fbx')

def apply(u,placed):
    lib=u.EditorAssetLibrary
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    assert lib.does_asset_exist(map_name) and levels.load_level(map_name)
    content=actors.get_all_level_actors()
    assert any(a.actor_has_tag('GeneratedStudy') for a in content)
    assert any(a.actor_has_tag('Fold') for a in content)
    if any(a.actor_has_tag('ValeRoadside') for a in content):
        verify(u,content)
        u.log('ROADSIDE verified existing pass without writes')
        return
    assert hashlib.sha256(level.read_bytes()).hexdigest()=='0b9e99ed3723aee2ac04cb6647b9f92e5b5e649a84e7a28a19ff5b77257a790e', 'Keep unverified map edits'
    u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
    material=u.load_asset(path+'/M_Pigment')
    cube=u.load_asset('/Engine/BasicShapes/Cube')
    assert material and cube
    from ValeMeshImport import load_kit
    meshes=load_kit(u,path+'/Roadside',{**kit,**banks},source,material)
    def add(mesh,key,x,y,z,yaw,box=None):
        p=u.Vector(100*x,100*y,100*z)
        r=u.Rotator(yaw=yaw)
        a=actors.spawn_actor_from_class(u.StaticMeshActor,p,r)
        a.set_actor_location_and_rotation(p,r,False,False)
        c=a.static_mesh_component
        c.set_static_mesh(mesh)
        a.tags=['ValeRoadside',key]
        if box:
            a.set_actor_scale3d(u.Vector(*box))
            a.set_actor_hidden_in_game(True)
            c.set_editor_property('cast_shadow',False)
            c.set_collision_profile_name('BlockAll')
        else:
            c.set_collision_profile_name('NoCollision')
            if key in kit:a.tags=['ValeRoadside',key,'Sight']
            else:c.set_editor_property('cast_shadow',False)
    for key,x,y,z,yaw,box in placed:
        add(meshes[key],key,x,y,z,yaw)
        a,b,c,w,d,h,t=box
        add(cube,'TallBlock',a,b,c,t,(w,d,h))
    for key in banks:add(meshes[key],key,0,0,0,0)
    verify(u,actors.get_all_level_actors())
    for a in actors.get_all_level_actors():
        if isinstance(a,u.RecastNavMesh):assert actors.destroy_actor(a)
    assert levels.save_current_level()
    u.log('ROADSIDE MAP PASS')

def verify(u,content):
    group=[a for a in content if a.actor_has_tag('ValeRoadside')]
    assert len(group)==9
    assert sum(a.actor_has_tag('TallBlock') for a in group)==3
    for key in (*kit,*banks):
        a,=[a for a in group if a.actor_has_tag(key)]
        m=a.static_mesh_component.static_mesh
        assert m and m.get_name()=='SM_'+key
        assert m.get_material(0).get_name()=='M_Pigment'
    u.log('ROADSIDE CHECK PASS 6 meshes, 3 blockers')

placements=validate()
if 'unreal' in sys.modules and __name__=='__main__':
    import unreal
    apply(unreal,placements)
else:
    print('ROADSIDE placement checks passed')
