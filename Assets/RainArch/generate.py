"""Rain court study. Metre FBX, cm construction, +X through aperture."""
import bpy as b, bmesh
from pathlib import Path
from mathutils import Vector
from math import sin,cos,acos,pi
from random import Random
root=Path(__file__).resolve().parent
b.ops.wm.read_factory_settings(use_empty=True)
b.context.preferences.filepaths.save_version=0
b.context.scene.unit_settings.system='METRIC'
rng=Random(48017)
u=rng.uniform
name='SM_RainArch'
verts,faces,slots=[],[],[]

def join(rings,mat=0):
    for k,pts in enumerate(rings):
        q=list(range(len(verts),len(verts)+len(pts)))
        verts.extend(tuple(a*.01 for a in p) for p in pts)
        if k==0: faces.append(q[::-1]);slots.append(mat)
        else:
            for j in range(len(q)):
                faces.append([old[j-1],old[j],q[j],q[j-1]])
                slots.append(mat)
        old=q
    faces.append(q); slots.append(mat)

def block(poly,d,w=1.4,x=0):
    """Unevenly spalled perimeter, leaving the bed plane intact."""
    c=sum((Vector(p) for p in poly),Vector((0,0)))/len(poly)
    corners=[Vector(p) for p in poly]
    rings=[]
    for side,f in [(-1,1),(-1,0),(1,0),(1,1)]:
        ring=[]
        for v in corners:
            y,z=v+(c-v).normalized()*w*(u(.45,1.65) if f else u(0,.15))
            ring.append((x+side*(d-(0 if f else w*u(.65,1.3))),y,z))
        rings.append(ring)
    join(rings)

def brick(a,b,z,h,d,w=1.5,x=0):
    block([(a,z),(b,z),(b,z+h),(a,z+h)],d,w,x)

def pipe(path,r,n=10,mat=0):
    rings=[]
    for i,p in enumerate(path):
        t=(Vector(path[min(i+1,len(path)-1)])-Vector(path[max(0,i-1)])).normalized()
        normal=t.cross(Vector((1,0,0))).normalized()
        bi=normal.cross(t)
        radius=r[i] if isinstance(r,list) else r
        rings.append([Vector(p)+radius*(normal*cos(2*pi*j/n)+bi*sin(2*pi*j/n)) for j in range(n)])
    join(rings,mat)

def arch(r,t,s):
    a=t*acos(150/r)
    return (s*(r*cos(a)-150),256+r*sin(a))

for s in (-1,1):
    for i in range(8):
        brick(150*s,274*s,i*32,31.7,u(46,48),2.1)
    for z,h,w,d in [(0,16,76,72),(16,7,72,68),(23,12,68,64),(35,4,67,60),
                    (224,5,65,60),(229,13,68,64),(242,6,72,68),(248,8,74,72)]:
        brick((212-w)*s,(212+w)*s,z,h,d,min(1.4,h*.18))
    # Interlocking, collapsed wing walls.
    for i in range(14 if s>0 else 10):
        reach=min(437,315+((14 if s>0 else 10)-i)*14+u(-23,22))
        start=275 if i<8 else 268-(i-8)*13
        split=start+(reach-start)*(.37 if i%2 else .65)
        for a,b1 in [(start,split-.3),(split,reach)]:
            brick(a*s,b1*s,i*32,31.6,u(29,41),u(1.8,5.5))
    for r0,r1,d,count in [(300,333,54,13),(333,369,45,15),(369,406,49,17),(406,419,57,19)]:
        for i in range(count):
            if r0>400 and ((s>0 and i in (10,11,12)) or (s<0 and i==5)): continue
            t=i/count
            p=(i+1)/count
            block([arch(r0,t,s),arch(r1,t,s),arch(r1,p-.0007,s),arch(r0,p-.0007,s)],d+u(-.6,.6),1.2)
    for f in (-1,1):
        for r,rad,d in [(311,8,53),(325,3,54),(347,5,46),(379,3,49),(393,6,49),(413,4,57)]:
            y=(r-150)*s
            x=d*f
            pipe([(x,y,z) for z in (34,40,43,48,55,204,210,216,222,229)],
                 [rad*m for m in (1.6,1.6,1.25,1.4,1,1,1.2,1.7,2,2.1)],12)
            for i in range(7):
                pipe([(x,*arch(r,(i+j/5)/7,s)) for j in range(6)],rad)
        # Recessed quatrefoil carving rhythm in outer band.
        for i in range(15):
            y,z=arch(354,(i+.5)/15,s)
            loop=[]
            for j in range(25):
                a=2*pi*j/24
                r=9+2*cos(4*a)
                loop.append((f*46,y+r*cos(a),z+r*sin(a)))
            pipe(loop,1.7,5)
        # Tapered trailing creepers beside the columns.
        for _ in range(13):
            y0=s*u(244,281)
            z0=u(249,256)
            length=u(35,194)
            depth=u(65,70)
            pts=[(f*(depth+3*cos(i*.51)),y0+8*sin(i*.45)+i*.28*s,z0-length*i/20) for i in range(21)]
            pipe(pts,[.8-.03*j for j in range(21)],5,1)
            for i,(x,y,z) in enumerate(pts):
                size=u(4,10)*(1-i/36)
                sign=(-1)**i
                def leaf(dx,a,h):
                    return (x+f*size*dx,y+sign*size*a,z+size*h)
                ring=[leaf(0,0,0),leaf(.25,-.15,-.6),leaf(.15,.35,-.48),leaf(.49,1,-1),
                      leaf(.17,.95,-.2),leaf(.36,1.3,.23),leaf(.15,.5,.21),leaf(.3,.37,.45)]
                join([ring,[(px+f*.16,py,pz) for px,py,pz in ring]],2)

mesh=b.data.meshes.new(name)
mesh.from_pydata(verts,[],faces)
for label in ('DressedSlate','Tangle','Leaves'):
    mesh.materials.append(b.data.materials.new(label))
mesh.polygons.foreach_set('material_index',slots)
bm=bmesh.new()
bm.from_mesh(mesh)
bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
bmesh.ops.triangulate(bm,faces=list(bm.faces))
bm.normal_update()
uv=bm.loops.layers.uv.new('UV0')
for face in bm.faces:
    axis=max(range(3),key=lambda j:abs(face.normal[j]))
    for loop in face.loops:
        p=loop.vert.co
        loop[uv].uv=(p[1 if axis==0 else 0]/1.85,p[1 if axis==2 else 2]/1.85)
assert all(e.is_manifold for e in bm.edges)
bm.to_mesh(mesh)
bm.free()
obj=b.data.objects.new(name,mesh)
b.context.collection.objects.link(obj)
b.context.view_layer.objects.active=obj
obj.select_set(True)
b.context.view_layer.update()
print('RainArch',obj.dimensions[:],len(mesh.polygons), 'triangles')
b.ops.wm.save_as_mainfile(filepath=str(root/'RainArch.blend'))
b.ops.export_scene.fbx(filepath=str(root/(name+'.fbx')),use_selection=True,object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
