"""Blender 5.3 -b -t 8 -P servant.py [-- draft]. Metre scale, Z up."""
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
cloth=wool=material('Cloth',(.033,.041,.053))
sash=material('Sash',(.119,.014,.018))
boot=belt=material('Leather',(.067,.03,.017))
iron=material('Iron',(.161,.175,.187),.72)
brass=material('Brass',(.4,.21,.073),.74)
bone=material('Bone',(.54,.409,.261))
black=material('Shadow',(.003,.002,.002))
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
def interp(keys,t):
    q=t*(len(keys)-1)
    i=min(int(q),len(keys)-2)
    w=q-i
    a,b1,c,d=[keys[min(max(0,k),len(keys)-1)] for k in range(i-1,i+3)]
    return [B+.5*w*(C-A+w*(2*A-5*B+4*C-D+w*(3*(B-C)+D-A))) for A,B,C,D in zip(a,b1,c,d)]
def folds(a,u):
    v=a+.033*sin(5*u+3*a)+.025*sin(9*u-4*a)
    return .53*sin(12*v+2*cos(3*v))+.27*cos(21*v+2*sin(4*v))+.18*sin(36*v+u*3)+.08*cos(51*v)
def loft(m,keys,amount=.0,warp=None,N=20,H=10,edge=None):
    def f(a,u):
        z,x,y,r,s=interp(keys,u)
        g=amount*folds(a,u)
        if warp:z,g=warp(a,u,z,g)
        return (x+(r+g)*sin(a),y-(s+g)*cos(a),z)
    return drape(m,f,N,H,edge,True)
def ring(m,x,y,z,r,h,w,n=32,k=0):
    cord(m,[(x+r*cos(i*tau/n),y+k*sin(i*tau/n),z+h*sin(i*tau/n)) for i in range(n)],w,True)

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
# boots, breeches, sleeves and gloves
for side in [-1,1]:
    x=side*.155
    y=side*.072
    loft(boot,[(.003,x+.018*side,y-.075,.056,.147),(.025,x+.018*side,y-.075,.058,.149),(.064,x+.018*side,y-.071,.057,.145),(.105,x,y-.012,.047,.088),(.156,x,y,.048,.064),(.21,x,y,.053,.058),(.29,x*.94,y,.064,.077),(.38,x*.9,y,.072,.075),(.47,x*.88,y,.065,.063),(.49,x*.88,y,.07,.068)],.003,lambda a,u,z,g:(z,g+.006*sin(z*104+4*sin(a))*sin(pi*u)**2))
    for z in [.16,.37,.405]:
        loft(belt,[(z+i,x*(1 if z<.2 else .9),y,.057 if z<.2 else .075,.076 if z<.2 else .082) for i in (0,.024)],.001,lambda a,u,z,g:(z+.026*sin(a*side),g),H=1,N=14)
    loft(wool,[(.44,x*.88,y,.061,.06),(.54,x*.88,y,.067,.08),(.78,x*.78,y*.6,.087,.103),(1,x*.5,0,.091,.1)],.009)

    # Bent elbows under segmented pauldrons
    s=side
    elbow=Vector((.303*s,.025,1.175))
    wrist=Vector((.313*s,-.21-.055*s,1.022+.114*s))
    loft(cloth,[(1.119,.31*s,.021,.055,.061),(1.163,.305*s,.016,.064,.077),(1.23,.284*s,.021,.06,.07),(1.41,.218*s,.012,.075,.089),(1.47,.2*s,0,.036,.06)],.008,N=23,H=14)
    for j in range(3):
        z=1.291+j*.06
        x=(.265-j*.023)*s
        loft(iron,[(z,x,.01,.092,.115),(z+.013,x,.01,.092,.116),(z+.075,x-s*.018,.01,.073,.089),(z+.111,x-s*.034,.01,.028,.053)],.002,lambda a,u,z,g:(z-.043*sin(a*s)*(1-u),g),N=20,H=5)
        loft(brass,[(z+v,x,.01,.095,.119) for v in [0,.009]],0,lambda a,u,z,g:(z-.043*sin(a*s),g),N=20,H=1)
    tube(boot,[elbow,wrist],[.062,.035],16)
    for i in range(3):
        t=i*.265+.122
        r=.067-.031*t
        tube(iron,[elbow.lerp(wrist,t+q) for q in (0,.05,.26)],[r+.006,r,r-.009],14)
        tube(brass,[elbow.lerp(wrist,t+q) for q in (0,.025)],[r+.007,r+.006],14)
    # Exposed carpal bones
    hand=wrist+Vector((.006*s,-.058,-.05))
    tube(bone,[wrist,hand],[.027,.022])
    for i in range(5):
        q=(i-1.5)*.021
        l=(1,1.1,.99,.83,.81)[i]
        kn=hand+Vector((s*(.012 if i<4 else -.035),q-.032,-q*.83-.019))
        p=kn+Vector((.006*s,-.016,-.052))*l
        m=p+Vector((-.015*s,.005,-.031))*l
        tip=m+Vector((-.019*s,.014,-.012))*l
        if i==4:
            kn=hand+Vector((-.038*s,-.046,.024))
            p=kn+Vector((-.028*s,-.022,-.01))
            m=p+Vector((-.007*s,0,-.024))
            tip=m+Vector((.003*s,0,-.013))
        for v,w,r in [(wrist,kn,.012),(kn,p,.01),(p,m,.008),(m,tip,.006)]:
            tube(bone,[v,v.lerp(w,.55),w],[r,r*.69,r*.89],7)
# Undercoat and cutaway surcoat
loft(wool,[(.298,.015,0,.23,.131),(.57,0,0,.212,.128),(1,0,0,.155,.126)],.021,lambda a,u,z,g:(z+.093*cos(3*a+.6)*(1-u)**3,g),52,8)
def coat(a,u):
    z,x,y,r,s=interp([(.173,0,0,.333,.222),(.53,0,0,.267,.192),(.937,0,0,.165,.121),(1.105,0,0,.149,.111),(1.23,0,0,.157,.119),(1.387,0,0,.206,.147),(1.492,0,0,.208,.116),(1.55,0,0,.091,.09)],u)
    v=(1-u)**3
    z+=v*(.55*max(0,cos(a+.23))**12+.056*cos(8*a)+.058*sin(27*a)+.057*sin(34*a))+.012*sin(a*3+u*9)
    g=(.011+.02*v)*folds(a+.15*u,u)+.006*sin(61*z+3*a)*sin(pi*u)
    return ((r+g)*sin(a),-(s+g)*cos(a),z)

outer=drape(cloth,coat,78,23,None,False)
outer.modifiers.new('Hem','SOLIDIFY').thickness=.004
# Sash and belts
for z,r,h,m in [(1.035,.181,.114,sash),(1.075,.19,.056,belt),(.996,.199,.036,belt)]:
    loft(m,[(z+u,0,0,r,r-.025) for u in (0,h)],.004,lambda a,u,z,g:(z+(.013 if z>1.04 else .053)*sin(a),g),N=32,H=2)
ring(brass,0,-.172,1.105,.049,.036,.009,8)
for i in range(10):
    a=(i-4.5)*.24
    tube(brass,[(.19*sin(a),-.162*cos(a),1.098+.012*sin(a)),(.196*sin(a),-.175*cos(a),1.098+.012*sin(a))],[.009,.006],7)
# Ridged breastplate
loft(iron,[(1.146,0,0,.164,.14),(1.22,0,0,.178,.148),(1.358,0,0,.208,.163),(1.446,0,0,.211,.125),(1.493,0,0,.142,.11)],.002,lambda a,u,z,g:(z-.027*cos(a*2),g+.037*max(0,cos(a))**17),N=32,H=8)
for i in range(3):
    cord(brass,[((.174+.011*i)*sin(a),-(.143+.007*i+.04*max(0,cos(a))**17)*cos(a),1.16+.046*i-.028*cos(2*a)) for a in [j*tau/36 for j in range(36)]],.005,True)
def scarf(a,u):
    return ((.262-.165*u+.011*folds(a,u))*sin(a),-(.194-.078*u+.01*folds(a,u))*cos(a)-.035*u,1.337+.211*u+.076*abs(sin(a))*(1-u)+.016*sin(3*a+u*12))
drape(sash,scarf,42,10,None,True)
ring(brass,.006,-.201,1.366,.036,.042,.007,12)
# Cowl
def hood(a,u):
    z,x,y,r,s=interp([(1.657,0,-.182,.098,.143),(1.671,0,-.128,.121,.147),(1.681,0,-.04,.132,.153),(1.674,0,.053,.131,.153),(1.641,.006,.133,.115,.148),(1.58,.01,.18,.038,.107)],u)
    g=.002*folds(a,u)+.004*sin(23*u+4*a)*(1-u)
    return ((r+g)*sin(a),y-.06+.061*(1-u)**2*(1+cos(a))+.01*sin(4*a+u*6),z-(s+g)*cos(a)+.027*max(0,-cos(a))**36*(1-u)**3)

cowl=drape(wool,hood,46,13,wool)
cowl.data.flip_normals()
cowl.modifiers.new('Lining','SOLIDIFY').thickness=.005
loft(cloth,[(1.49,0,.108,.035,.013),(1.58,0,.108,.055,.028),(1.69,0,.089,.048,.032)],N=16,H=6)
for u in [.061,.114]:
    cord(belt,[hood(tau*j/42,u) for j in range(42)],.003,True)
loft(black,[(1.498,0,-.074,.08,.062),(1.582,0,-.082,.091,.075),(1.726,0,-.089,.094,.101),(1.795,0,-.07,.069,.044)],N=24,H=8)
# Anatomical facial planes, narrow jaw and sunken orbits
loft(bone,[(1.576,0,-.142,.036,.041),(1.6,0,-.152,.044,.054),(1.622,0,-.151,.039,.051),(1.648,0,-.146,.069,.061),(1.681,0,-.139,.073,.068),(1.704,0,-.142,.077,.075),(1.747,0,-.136,.074,.07),(1.775,0,-.119,.048,.042)],N=24,H=16)
loft(black,[(1.57,0,-.17,.035,.036),(1.6,0,-.173,.041,.039)],N=16,H=2)
loft(bone,[(1.543,0,-.165,.021,.031),(1.555,0,-.16,.039,.045),(1.57,0,-.16,.045,.048)],N=20,H=4)
for s in [-1,1]:
    tube(bone,[(.032*s,-.169,1.552),(.054*s,-.139,1.578),(.061*s,-.127,1.641)],[.016,.012,.013])
    tube(bone,[(.016*s,-.198,1.617),(.052*s,-.183,1.643),(.068*s,-.147,1.651)],[.011,.016,.013])
    loft(black,[(1.649,.031*s,-.201,.012,.009),(1.659,.033*s,-.202,.023,.014),(1.68,.034*s,-.2,.026,.015),(1.69,.032*s,-.199,.02,.012)],N=12,H=5)
    tube(bone,[(.005*s,-.214,1.685),(.037*s,-.207,1.697),(.06*s,-.186,1.693)],[.011,.012,.009])
    tube(eyes,[(.032*s,-.212,1.67),(.032*s,-.22,1.67)],[.007,.005],8)
    for i in range(5):
        x=(i+.5)*.008*s
        y=-.212+.00078*i*i
        for t,z in [(1,1.568),(-1,1.604)]:
            tube(bone,[(x,y,z),(x,y-.003,z+t*R.uniform(.009,.017))],[.0045,.0032],6)
loft(black,[(1.618,0,-.204,.013,.011),(1.636,0,-.207,.009,.01),(1.656,0,-.211,.003,.005)],N=9,H=3)

b.ops.object.select_all(action='SELECT')
b.context.view_layer.objects.active=list(scene.objects)[0]
b.ops.object.convert(target='MESH')
b.ops.object.join()
o=b.context.object
o.name=o.data.name='SM_GraveServant'
low=min(v.co.z for v in o.data.vertices)
scale=1.75/(max(v.co.z for v in o.data.vertices)-low)
for v in o.data.vertices:
    x,y,z=v.co
    v.co=Vector((-y,x,z-low))*scale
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
c=b.data.cameras.new('Camera')
scene.camera=obj('Camera',c)
aim(scene.camera,(4.9,-1.78,1.29),(0,0,.88))
c.lens=86
c.dof.use_dof=False
c.dof.focus_distance=5.15
c.dof.aperture_fstop=4.8
scene.render.resolution_x=768
scene.render.resolution_y=1344
scene.render.resolution_percentage=55 if draft else 76
scene.render.filepath=os.path.join(root,'draft.png' if draft else 'GraveServant.png')
if not draft:b.ops.wm.save_as_mainfile(filepath=os.path.join(root,'GraveServant.blend'),compress=True)
b.ops.render.render(write_still=True)
