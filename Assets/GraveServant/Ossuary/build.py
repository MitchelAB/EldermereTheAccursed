"""Original anatomical servant in centimetres, +X forward. Nine HighlandWalker pivots."""
from pathlib import Path
from math import *
import bpy as b, bmesh, random
from mathutils import Vector as V
root=Path(__file__).resolve().parent
b.ops.wm.read_factory_settings(use_empty=True)
b.context.preferences.filepaths.save_version=0
scene=b.context.scene
rng=random.Random(153)
def material(name,color):
    m=b.data.materials.new('Grave'+name)
    m.diffuse_color=(*color,1)
    m.use_nodes=True
    tree=m.node_tree
    shader=tree.nodes.get('Principled BSDF')
    shader.inputs['Roughness'].default_value=.78
    noise=tree.nodes.new('ShaderNodeTexNoise')
    noise.inputs['Scale'].default_value=32
    noise.inputs['Detail'].default_value=5
    ramp=tree.nodes.new('ShaderNodeValToRGB')
    for k,e in enumerate(ramp.color_ramp.elements):
        e.position=[.26,.72][k]
        e.color=tuple(c*[.36,1.16][k] for c in color)+(1,)
    tree.links.new(noise.outputs['Fac'],ramp.inputs[0])
    tree.links.new(ramp.outputs[0],shader.inputs['Base Color'])
    return m
bone=material('Bone',(.46,.36,.235))
dark=material('Shadow',(.023,.014,.009))
verts=[]; faces=[]; slots=[]
def rings(rows,mat=bone,closed=False):
    start=len(verts); n=len(rows[0])
    for row in rows: verts.extend(row)
    for j in range(len(rows) if closed else len(rows)-1):
        a=start+j*n; c=start+(j+1)%len(rows)*n
        for i in range(n):
            k=(i+1)%n
            faces.append((a+i,a+k,c+k,c+i)); slots.append(int(mat==dark))
    if not closed:
        faces.extend([tuple(range(start,start+n))[::-1],tuple(range(len(verts)-n,len(verts)))])
        slots.extend([int(mat==dark)]*2)
def loft(keys,n=20,mat=bone):
    rings([[(x+rx*cos(tau*i/n),y+ry*sin(tau*i/n),z) for i in range(n)] for x,y,z,rx,ry in keys],mat)
def oval(p,r,n=12,mat=bone):
    x,y,z=p; a,d,h=r
    loft([(x,y,z+h*sin(t),a*cos(t),d*cos(t)) for t in [-1.51+3.02*i/(n//2) for i in range(n//2+1)]],n,mat)
def shaft(points,radii,n=9,flat=1):
    rows=[]; pts=list(map(V,points))
    for i,p in enumerate(pts):
        t=(pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)]).normalized()
        if not i: u=t.orthogonal().normalized()
        u=(u-t*u.dot(t)).normalized(); v=t.cross(u)
        rows.append([p+radii[i]*(u*cos(j*tau/n)+flat*v*sin(j*tau/n)) for j in range(n)])
    rings(rows)
def long(a,c,r):
    a,c=V(a),V(c)
    shaft([a.lerp(c,t) for t in (0,.08,.24,.63,.88,.96,1)],[r*k for k in (.92,1.16,.73,.65,.82,1.2,.9)],8)
def flush(name):
    mesh=b.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    mesh.materials.append(bone)
    if any(slots):mesh.materials.append(dark)
    mesh.polygons.foreach_set('material_index',slots)
    verts.clear(); faces.clear(); slots.clear()
    bm=bmesh.new();bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(mesh);bm.free()
    obj=b.data.objects.new(name,mesh);scene.collection.objects.link(obj)
    return obj
def select(o):
    b.ops.object.select_all(action='DESELECT')
    o.select_set(True);b.context.view_layer.objects.active=o
def apply(o,kind,**kw):
    select(o)
    mod=o.modifiers.new('Sculpt',kind)
    for k,v in kw.items():setattr(mod,k,v)
    b.ops.object.modifier_apply(modifier=mod.name)
def fuse(o,size):
    select(o);o.data.remesh_voxel_size=size
    b.ops.object.voxel_remesh()
    apply(o,'SMOOTH',iterations=4,factor=.67)
def cut(o):
    tool=flush('Carve')
    apply(o,'BOOLEAN',operation='DIFFERENCE',solver='EXACT',object=tool)
    b.data.objects.remove(tool,do_unlink=True)

# Vault, temples, maxilla, arch of each zygoma and nasal bridge.
loft([(5,0,157,4,4),(4,0,159,6.5,5.6),(3,0,162,8.7,6.4),(3,0,165,9.3,7),
      (3,0,168,9.35,7.55),(2.5,0,171,8.6,7.15),(2,0,173.2,7,5.95),
      (1.9,0,174.6,4.8,4.2),(1.9,0,175.35,2,1.8),(2,0,175.5,.35,.35)],40)
loft([(10.5,0,155.45,2.7,3.15),(10,0,156.6,3.2,3.35),(9,0,159.4,4,4.15),
      (8,0,162,5.2,5.6),(8,0,164,4.9,5.9)],32)
shaft([(13.4,0,159.2),(13.3,0,161.5),(12.25,0,164.5)],[1,1.1,1.3])
for s in (-1,1):
    shaft([(12,1*s,164.4),(11.6,3.1*s,164.85),(10.4,5.25*s,164.4),(9,6.1*s,162.3)],
          [1,1.12,.93,.77],14)
    shaft([(11,2.5*s,159.3),(10.5,5.5*s,160.2),(9.4,6.2*s,161),(6.5,6.85*s,160),(3.6,6*s,160.5)],
          [1.2,1.47,1.11,.59,.86],12)
skull=flush('Cranium')
fuse(skull,.21)
for s in (-1,1):
    # Sockets taper inside the cranium.
    loft([(11,3.38*s,160,.42,.63),(11,3.38*s,160.26,2.8,1.6),(11,3.38*s,161,4,2.12),
          (11,3.41*s,162.4,4.25,2.28),(11,3.37*s,163.65,3.72,1.96),
          (11,3.22*s,164.22,2.97,1.26),(11,3.1*s,164.38,1.55,.53)],28)
    cut(skull)
loft([(12,0,157.2,2,.6),(12,0,157.6,3,1.26),(12,0,158.6,3.7,1.19),
      (12,0,160.4,3.2,.6),(12,0,161.45,2.2,.16)])
cut(skull)
fuse(skull,.165)
apply(skull,'DECIMATE',ratio=.22)
skull.data.materials.clear(); skull.data.materials.append(bone); skull.data.materials.append(dark)
for f in skull.data.polygons:
    x,y,z=f.center
    f.material_index=int((159.8<z<164.8 and 6.2<x<10.5-.34*(abs(y)-3) and .7<abs(y)<5.7 and f.normal.x>-.22)
                         or (157.25<z<161 and abs(y)<1.24 and 8<x<12.85))
# Mandible with rami, bilateral condyles, curved dental arches.
for s in (-1,1):
    shaft([(11.8,0,151.45),(11.6,1.5*s,151.6),(9,3.6*s,151.95),(5.3,4.75*s,153.2),
           (5.1,5.12*s,155.3),(4.6,5.17*s,158.55)],[1.16,1.18,1.08,1.25,.93,.65],12)
    shaft([(5,4.9*s,154),(6.2,4.95*s,156.4),(7.2,4.83*s,158.5)],[1,.78,.29])
    for i in range(7):
        t=(i+.5)*.217
        for top in (True,False):
            if (s,i,top) in [(1,4,False),(-1,3,True)]:continue
            x=8.77+4.15*cos(t)-(.31 if not top else 0)
            y=s*(3.41 if top else 3.15)*sin(t)
            z=154.25+.42*t+rng.uniform(-.11,.1)
            h=1 if top else -1
            r=.37 if i<3 else .44
            loft([(x,y,z+h*.13,r*.8,.28),(x,y,z+h*.31,r,.34),(x-.08,y,z+h*1.17,r,.35),
                  (x-.18,y,z+h*1.63,r*.52,.2)],9)
oval((9.46,0,154.6),(2.77,2.54,1.38),16,dark)
# Spine from sacrum to atlas, with lateral and dorsal processes.
def curve(z):return -2.4+2.6*cos((z-109)*.125)+.21*max(0,z-140)
for i in range(24):
    z=98+2.54*i
    x=curve(z); r=1.74-.031*i
    loft([(x,0,z+d,r*k,r*k*1.2) for d,k in [(-1.34,.95),(-1.05,1.12),(0,.91),(1,1.09),(1.37,.95)]],12)
    shaft([(x,0,z),(x-2,0,z),(x-4,0,z-1)],[1.1,.83,.32],7)
    long((x-1,-r*2,z),(x-1,r*2,z),.6)
# Sternum
loft([(9,0,121,.36,.4),(10,0,126,.72,1.3),(10.1,0,136,.7,1.1),(9,0,139,1,2.24),(8,0,141,.8,2.5)])
for s in (-1,1):
    for i in range(12):
        z=143-i*2.13
        w=[7,9.6,11.8,13,14,14.7,15,15.1,14.8,14.2,13,11.8][i]
        end=[139.6,137,134.5,132,129,126.6,124,122,120.3,118.3,116,114][i]
        span=[1,1,1,1,1,1,1,.935,.85,.765,.59,.46][i]
        pts=[]
        for j in range(21):
            t=span*j/20
            y=s*(1.33+(w-1.33)*sin(t*pi)**.87)
            x=curve(z)+(9.9-curve(z))*(.5-.5*cos(t*pi))-4.25*sin(t*pi)*sin((1-t)*pi*.98)
            x-=2.8*sin(2*pi*t)
            pts.append((x,y,z+(end-z)*t-(3.6+.25*i)*sin(pi*t)**1.85))
        shaft(pts,[.56+.135*sin(pi*j/20) for j in range(21)],9,.73)
    shaft([(8,1.6*s,140),(8.6,6*s,141.4),(7.5,10*s,142.5),(4,15.4*s,142.8),(4,20*s,143.3)],
          [1.22,.85,.69,.93,1.16],12)
    shaft([(-7,10*s,138),(-4,14*s,141),(0,17*s,142.4),(3,20*s,143)],[1.4,1.6,1.3,1.2])
    loft([(-7,10*s,123,.67,.35),(-8,10*s,130,1.1,3.55),(-7,10*s,139,1.1,5.1),(-6,10*s,141,.62,3)])
    # Iliac crests, acetabula and obturator openings.
    loft([(-1,8*s,91,2,2),(-1,8*s,94,4,2.5),(-2.7,7*s,98,5,3.5),(-3,9*s,101,7,3.2),
          (-3,11*s,104,7.6,2.55),(-3,12*s,106,6,1.9),(-3,12.3*s,107,3,.89)])
    shaft([(-4,2*s,99),(-3,6*s,97),(0,9*s,92),(5,5*s,90),(7,0,89)],[2.6,2.2,2.45,1.45,1.53])
    shaft([(0,9*s,92),(-1,7*s,85),(2,5*s,83.8),(7,0,89)],[2.25,1.9,1.4,1.23])
loft([(-6,0,88,1,1),(-6,0,95,2,4.6),(-4,0,100,2.2,4.8)])
def export(part,pivot,extra=None):
    obj=flush('SM_Walker'+part)
    select(obj)
    if extra:
        extra.select_set(True);b.ops.object.join()
    mesh=obj.data
    for v in mesh.vertices:v.co=(v.co-V(pivot))*.01
    for f in mesh.polygons:f.use_smooth=True
    mesh.update()
    uv=mesh.uv_layers.new(name='BoneUV')
    for f in mesh.polygons:
        i=max(range(3),key=lambda k:abs(f.normal[k]))
        for j in f.loop_indices:
            p=mesh.vertices[mesh.loops[j].vertex_index].co
            uv.data[j].uv=(p[(i+1)%3]*2,p[(i+2)%3]*2)
    assert not mesh.validate()
    print(obj.name,len(mesh.loop_triangles),tuple(round(x,3) for x in obj.dimensions))
    b.ops.export_scene.fbx(filepath=str(root/(obj.name+'.fbx')),use_selection=True,
        apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',
        mesh_smooth_type='FACE',bake_anim=False)
    obj.location=V(pivot)*.01
export('Torso',(0,0,0),skull)
for s,suffix in [(-1,'A'),(1,'B')]:
    shoulder=(3,s*21.1,141.5); elbow=(-2,s*23,111)
    oval(shoulder,(2.66,2.7,2.58))
    long(shoulder,elbow,1.86)
    oval(elbow,(1.85,3,1.92))
    for sign in (-1,1):
        long((-2,s*(23+sign*1.4),111),(9+sign*1.58,s*23,88),1.04)
    oval((9,s*23,87),(2.64,1.33,1.68))
    for j in range(5):
        u=j-1.5
        a=V((9+u*.95,s*23,87))
        d=V((.15+u*.095,-.11*s,-1)) if j<4 else V((.72,-.31*s,-.5))
        for k,h in enumerate([6.4,3.85,2.37,1.82] if j<4 else [4.1,3.2,2.55]):
            c=a+d*h*(.87 if j==0 else 1)
            long(a,c,.63-.083*k)
            d=V((d.x-.07,d.y-.32*s,d.z+.19)).normalized();a=c
    export('Arm'+suffix,shoulder)
    hip=(0,s*11,92);knee=(0,s*11,47.2);ankle=(0,s*11,9.8)
    oval(hip,(2.3,2.6,2.35))
    shaft([hip,(0,s*14,89),(0,s*14,84),(.9,s*12,66),(0,s*11,52),knee],[1.66,2.53,1.92,1.35,2.11,2.6],12)
    for j in (-1,1):oval((0,s*11+1.56*j,47.8),(2.65,1.62,2.29))
    oval((2.6,s*11,47.4),(1.2,2.19,2.18))
    export('Thigh'+suffix,hip)
    shaft([knee,(0,s*11,44),(0,s*11,40),(0,s*11,22),ankle],[2.58,3.19,2.05,1.36,2.1],12)
    long((-.45,s*14,44),(-.4,s*13,9),.86)
    export('Shin'+suffix,knee)
    oval((-2,s*11,3.8),(4.6,3.25,3.77))
    oval((.25,s*11,7.35),(3.45,3.26,3.36))
    for j in range(5):
        p=(3,s*(9.2+j*.97),5.6)
        oval(p,(2.45,1.43,1.5),8)
        q=(13-j*.6,s*(7.6+j*1.83),1.5)
        long(p,q,1.1-.08*j)
        for k in range(3):
            t=(q[0]+1.87-.1*j,q[1]+s*.085,1.04)
            long(q,t,.84-.07*j);q=t
    export('Foot'+suffix,ankle)
scene.render.engine='CYCLES'
scene.cycles.samples=4
scene.cycles.use_denoising=True
scene.world=b.data.worlds.new('Dusk')
scene.world.color=(.019,.022,.03)
def aim(o,target):o.rotation_euler=(V(target)-o.location).to_track_quat('-Z','Y').to_euler()
def lamp(p,c,w,size):
    b.ops.object.light_add(type='AREA',location=p)
    o=b.context.object;o.data.color=c;o.data.energy=w;o.data.shape='DISK';o.data.size=size;aim(o,(0,0,1.24))
lamp((1.2,-.81,2.04),(1,.69,.44),52,.74)
lamp((.4,1.25,1.62),(.51,.68,1),22,1)
lamp((-.7,.25,2.1),(.66,.79,1),62,.57)
b.ops.object.camera_add()
cam=b.context.object;scene.camera=cam;cam.data.lens=56
for name,loc,z,w,h in [('Face',(1.08,.21,1.58),1.48,680,720),('Body',(3.6,1.9,1.52),.89,500,800)]:
    cam.location=loc;aim(cam,(.03,0,z))
    scene.render.resolution_percentage=100
    scene.render.resolution_x=w;scene.render.resolution_y=h
    scene.render.filepath=str(root/(name+'.png'))
    b.ops.render.render(write_still=True)
b.ops.wm.save_as_mainfile(filepath=str(root/'Ossuary.blend'),compress=True)
