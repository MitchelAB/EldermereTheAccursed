"""Blender 5.3 -b -t 8 -P portrait.py [-- draft]. Metre scale, Z up."""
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
def mat(name,c,scale=40,metal=0,rough=.75,glow=0):
    m=b.data.materials.new(name)
    m.use_nodes=True
    n=m.node_tree.nodes
    link=m.node_tree.links.new
    p=n.get('Principled BSDF')
    p.inputs['Metallic'].default_value=metal
    p.inputs['Roughness'].default_value=rough
    if glow:
        p.inputs['Emission Color'].default_value=(*c,1)
        p.inputs['Emission Strength'].default_value=glow
    pos=n.new('ShaderNodeTexCoord')
    def noise(f):
        t=n.new('ShaderNodeTexNoise')
        t.inputs['Scale'].default_value=f
        t.inputs['Detail'].default_value=5
        link(pos.outputs['Object'],t.inputs[0])
        return t.outputs[0]
    ramp=n.new('ShaderNodeValToRGB')
    for e,f,k in zip(ramp.color_ramp.elements,(.31,.7),(.34,1.7)):
        e.position=f
        e.color=(*(a*k for a in c),1)
    link(noise(scale),ramp.inputs[0])
    link(ramp.outputs[0],p.inputs[0])
    bump=n.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value=.54
    bump.inputs['Distance'].default_value=.055/scale
    link(noise(scale*9),bump.inputs['Height'])
    link(bump.outputs[0],p.inputs['Normal'])
    if metal: link(noise(scale*3),p.inputs['Roughness'])
    return m
cloth=mat('Ash linen',(.032,.037,.043),101)
wool=mat('Woad mantle',(.021,.027,.035),87)
black=mat('Soot',(.00004,.000028,.000024))
belt=mat('Oiled oxhide',(.072,.032,.016),56)
boot=mat('Glove hide',(.026,.015,.012),65)
brass=mat('Tarnished gilt',(.47,.234,.076),87,.85)
iron=mat('Pewter',(.28,.29,.29),60,.87)
stone=mat('Limestone',(.021,.018,.016),6)
fog=mat('Mist',(.084,.123,.15),1.8,glow=.78)
ember=mat('Cinders',(1,.26,.04),glow=5)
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
    c.bevel_resolution=2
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
def loft(m,keys,amount=.0,warp=None,N=96,H=48,edge=None):
    def f(a,u):
        z,x,y,r,s=interp(keys,u)
        g=amount*folds(a,u)
        if warp:z,g=warp(a,u,z,g)
        return (x+(r+g)*sin(a),y-(s+g)*cos(a),z)
    return drape(m,f,N,H,edge,True)
def ring(m,x,y,z,r,h,w,n=32,k=0):
    cord(m,[(x+r*cos(i*tau/n),y+k*sin(i*tau/n),z+h*sin(i*tau/n)) for i in range(n)],w,True)
# Back-swept travelling cloak
def cape(a,u):
    a=a-pi
    g=folds(a,u)*(.05-.04*u)
    return (.11*(1-u)**2+(.413-.2*u+g)*sin(a),.31*(1-u)+.084-(.244-.19*u+g)*cos(a),.023+1.48*u+(.05*abs(sin(a))+.02*sin(9*a)+.005*cos(41*a))*(1-u)**5)
drape(wool,cape,220,100,wool)
# boots, breeches, sleeves and gloves
for side in [-1,1]:
    x=side*.155
    y=side*.075
    loft(boot,[(.006,x+.018*side,y-.075,.056,.147),(.025,x+.018*side,y-.075,.058,.149),(.064,x+.018*side,y-.071,.057,.145),(.105,x,y-.012,.047,.088),(.156,x,y,.048,.064),(.21,x,y,.053,.058),(.29,x*.94,y,.064,.077),(.38,x*.9,y,.072,.075),(.47,x*.88,y,.065,.063),(.49,x*.88,y,.07,.068)],.003,lambda a,u,z,g:(z,g+.006*sin(z*104+4*sin(a))*sin(pi*u)**2))
    for z in [.16,.37,.405]:
        loft(belt,[(z+i,x*(1 if z<.2 else .9),y,.057 if z<.2 else .075,.076 if z<.2 else .082) for i in (0,.024)],.001,lambda a,u,z,g:(z+.026*sin(a*side),g),H=4,edge=boot)
    loft(wool,[(.44,x*.88,y,.061,.06),(.54,x*.88,y,.067,.08),(.78,x*.78,y*.6,.087,.103),(1,x*.5,0,.091,.1)],.009)
    def arm(a,u,z,g):
        return z,g+.011*sin(86*z+3*cos(a)+sin(a*5+z*23))*sin(pi*u)
    loft(cloth,[(.945,.306*side,-.077,.043,.047),(1.12,.306*side,-.013,.064,.062),(1.17,.296*side,.01,.063,.064),(1.205,.291*side,.011,.077,.072),(1.28,.269*side,.006,.071,.071),(1.42,.218*side,0,.086,.102),(1.501,.181*side,0,.069,.074)],.007,arm,120,78)
    for i in range(4):
        z=.925+i*.043
        loft(boot if i%2 else belt,[(z+j,.31*side,-.09+(z+j-.925)*.35,.048+i*.005,.051+i*.005) for j in (0,.046)],.002,lambda a,u,z,g:(z+.011*cos(a)+.008*sin(2*a),g),H=6,edge=boot)
    loft(boot,[(.829,.32*side,-.113,.025,.044),(.872,.319*side,-.107,.029,.049),(.93,.31*side,-.09,.039,.043),(.956,.311*side,-.08,.041,.043)],.002)
    for i in range(5):
        yy=-.15+.022*i
        xx=.32 if i<4 else .291
        if i==4:yy=-.153
        z0=.75+(.011,.0,.009,.024,.057)[i]
        loft(boot,[(z0,(xx-.018)*side,yy+.013,.004,.005),(z0+.009,(xx-.008)*side,yy+.008,.01,.01),(z0+.037,xx*side,yy,.011,.011),(.844 if i<4 else .869,(xx+.006)*side,yy,.012,.013),(.862 if i<4 else .901,xx*side,yy+.012,.012,.012)],N=25,H=16)
# Undercoat and cutaway surcoat
loft(wool,[(.337,.015,0,.256,.15),(.57,0,0,.221,.139),(1,0,0,.155,.126)],.021,lambda a,u,z,g:(z+.093*cos(3*a+.6)*(1-u)**3,g),192,65,wool)
def coat(a,u):
    z,x,y,r,s=interp([(.173,0,0,.329,.199),(.53,0,0,.245,.17),(.937,0,0,.181,.144),(1.105,0,0,.159,.128),(1.23,0,0,.171,.124),(1.387,0,0,.206,.147),(1.492,0,0,.208,.116),(1.55,0,0,.091,.09)],u)
    v=(1-u)**3
    z+=v*(.55*max(0,cos(a+.23))**12+.036*cos(8*a)+.006*sin(47*a))+.012*sin(a*3+u*9)
    g=(.011+.02*v)*folds(a+.15*u,u)+.006*sin(61*z+3*a)*sin(pi*u)
    return ((r+g)*sin(a),-(s+g)*cos(a),z)
drape(cloth,coat,248,137,wool)

# Girdle and sagging baldric
for z0,d,tilt in [(1.066,.075,.018),(.997,.038,-.067)]:
    def strap(a,u):
        r=.183+(.022 if d<.05 else 0)
        return (r*sin(a),-(r-.023)*cos(a),z0+u*d+tilt*sin(a+.22))
    drape(belt,strap,120,6,boot)
    for i in range(-6,7):
        x,y,z=strap(i*.213,.5)
        ring(brass,x,y-.002,z,.003,.003,.003,8)
    x,y,z=strap(.0,.5)
    cord(brass,[(x+q*.048,y-.007,z+w*d*.51) for q,w in [(-1,-.8),(-.83,-1),(.83,-1),(1,-.8),(1,.8),(.83,1),(-.83,1),(-1,.8)]],.005,True)
    cord(brass,[(x-.048,y-.007,z),(x+.013,y-.016,z)],.003)
for side in (-1,1):
    for j in range(33):
        t=j/32
        ring(brass,.043+side*.141*t,-.18+.101*t**2,.985+.074*t-.064*sin(pi*t)-side*.041*t,.005,.0035,.0013,12,.004*(j%2))
# Shoulder capelet
def mantle(a,u):
    r=.327-.216*u+.014*folds(a,u)
    z=1.21+.348*u+(.137*abs(sin(a))+.051*sin(a+.18)+.018*cos(6*a))*(1-u)
    z+=.066*sin(pi*u)*abs(sin(a))
    return r*sin(a),-(.196-.081*u+.014*folds(a,u))*cos(a),z
drape(wool,mantle,180,60,wool)
for i in [.033,.055]:cord(belt,[mantle(tau*j/240,i) for j in range(240)],.0022,True)
# Layered twisted linen around throat
for j in range(4):
    def scarf(a,u):
        v=(j+1.45*u)/4.35
        g=.01*sin(pi*u)+.004*sin(4*a+v*8)+.003*cos(11*a+v*9)
        return ((.252-.14*v+g)*sin(a),-(.208-.078*v+g)*cos(a),1.29+.292*v+.096*abs(sin(a))*(1-v)+.017*sin(a+1.3*j)+.013*cos(a*3+2*j))
    drape(cloth,scarf,168,23,cloth)
# Hood, deep opening cut in bias
def hood(a,u):
    z,x,y,r,s=interp([(1.657,0,-.182,.098,.143),(1.671,0,-.128,.121,.147),(1.681,0,-.04,.132,.153),(1.674,0,.053,.131,.153),(1.641,.006,.133,.115,.148),(1.58,.01,.18,.038,.107)],u)
    g=.002*folds(a,u)+.004*sin(23*u+4*a)*(1-u)
    return ((r+g)*sin(a),y+.061*(1-u)**2*(1+cos(a))+.01*sin(4*a+u*6),z-(s+g)*cos(a)+.027*max(0,-cos(a))**36*(1-u)**3)
drape(wool,hood,180,82,wool)
for u in (.023,.046):
    cord(belt,[hood(j*tau/180,u) for j in range(180)],.0026,True)
loft(black,[(1.49,0,-.042,.09,.045),(1.58,0,-.055,.106,.074),(1.716,0,-.065,.107,.081),(1.795,0,-.071,.079,.059)],.002)
# Throat veil, falling away under the brow
for k in range(3):
    def veil(a,u):
        z=1.516+.027*k+.044*u+.014*sin(a+k*.8)+.023*max(cos(a),0)**9
        g=.003*folds(a,u)+.006*sin(pi*u)
        return ((.089+g)*sin(a),-.062-(.082+.006*(2-k)+g)*cos(a),z)
    drape(wool,veil,84,14,wool)
# Filigree brooch
x,y,z=.13,-.203,1.431
for r in [.011,.033,.042]:
    ring(brass,x,y,z,r,r,.003)
for j in range(12):
    a=j*pi/6
    ring(iron,x+.024*sin(a),y-.001,z+.024*cos(a),.008,.009,.002)
for j in range(2):
    for i in range(49):
        t=i/48
        ring(brass,x-.297*t,-.203-.04*sin(t*pi)+.018*t*t,z-.018*t-(.101+.031*j)*sin(pi*t),.005,.004,.0014,12,.004*(i%2))
# Turn the sitter slightly towards the dying light
for ob in scene.objects:
    ob.rotation_euler.z=-.264
# Gothic niche and paving
def block(x,y,z,w,d,h,m=stone):
    b.ops.mesh.primitive_cube_add(location=(x,y,z))
    o=b.context.object
    o.data.materials.append(m)
    for v in o.data.vertices:v.co=Vector((v.co.x*w/2,v.co.y*d/2,v.co.z*h/2))
    be=o.modifiers.new('Edge','BEVEL')
    be.width=.007
    be.segments=2
for i in range(-4,5):
    for j in range(-3,4):block(i*.45+.134*(j%2),j*.444,-.052,.448,.441,.102)
block(0,.83,2.22,.121,.63,.333)
for side in (-1,1):
    for i in range(9):block(side*.85,1.21,.15+i*.3,.39,.73,.297)
    for h,w in [(1.493,.385),(1.522,.406),(.125,.403),(.16,.385)]:
        block(side*.514,.969,h,w,.536,.034)
    for i in range(6):block(side*.505,1,.125+i*.25,.339,.397,.247)
    for i in range(10):
        v=[(side*(-.325+r*cos((i+k)*pi/30)),y,1.50+r*sin((i+k)*pi/30)) for y in (.798,1.2) for r,k in [(.65,.01),(.96,.01),(.96,.99),(.65,.99)]]
        mesh(stone,v,[(0,1,2,3),(4,7,6,5)]+[(i,(i+1)%4,(i+1)%4+4,i+4) for i in range(4)],False,.005)
    for r in [.652,.693,.792]:
        cord(stone,[(side*(r-.325),.79,0)]+[(side*(-.311+r*cos(k*pi/120)),.79,1.5+r*sin(k*pi/120)) for k in range(41)],.017)
block(0,2.3,1,5,.01,4,fog)
for i in range(90):
    x,y,z=R.uniform(-.65,.65),R.uniform(-.54,.65),R.random()**2*1.95
    r=.0014*R.random()
    mesh(ember,[(x-r,y,z),(x+r,y,z),(x+r,y,z+4*r)],[(0,1,2)])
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
light((.79,-1,2.38),(.65,.78,1),36,.88)
light((.7,.58,1.45),(.37,.55,1),64,.52)
light((-.76,-.37,.39),(1,.35,.11),8,.42)
c=b.data.cameras.new('Camera')
scene.camera=obj('Camera',c)
aim(scene.camera,(0,-5.2,1.18),(0,0,.941))
c.lens=86
c.dof.use_dof=True
c.dof.focus_distance=5.15
c.dof.aperture_fstop=4.8
scene.render.resolution_x=768
scene.render.resolution_y=1344
scene.render.resolution_percentage=50 if draft else 100
scene.render.filepath=os.path.join(root,'draft.png' if draft else 'T_AccursedPortrait.png')
if not draft:b.ops.wm.save_as_mainfile(filepath=os.path.join(root,'AccursedPortrait.blend'),compress=True)
b.ops.render.render(write_still=True)
