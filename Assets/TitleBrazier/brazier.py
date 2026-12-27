"""Blender 5.3 -b -t 8 -P brazier.py [-- draft]. Metre scale, Z up."""
import bpy as b, random, os, sys
from math import *
from mathutils import Vector
b.ops.wm.read_factory_settings(use_empty=True)
R=random.Random(56)
draft='draft' in sys.argv
root=os.path.dirname(os.path.realpath(__file__))
scene=b.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=6 if draft else 36
scene.cycles.use_denoising=True
scene.cycles.max_bounces=4
prefs=b.context.preferences.addons['cycles'].preferences
try:
    prefs.compute_device_type='OPTIX'
    prefs.refresh_devices()
    for d in prefs.devices:
        d.use=d.type=='OPTIX'
        if d.use: scene.cycles.device='GPU'
except TypeError: pass
scene.view_settings.look='AgX - Medium High Contrast'
scene.world=b.data.worlds.new('Dusk')
scene.world.color=(.035,.052,.075)

def material(name,c,metal=0):
    m=b.data.materials.new('Grave'+name)
    m.diffuse_color=(*c,1)
    m.use_nodes=True
    node=m.node_tree.nodes.get('Principled BSDF')
    node.inputs['Base Color'].default_value=(*c,1)
    node.inputs['Metallic'].default_value=metal
    if name=='Eyes':
        node.inputs['Emission Color'].default_value=(1,.02,.004,1)
        node.inputs['Emission Strength'].default_value=4
    return m
iron=material('Iron',(.118,.109,.103),.79)
brass=material('Brass',(.481,.255,.094),.83)
black=material('Shadow',(.012,.006,.004))
eyes=material('Eyes',(.88,.008,.004))
def obj(name,data,m=None):
    o=b.data.objects.new(name,data)
    scene.collection.objects.link(o)
    if m:data.materials.append(m)
    return o
def mesh(m,v,f,smooth=True,bevel=0):
    d=b.data.meshes.new(m.name)
    d.from_pydata(v,[],f)
    o=obj(m.name,d,m)
    if smooth:
        for p in d.polygons:p.use_smooth=True
    if bevel:
        mod=o.modifiers.new('Wear','BEVEL')
        mod.width=bevel
        mod.segments=3
    return o
def cord(m,p,r,close=False):
    c=b.data.curves.new('Piping','CURVE')
    c.dimensions='3D'
    c.bevel_depth=r
    c.bevel_resolution=0
    s=c.splines.new('POLY')
    s.points.add(len(p)-1)
    for pt,xyz in zip(s.points,p):pt.co=(*xyz,1)
    s.use_cyclic_u=close
    return obj('Piping',c,m)
def drape(m,fun,N,H,edge=0,caps=False):
    rows=[[fun(tau*j/N,i/H) for j in range(N)] for i in range(H+1)]
    f=[(i*N+j,i*N+(j+1)%N,(i+1)*N+(j+1)%N,(i+1)*N+j) for i in range(H) for j in range(N)]
    if caps:f.extend([tuple(reversed(range(N))),tuple(range(H*N,H*N+N))])
    if edge:
        for p in (rows[0],rows[-1]):cord(edge,p,.002,True)
    return mesh(m,sum(rows,[]),f)
def tube(m,pts,r,n=10):
    axis=(Vector(pts[-1])-Vector(pts[0])).normalized()
    u=axis.orthogonal().normalized()
    v=axis.cross(u)
    vs=[]
    for t,pt in enumerate(pts):
        for j in range(n):
            a=tau*j/n
            vs.append(tuple(Vector(pt)+r[t]*(cos(a)*u+sin(a)*v)))
    end=len(vs)-n
    fs=[(k+j,k+(j+1)%n,k+(j+1)%n+n,k+j+n) for k in range(0,end,n) for j in range(n)]
    mesh(m,vs,fs+[tuple(reversed(range(n))),tuple(range(end,end+n))])

def polar(a,r,z,x=0):
    return (r*cos(a)-x*sin(a),r*sin(a)+x*cos(a),z)
def lathe(m,keys,n=48):
    return drape(m,lambda a,t:polar(a,*keys[round(t*(len(keys)-1))]),n,len(keys)-1,None,True)
def tor(m,r,z,w):
    cord(m,[polar(j*tau/60,r,z) for j in range(60)],w,True)
def band(m,x,y,z,h,r,n=14):
    tube(m,[(x,y,z+d*h) for d in (0,.18,.82,1)],[r*.83,r,r,r*.83],n)
# Raised iron bowl with stepped beaded rim
lathe(iron,[(.057,.862),(.087,.871),(.109,.921),(.182,.956),(.225,1.014),(.284,1.143),(.323,1.261),(.327,1.303),(.305,1.307),(.294,1.267),(.255,1.153),(.17,1.019),(.085,.977)])
for r,z,w,m in [(.074,.87,.012,brass),(.103,.912,.009,brass),(.195,.969,.011,iron),(.209,.987,.007,brass),(.285,1.141,.009,brass),(.314,1.226,.012,iron),(.322,1.248,.009,brass),(.329,1.302,.011,brass)]:
    tor(m,r,z,w)
# Twelve flame-shaped finials on split ribs
for i in range(12):
    a=i*tau/12
    h=.295 if i%2==0 else .165
    def crown(a0,u):
        r,z,w,d=[(.319,1.241,.024,.015),(.334,1.303,.026,.017),(.345,1.303+h*.28,.038,.018),(.35,1.303+h*.49,.02,.013),(.346,1.303+h*.76,.01,.007),(.331,1.305+h,.001,.001)][round(u*5)]
        return polar(a,r+d*cos(a0),z,w*sin(a0))
    drape(iron,crown,6,5,None,True)
    cord(brass,[polar(a,.352,1.317),polar(a,.363,1.303+h*.28),polar(a,.362,1.303+h*.49),polar(a,.352,1.303+h*.76)],.004)
    tube(brass,[polar(a,.34,1.28),polar(a,.355,1.28),polar(a,.361,1.28)],[.016,.013,.008],8)
    for side in [-1,1]:
        pts=[polar(a+side*tau/24*q,r,z) for q,r,z in [(0,.18,.952),(.57,.24,1.042),(.98,.284,1.133),(.76,.303,1.176),(.33,.319,1.215),(0,.324,1.259)]]
        cord(iron,pts,.013)
        cord(brass,[polar(a+side*tau/24*q,r,z) for q,r,z in [(0,.189,.965),(.55,.252,1.053),(.93,.294,1.133),(.73,.315,1.176),(.3,.332,1.215),(0,.337,1.254)]],.004)
# Three splayed forged legs, pointed arches and looped chain
lathe(iron,[(.008,.434),(.062,.559),(.089,.588),(.054,.663),(.081,.694),(.072,.743),(.044,.772),(.044,.851),(.075,.879)],12)
for z,r in [(.584,.084),(.694,.081),(.783,.044),(.843,.052)]:tor(brass,r,z,.008)
for k in range(3):
    a=tau*k/3-pi/2
    x,y,_=polar(a,.31,0)
    band(iron,x,y,0,.039,.063,8)
    band(brass,x,y,.031,.024,.052,8)
    pts=[polar(a,r,z) for r,z in [(.31,.04),(.31,.105),(.275,.181),(.181,.345),(.106,.515),(.072,.64),(.073,.738),(.167,.873),(.217,1.013)]]
    tube(iron,pts,[.043,.036,.026,.02,.024,.035,.032,.025,.035],10)
    cord(brass,[(x+.018*cos(a),y+.018*sin(a),z) for x,y,z in pts],.006)
    for r,z in [(.31,.088),(.077,.635),(.074,.725),(.208,.98)]:
        x,y,_=polar(a,r,z)
        band(brass,x,y,z,.021,.04,10)
    for side in [-1,1]:
        cord(iron,[polar(a,r,z,side*t) for r,z,t in [(.18,.353,0),(.16,.25,.069),(.128,.193,.113),(.099,.165,.147),(.093,.148,.16108)]],.012)
    # Tangential chain links along a hanging arc
    def anchor(t):
        return Vector(polar(a+tau/3*t,.338-.055*sin(pi*t),1.235-.216*sin(pi*t)))
    for j in range(25):
        t=j/24
        p=anchor(t)
        tangent=(anchor(t+.003)-anchor(t-.003))/.006
        radial=Vector(polar(a+tau/3*t,1,0))
        cross=radial.cross(tangent).normalized()
        if j%2:cross=tangent.cross(cross).normalized()
        cord(iron if j%4 else brass,[p+tangent*.029*cos(i*tau/10)+cross*.014*sin(i*tau/10) for i in range(10)],.0046,True)
# Ember bed with a low mound of fractured charcoal
lathe(eyes,[(.266,1.234),(.284,1.29),(.17,1.315),(.001,1.332)])
coal=[]
for ring,n in enumerate((1,6,12,17,24,27)):
    for i in range(n):
        a=tau*i/n+ring*.74
        rad=.05*ring
        z=1.337-.049*(rad/.25)**2+R.uniform(-.006,.008)
        size=R.uniform(.027,.044)
        vs=[]
        for h,r in [(-.026,.83),(.0,1),(.023,.61)]:
            for j in range(5):
                x,y,_=polar(a,rad,z)
                q=R.uniform(.73,1.18)*r*size
                vs.append((x+q*cos(j*tau/5+a),y+q*sin(j*tau/5+a),z+h+R.uniform(-.011,.012)))
        coal.extend(vs)
        mesh(black if R.random()<.85 else eyes,vs,[tuple(reversed(range(5))),tuple(range(10,15))]+[(k+j,k+(j+1)%5,k+(j+1)%5+5,k+j+5) for k in (0,5) for j in range(5)],False)
print('Coal radius, peak',max(hypot(x,y) for x,y,z in coal),max(z for x,y,z in coal))
b.ops.object.select_all(action='SELECT')
b.context.view_layer.objects.active=list(scene.objects)[0]
b.ops.object.convert(target='MESH')
b.ops.object.join()
o=b.context.object
o.name=o.data.name='SM_TitleBrazier'
low=min(v.co.z for v in o.data.vertices)
scale=1.6/(max(v.co.z for v in o.data.vertices)-low)
for v in o.data.vertices:
    x,y,z=v.co
    v.co=Vector((x,y,z-low))*scale
b.ops.object.mode_set(mode='EDIT')
b.ops.mesh.select_all(action='SELECT')
b.ops.mesh.normals_make_consistent(inside=False)
b.ops.mesh.quads_convert_to_tris()
b.ops.object.mode_set(mode='OBJECT')
uv=o.data.uv_layers.new()
for p in o.data.polygons:
    k=max(range(3),key=lambda i:abs(p.normal[i]))
    for index in p.loop_indices:
        v=o.data.vertices[o.data.loops[index].vertex_index].co
        uv.data[index].uv=(v[(k+1)%3]/2.4,v[(k+2)%3]/2.4)
o.data.calc_loop_triangles()
count=len(o.data.loop_triangles)
print(count, list(o.dimensions), [m.name for m in o.data.materials])
if not draft:
    assert count<40000
    b.ops.export_scene.fbx(filepath=os.path.join(root,o.name+'.fbx'), use_selection=True, object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
def aim(o,pos,target):
    o.location=pos
    o.rotation_euler=(Vector(target)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
def light(pos,color,power,size,target=(0,0,1.22)):
    l=b.data.lights.new('Area','AREA')
    l.energy=power
    l.color=color
    l.shape='DISK'
    l.size=size
    aim(obj('Area',l),pos,target)
light((-1,.295,2.18),(1,.395,.123),185,.52)
light((1.4,-1.1,2.12),(.65,.78,1),36,.88)
light((.7,.58,1.45),(.37,.55,1),64,.52)
light((-.76,-.37,.39),(1,.35,.11),8,.42)
l=b.data.lights.new('Coal glow','POINT')
l.energy=13
l.color=(1,.145,.025)
l.shadow_soft_size=.15
obj('Coal glow',l).location=(0,0,1.4)
c=b.data.cameras.new('Camera')
scene.camera=obj('Camera',c)
aim(scene.camera,(3.1,-4.2,2.52),(0,0,.843))
c.lens=86
c.dof.use_dof=False
c.dof.focus_distance=5.15
c.dof.aperture_fstop=4.8
scene.render.resolution_x=768
scene.render.resolution_y=1344
scene.render.resolution_percentage=55 if draft else 76
scene.render.filepath=os.path.join(root,'draft.png' if draft else 'TitleBrazier.png')
if not draft:b.ops.wm.save_as_mainfile(filepath=os.path.join(root,'TitleBrazier.blend'),compress=True)
b.ops.render.render(write_still=True)
