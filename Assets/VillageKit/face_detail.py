"""Blender 5.3 -b -t 2 -P face_detail.py. Separate, blink-compatible village head studies."""
from pathlib import Path
from mathutils import Vector
import bpy

folder = Path(__file__).resolve().parent
# Reuse the actual hood, anatomical measurements and pivot exporter without
# running either the original mesh exports or their separate blink geometry.
original = (folder/'faces.py').read_text()
exec(original.split('for rogue,name in')[0])
base = original.split('make(name+\'Head\',hood+"""')[1].split('drape(skin,surface')[0]
base = base.replace('def plane(x,z):','def source_plane(x,z):')
scene.render.threads_mode='FIXED'
scene.render.threads=2
bpy.context.preferences.filepaths.file_preview_type='NONE'
scene.cycles.device='CPU'
scene.cycles.samples=6
detail = """
# Soften facial planes, retaining the existing lids' exact contact region.
def plane(x,z):
    q=abs(x)
    f=source_plane(x,z)
    blend=min(1,max(0,(abs(z-171)-6)/6))
    h=2.8*g(q,z,35,127,20,27)-1.5*g(q,z,0,102,16,4)
    h+=2.8*g(q,z,12,138,6,5)-1.9*g(q,z,8,132,5,2)
    h+=1.1*g(q,z,4,123,2,7)-.85*g(q,z,0,122,2.3,8)
    h+=1.8*g(q,z,23,105,17,12)-1.7*g(q,z,24,112,4,3)
    h+=1.85*g(q,z,19,88,13,16)+1.15*g(q,z,10,196,26,12)
    for i in range(3):
        h-=(.45 if rogue else .23)*g(q,z,4,197+6.1*i+sin(x*.13+i),36,.91)
    if rogue:
        h-=1.4*g(x,z,-32+.33*(z-189),190,1.8,13)
        h+=2.2*g(q,z,0,151,12,13)
    else:
        h+=1.9*g(q,z,31,132,16,20)-1.1*g(q,z,0,147,11,10)
    return f+h*blend
def head_surface(a,u):
    x,y,z=surface(a,u)
    y+=.013*(max(0,1-9*u)**1.7)*max(0,cos(a))
    return x,y,z
drape(skin,head_surface,136,132,None,True)
loft(hair,[(1.716,0,-.046,.081,.089),(1.74,0,-.065,.085,.102),
           (1.767,0,-.066,.069,.087),(1.789,0,-.062,.026,.032)],.004,N=46,H=9)
# Geometry laid on the original facial manifold. Taper tips rather than
# cutting cylinders across the temples, brows or lips.
def stroke(mat,path,w,thick=.48,n=10,style=0):
    vs=[]
    fs=[]
    for i in range(n+1):
        t=i/n
        x,z,h=path(t)
        dx,dz,_=path(t+.001)
        dx-=x
        dz-=z
        length=max(1e-7,hypot(dx,dz))
        taper=(.055+.945*(1-t)**.69) if style else (.035+.965*sin(pi*t)**.59)
        if style:
            taper*=.023+.977*min(1.,t*4.6)
        r=w*taper
        for j in range(6):
            a=tau*j/6
            vs.append(point(x+cos(a)*r*dz/length,z-cos(a)*r*dx/length,h+r*thick*sin(a)))
            if i:
                u=6*(i-1)+j
                v=6*(i-1)+(j+1)%6
                fs.append((u,v,v+6,u+6))
    mesh(mat,vs,fs)

def patch(mat,fun,n,m):
    vs=[fun(i/n,j/m) for i in range(n+1) for j in range(m+1)]
    fs=[(u,u+m+1,u+m+2,u+1) for i in range(n) for j in range(m)
        for u in [i*(m+1)+j]]
    mesh(mat,vs,fs)

# Asymmetric bow, softened vermilion border and a single lip parting.
def mouth(x):
    return 112.3-.026*abs(x)+.61*sin(x*.16)+.66*g(x,0,0,0,6,1)+(.9 if not rogue else -1.7)*(x/24)**2
def lips(t,v,upper):
    x=48*t-24
    volume=max(.003,1-(x/24)**2)**.72
    span=4.2+1.55*g(abs(x),0,6,0,4.4,1) if upper else -5.7
    z=mouth(x)+span*volume*v
    return point(x,z,volume*(1.36+1.95*sin(v*pi)-1.37*v))
for side in (-1,1):
    def lid(t,top):
        return 171+.72*t+((3.2 if rogue else 4.05) if top else -3.1)*(1-t*t)
    def cornea(t,v):
        q=2*t-1
        z=lid(q,False)+(lid(q,True)-lid(q,False))*v
        return point(side*(32+14*q),z,1.55+1.43*(1-q*q)*sin(v*pi))
    patch(white,cornea,30,10)
    for top in (False,True):
        stroke(skin,lambda t:(side*(18+28*t),lid(2*t-1,top),1.68),
               1.12 if top else .94,1.24,19)
    stroke(hair,lambda t:(side*(18+28*t),lid(2*t-1,True)-.37,2.96),.54,.78,20)
    stroke(skin,lambda t:(side*(19+27*t),lid(2*t-1,False)-2.35-sin(pi*t),.11),1.05,.58,18)
    stroke(skin,lambda t:(side*(21+24*t),lid(2*t-1,True)+2.25,.07),.81,.62,18)
    x,y,z=point(side*30.5,171,3.02)
    ell(iris,x,y,z,.00506,.00132,.00357)
    ell(black,x,y-.00124,z,.00209,.00058,.00232)
    ell(white,x-.00085,y-.00183,z+.0011,.00045,.00017,.00038)
    # Broken hair growth across the brow. Keep the attacker's old notch.
    def brow(t):
        return 183.5+4.1*sin(t*3.07)+(-2.6+5*t if rogue else .82)+side*.51
    stroke(hair,lambda t:(side*(12+44*t),brow(t),.95),2.82 if rogue else 2.15,.58,17)
    for i in range(37):
        d=R.uniform(.01,.92)
        if rogue and side<0 and .39<d<.49:continue
        a=R.uniform(-2.9,1.65)
        stroke(hair,lambda t:(side*(12+44*d+6*t),brow(d+.13*t)+a+(1-d)*2.6*t,1.69),
               R.uniform(.24,.71),.7,4)
    stroke(black,lambda t:(side*(5.9+8.1*t),133.8+1.22*sin(t*pi),.5),1.2,.73,10)
    stroke(skin,lambda t:(side*(10+6*sin(t*pi*.82)),137+2.6*cos(pi*t),-.14),1.25,.5,10)
    # Loosely draped temple locks with stray, finer fibres at the margins.
    for i in range(49):
        root=R.uniform(49,68)
        end=R.uniform(121,168) if rogue else R.uniform(76,155)
        phase=R.uniform(-.73,.83)
        bend=R.uniform(1,6)
        depth=R.uniform(1.1,5.3)
        def strand(t):
            x=root+bend*sin(6*t+phase)-6*t*t
            z=263-(263-end)*t
            return side*x,z,depth+3*sin(4*t+phase)-2*t+3-26*(1-t)**9
        stroke(hair,strand,R.uniform(.75,4.25),.71,14,1)

for upper in (True,False):
    patch(lip,lambda t,v:lips(t,v,upper),48,8)
stroke(hair,lambda t:(46*t-23,mouth(46*t-23),1.62*(1-(2*t-1)**2)),.53,.7,29)
# Sweep a broken fringe from a side part, beneath the crown into the temples.
for i in range(105):
    x=R.uniform(-58,58)
    side=1 if x>-15 else -1
    drop=(11 if rogue else 25)
    end=221-drop*exp(-((x-22)/23)**2)-.17*abs(x)+R.uniform(-6,14)
    start=x-side*(11 if rogue else 29)+R.uniform(-4,4)
    depth=R.uniform(1.,6.)
    wave=(-2 if rogue else -6)*side+R.uniform(-1.4,1.4)
    def fringe(t):
        return (start+(x-start)*t+wave*sin(4*t),260+(end-260)*t,
                depth+6*sin(t*pi)+3.6*(1-t)-25*(1-t)**8)
    stroke(hair,fringe,R.uniform(1.28,4.28),.56,13,1)
"""
detail += """
if rogue:
    for i in range(520):
        x=R.uniform(-48,48)
        z=R.uniform(82,99)+.59*abs(x)
        if abs(x)<24 and z>101:continue
        length=R.uniform(4.2,15.6)
        stroke(hair,lambda t:(x*(1-.111*t),z-length*t,1.1+3.1*t),R.uniform(.51,1.56),.73,3,1)
    for side in (-1,1):
        for i in range(83):
            x=R.uniform(1.8,20)
            z=126-.3*x+R.uniform(-2.6,2.6)
            stroke(hair,lambda t:(side*(x+t*(2+.2*x)),z-t*(5+.17*x),1.4+1.6*t),R.uniform(.39,.98),.65,4,1)
# Continuous folded cowl beneath the jaw. The hem is closed behind the hood.
def wrap(a,u):
    phase=3.35*tau*u+2.3*sin(a+4*u)+.94*cos(3*a+4*u)
    crease=.004*(.74*cos(phase)-.24*cos(phase*2.))+.003*folds(a,u)
    z=(1.464 if rogue else 1.451)+(.113 if rogue else .118)*u
    z+=u*(.009*sin(a*2+.5)+.017*(1-cos(a)))
    return ((.117-.023*u+crease)*sin(a),
            -.054-(.126+.011*sin(pi*u)+crease)*cos(a),z)
drape(cloth,wrap,84,58,None,True)
"""

heads=[]
for rogue,name in ((False,'Guide'),(True,'Outlaw')):
    env['rogue']=rogue
    make(name+'HeadDetail',hood+base+detail,(0,0,1.498))
    ob=bpy.context.object
    heads.append(ob)
    ob.location=(0,.19*(2*rogue-1),0)
    ob.rotation_euler.z=.26*(1-2*rogue)
    print(name,ob.dimensions[:],[m.name for m in ob.data.materials])

s=scene
b=bpy
preview=(folder/'review_faces.py').read_text()
s.render.resolution_x=1060
s.render.resolution_y=635
s.render.resolution_percentage=100
exec(preview[preview.index('def place'):preview.index('s.render.filepath')])
s.render.filepath=str(folder/'HeadDetail.png')
b.ops.wm.save_as_mainfile(filepath=str(folder/'HeadDetail.blend'),compress=True)
b.ops.render.render(write_still=True)
for role in ('Guide','Outlaw'):
    b.ops.wm.read_factory_settings(use_empty=True)
    for suffix in ('Head','HeadDetail'):
        b.ops.import_scene.fbx(filepath=str(folder/('SM_'+role+suffix+'.fbx')))
    a,c=[b.data.objects['SM_'+role+k] for k in ('Head','HeadDetail')]
    assert (a.location-c.location).length<.0001 and a.data.uv_layers.keys()==c.data.uv_layers.keys()
    assert [m.name.split('.')[0] for m in a.data.materials]==[m.name.split('.')[0] for m in c.data.materials]
    print('Verified',c.name,c.location[:],len(c.data.loop_triangles))
