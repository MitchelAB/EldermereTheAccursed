"""Provisional distant Valemere silhouette. Blender 5.3 -b -t 2 -P ridge_keep.py"""
from pathlib import Path
from math import cos,sin,pi,tau,hypot,atan2
from mathutils import Vector
import bpy as b, bmesh

ROOT=Path(__file__).resolve().parent
NAME='SM_RidgeKeep'
stone,iron,trim,roof=range(4)
palette=[('FontStone',(.26,.236,.196),.86,0.),('FontIron',(.028,.027,.032),.63,.69),
         ('FontTrim',(.34,.182,.065),.47,.72),('CryptOak',(.157,.055,.024),.82,0.)]
verts,faces,slots=[],[],[]

# Local horizontal axes here are screen right and depth. Camera is at -X.
def loft(rows,m=stone):
    first=len(verts)
    n=len(rows[0])
    for j,row in enumerate(rows):
        a=len(verts)
        verts.extend((y,-x,z) for x,y,z in row)
        if j:
            for i in range(n):
                u,v=a+i,a+(i+1)%n
                faces.append((u-n,v-n,v,u))
    faces.extend([tuple(reversed(range(first,first+n))),tuple(range(a,a+n))])
    slots.extend([m]*(len(faces)-len(slots)))

def block(x,y,z,w,d,h,m=stone,angle=0):
    a,c=cos(angle),sin(angle)
    loft([[(x+i*w*a-j*d*c,y+i*w*c+j*d*a,k) for i,j in
           ((-.5,-.5),(.5,-.5),(.5,.5),(-.5,.5))] for k in (z,z+h)],m)

def drum(x,y,levels,n=8,m=stone):
    loft([[(x+r*sin(tau*(i+.5)/n),y-r*cos(tau*(i+.5)/n),z)
           for i in range(n)] for z,r in levels],m)

def spire(x,y,z,r,h,m=roof,n=8):
    drum(x,y,[(z-.11,r*1.09),(z+.12,r*1.09),(z+.145*h,.79*r),
              (z+.64*h,.26*r),(z+.94*h,.056*r)],n,m)
    drum(x,y,[(z+.89*h,.087*r),(z+.922*h,.09*r),(z+.96*h,.047*r),
              (z+h,.015)],6,trim)
    if h>6:
        for i in range(n):
            a=tau*(i+.5)/n
            loft([[(x+(r0+q)*sin(a)+p*cos(a),y-(r0+q)*cos(a)+p*sin(a),z0)
                   for p,q in ((-.052,-.046),(.052,-.046),(.052,.046),(-.052,.046))]
                  for z0,r0 in [(z+.09,r*1.09),(z+.145*h,.79*r),(z+.64*h,.26*r),(z+.91*h,.077*r)]],iron)

def lancet(x,y,z,w,h,ang=0,bars=False,door=False):
    # Archivolt of two opposing circular segments, with dark inset and stepped sill.
    a,c=cos(ang),sin(ang)
    def pt(t,p):
        return x+a*t-c*p,y+c*t+a*p
    def arch(r,base,top,d,m):
        spring=top-1.51*r
        section=[(-r,base),(r,base),(r,spring)]
        for k in range(1,6):
            t=k/5
            section.append((r*(1-t**1.86),spring+(top-spring)*t))
        section += [(-u,v) for u,v in section[-2:1:-1]]
        loft([[(*pt(u,p),v) for u,v in section] for p in (d,d+.095)],m)
    arch(w*.65,z-.12,z+h+.26,-.07,stone)
    arch(w*.5,z,z+h,-.105,iron)
    block(*pt(0,-.1),z-.15,w*1.5,.27,.17,stone,ang)
    if bars or door:
        for k in ([-.37,-.24,-.12,0,.12,.24,.37] if door else [0]):
            block(*pt(k*w,-.14),z,.09,.095,h-w*.59,iron if door else stone,ang)
        for k in ([.21,.51] if door else [.61]):
            block(*pt(0,-.15),z+h*k,w,.116,.12,trim if door else stone,ang)

def parapet(x,y,z,w,angle=0):
    block(x,y,z-.37,w,1.32,.45,stone,angle)
    count=max(1,round(w/1.86))
    for j in range(count):
        t=w*((j+.5)/count-.5)
        block(x+t*cos(angle),y+t*sin(angle),z,w/count*.61,.96,1.14,stone,angle)

def wall(start,end,height):
    x,y=start
    dx,dy=end[0]-x,end[1]-y
    w=hypot(dx,dy)
    angle=atan2(dy,dx)
    block(x+dx/2,y+dy/2,0,w,1.72,height-.51,stone,angle)
    block(x+dx/2,y+dy/2,height-.91,w,2.18,.62,stone,angle)
    parapet(x+dx/2,y+dy/2,height,w,angle)
    for i in range(2,int(w)-1,4):
        u,v=x+i*cos(angle),y+i*sin(angle)
        block(u,v,0,1.24,2.89,height*.66,stone,angle)
        block(u,v,height*.66,.94,2.37,height*.23,stone,angle)
        lancet(u+sin(angle)*.86,v-cos(angle)*.86,height*.45,.38,1.86,angle)

def bastion(x,y,r,z,spire_h=0):
    drum(x,y,[(0,r*1.16),(z*.26,r*1.13),(z*.32,r),
              (z-1.6,r),(z-.97,r*1.13),(z-.65,r*1.13),(z-.53,r*1.07),(z,r*1.07)])
    for i in range(8):
        a=tau*i/8
        u,v=sin(a),-cos(a)
        for row in range(2):
            lancet(x+.92388*r*u,y+.92388*r*v,z-4.8-row*4.6,r*.19,2.42,a)
        if not spire_h:
            block(x+.896*r*u,y+.896*r*v,z-.06,r*.52,.9,1.1,stone,a)
    if spire_h:
        spire(x,y,z,r*1.06,spire_h)

def hall(x,y,z,w,d,h):
    block(x,y,0,w,d,z)
    block(x,y,z-.66,w+.62,d+.6,.72)
    loft([[(x+u,y+v,z+t) for u,t in ((-w*.56,0),(w*.56,0),(0,h))]
          for v in (-d*.5-.33,d*.5+.33)],roof)
    block(x,y,z+h-.12,.43,d+.98,.38,iron)
    for s in (-1,1):
        for i in range(1,int(d),4):
            block(x+s*w*.5,y-d*.5+i,0,1.26,.9,z-.7)
            lancet(x+s*w*.5,y-d*.5+i+1.95,z-7.4,1.38,5.65,s*pi/2,True)
    for i in (-1,0,1):
        lancet(x+i*w*.235,y-d*.5,z-7.39,1.61,5.91,0,True)

# The rising perimeter leaves a short forecourt before the nave.
circuit=[(-28.16,-8),(-15,-14),(2,-16),(11,-16),(27.6,-9),(26,10),(10,16),(-17,16),(-28,8)]
for i,pt in enumerate(circuit):
    wall(pt,circuit[(i+1)%len(circuit)],(9,8,11,9,11,12,13,11,10)[i])
for i,r,z,h in [(0,4.05,15,0),(1,3.1,12,0),(2,2.93,14,6),(3,2.93,14,6),
                (4,4.58,16,0),(5,3.47,23,9),(6,3.2,16,0),(7,3.67,18,0),(8,3.28,21,8)]:
    bastion(*circuit[i],r,z,h)
block(6.5,-16.55,0,7.34,3.9,11.9)
lancet(6.5,-18.5,.16,4.15,7.38,0,True,True)
for i in range(3):
    lancet(4.8+1.7*i,-18.5,8.42,.82,2.31)
parapet(6.5,-18.18,11.97,7.44)
# Roofscape and stacked transepts.
block(-1,2,0,46,20,9.72)
hall(-18,5,19,10,17,6.4)
hall(18,5,17.8,11,16,6.32)
hall(8,9,23,9,11,6.6)
hall(-6,1.5,25.5,13.8,20.6,9.9)
for u in (-1,1):
    bastion(-6+u*6.4,-8.27,1.56,26.3,7.1)
    block(-6+u*4.76,-9.11,9.31,1.2,1.54,16.5)
    spire(-6+u*4.76,-9.11,25.72,.89,4.73,iron)
lancet(-6,-8.8,9.99,4.87,7.21,0,True,True)
def wheel(x,y,z,r):
    for rad,depth,m in [(r,.07,stone),(.88*r,.15,iron),(.25*r,.24,trim)]:
        loft([[(x+rad*cos(i*tau/24),y-k,z+rad*sin(i*tau/24))
               for i in range(24)] for k in [depth-.1,depth]],m)
    for j in range(12):
        a=tau*j/12
        loft([[(x+u*cos(a)-v*sin(a),y-p,z+u*sin(a)+v*cos(a))
               for u,v in ((0,-.057),(.89*r,-.074),(.89*r,.074),(0,.057))]
              for p in (.12,.2)])
wheel(-6,-9.13,28.99,2.56)
wheel(18,-3.33,19.84,1.44)
wheel(8,3.17,24.89,1.4)

def belfry(x,y,w,z,h):
    block(x,y,0,w,w,z)
    for k in (z-10.4,z-2.05,z-.46):
        block(x,y,k,w+.88,w+.88,.52)
    for i in range(4):
        angle=i*pi/2
        u,v=sin(angle),-cos(angle)
        for j in (-1,1):
            lancet(x+u*w*.5-v*j*w*.165,y+v*w*.5+u*j*w*.165,
                   z-9.31,w*.212,6.52,angle,True)
        a=x+(u-v)*w*.47
        c=y+(v+u)*w*.47
        block(a,c,0,1.47,1.47,z+.81)
        drum(a,c,[(z+.71,.93),(z+1.38,.77),(z+2.42,.71)])
        spire(a,c,z+2.4,.74,h*.36,iron)
    drum(x,y,[(z-.36,w*.52),(z+.8,w*.5),(z+2,w*.46)])
    spire(x,y,z+1.8,w*.49,h-1.8)
belfry(-7.2,5,9.6,39.2,20.8)
belfry(15.3,7,7.69,29.15,13.5)
bastion(-20.82,7,3.79,28.31,11.24)

b.ops.wm.read_factory_settings(use_empty=True)
b.context.preferences.filepaths.save_version=0
b.context.preferences.filepaths.file_preview_type='NONE'
scene=b.context.scene
scene.unit_settings.system='METRIC'
scene.render.threads_mode='FIXED'
scene.render.threads=2
mesh=b.data.meshes.new(NAME)
mesh.from_pydata(verts,[],faces)
for label,c,r,metal in palette:
    m=b.data.materials.new(label)
    m.diffuse_color=(*c,1)
    m.roughness=r
    m.metallic=metal
    m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=(*c,1)
    bs.inputs['Roughness'].default_value=r
    bs.inputs['Metallic'].default_value=metal
    mesh.materials.append(m)
mesh.polygons.foreach_set('material_index',slots)
bm=bmesh.new()
bm.from_mesh(mesh)
bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
bmesh.ops.triangulate(bm,faces=list(bm.faces))
bm.normal_update()
uv=bm.loops.layers.uv.new('UV0')
for f in bm.faces:
    k=max(range(3),key=lambda j:abs(f.normal[j]))
    for loop in f.loops:
        v=loop.vert.co
        loop[uv].uv=(v[(k+1)%3]/2.4,v[(k+2)%3]/2.4)
bm.to_mesh(mesh)
bm.free()
obj=b.data.objects.new(NAME,mesh)
obj['status']='Temporary distant architecture; no interior or route implications'
scene.collection.objects.link(obj)
b.context.view_layer.objects.active=obj
obj.select_set(True)
b.ops.export_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')),use_selection=True,
                       apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
                       axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
scene.render.engine='CYCLES'
scene.cycles.samples=5
scene.cycles.max_bounces=3
scene.render.resolution_x,scene.render.resolution_y=940,830
scene.render.resolution_percentage=100
scene.world=b.data.worlds.new('Evening')
scene.world.color=(.283,.331,.401)
def place(data,pos):
    ob=b.data.objects.new(data.name,data)
    scene.collection.objects.link(ob)
    ob.location=pos
    ob.rotation_euler=(Vector((0,0,26.8))-ob.location).to_track_quat('-Z','Y').to_euler()
    return ob
key=b.data.lights.new('Raking light','SUN')
key.color=(1.,.712,.445)
key.energy=3.7
key.angle=.07
place(key,(-28,73,75))
scene.camera=place(b.data.cameras.new('Approach'),(-157,-42,22))
scene.camera.data.lens=67
scene.camera.data.clip_end=500
scene.render.filepath=str(ROOT/'RidgeKeep.png')
b.ops.wm.save_as_mainfile(filepath=str(ROOT/'RidgeKeep.blend'),compress=True)
b.ops.render.render(write_still=True)
b.ops.wm.read_factory_settings(use_empty=True)
b.ops.import_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')))
o,=b.context.scene.objects
print('Round trip',o.dimensions[:],o.location[:],o.data.materials.keys(),
      len(o.data.loop_triangles),min(f.area for f in o.data.polygons))
assert o.data.materials.keys()==[row[0] for row in palette]
assert {f.material_index for f in o.data.polygons}==set(range(4))
assert o.location.length<.0001 and len(o.data.uv_layers)==1
assert abs(min((o.matrix_world@v.co).z for v in o.data.vertices))<.0001
assert min(f.area for f in o.data.polygons)>1.e-10
assert abs(o.dimensions.y-65)<1.2 and abs(o.dimensions.z-60)<.1
bm=bmesh.new()
bm.from_mesh(o.data)
assert all(e.is_manifold for e in bm.edges)
bm.free()
print('Verified enclosed shells at ground pivot')
