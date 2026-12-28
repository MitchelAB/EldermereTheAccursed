"""Read back the actual actor transforms and sample the imported terrain triangles in the editor."""
import unreal as u
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/WarlockStory/Campaign/L_FirstPassage')
actors={o.get_actor_label():o for o in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
ground=actors['Valemere meadow']
mesh=ground.static_mesh_component.static_mesh
u.log('ground '+mesh.get_path_name()+' '+str(ground.static_mesh_component.get_collision_profile_name()))
verts,tris,*_=u.ProceduralMeshLibrary.get_section_from_static_mesh(mesh,0,0)
from collections import defaultdict
bins=defaultdict(list)
positions=[u.MathLibrary.transform_location(ground.get_actor_transform(),v) for v in verts]
for k in range(0,len(tris),3):
    t=[positions[tris[k+j]] for j in range(3)]
    bins[round(min(v.x for v in t)/100-.35),round(min(v.y for v in t)/100-.30)].append(t)
def sample(p):
    from math import floor
    for a,b,c in bins[floor(p.x/100-.35),floor(p.y/100-.30)]:
        det=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y)
        if abs(det)<1.e-5: continue
        x=((b.y-c.y)*(p.x-c.x)+(c.x-b.x)*(p.y-c.y))/det
        y=((c.y-a.y)*(p.x-c.x)+(a.x-c.x)*(p.y-c.y))/det
        if min(x,y,1-x-y)>-.001:return a.z*x+b.z*y+c.z*(1-x-y)
    raise RuntimeError(str(p))
for name in ['Croft '+str(i) for i in range(4)]+['Hilltop silhouette']:
    ob=actors[name]
    size=ob.static_mesh_component.static_mesh.get_bounds()
    clearances=[]
    steps=32 if name.startswith('Hill') else 8
    for i in range(steps+1):
        for j in range(steps+1):
            local=size.origin+u.Vector((2*i/steps-1)*size.box_extent.x,(2*j/steps-1)*size.box_extent.y,-size.box_extent.z)
            pt=u.MathLibrary.transform_location(ob.get_actor_transform(),local)
            clearances.append(pt.z-sample(pt))
    u.log(f"GROUND {name} samples={len(clearances)} bottom minus terrain cm {min(clearances):.2f} .. {max(clearances):.2f}")
    assert max(clearances)<0
