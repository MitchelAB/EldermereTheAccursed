"""Hooded character studies. Local Z0 at neck joint, original 2.4m UV tiling."""
from pathlib import Path
import bpy
from mathutils import Vector
folder=Path(__file__).resolve().parent
source=folder.parent/'GraveServant'/'servant.py'
setup,body=source.read_text().split('# boots, breeches, sleeves and gloves')
env={'__file__':str(source)}
exec(setup,env)
scene=bpy.context.scene
bpy.context.preferences.filepaths.save_version=0
helper=(source.parent/'Articulated'/'articulate.py').read_text()
exec(helper[helper.index('def make('):helper.index('# Shorten the front cloth')].replace('SM_Walker','SM_'))
hood=body[body.index('def hood'):body.index("cowl.modifiers.new")]+"""
cowl.modifiers.new('Lining','SOLIDIFY').thickness=.005
cord(boot,[hood(i*tau/72,0) for i in range(72)],.0024,True)
"""
exec("""
skin=material('Skin',(.355,.196,.129))
lip=material('Lip',(.214,.074,.056))
hair=material('Hair',(.035,.018,.01))
white=material('Sclera',(.27,.215,.17))
iris=material('Iris',(.044,.056,.039))
def ell(m,x,y,z,rx,ry,rz):
    drape(m,lambda a,u:(x+rx*sin(a)*sin(pi*u),y-ry*cos(a)*sin(pi*u),z-rz*cos(pi*u)),20,12)
""",env)
for rogue,name in ((False,'Guide'),(True,'Outlaw')):
    env['rogue']=rogue
    make(name+'Head',hood+"""
# Parametric facial planes, with measurements in millimetres.
width=1.038 if rogue else .948
def g(x,z,cx,cz,sx,sz):
    return exp(-((x-cx)/sx)**2-((z-cz)/sz)**2)
def plane(x,z):
    q=abs(x)
    f=157+8*g(q,z,0,159,59,80)
    # Hollow temples, cheek and nasolabial crease, variation between the performers.
    f-=6*g(q,z,53,127,19,17)+4*g(q,z,62,184,13,16)
    f-=(3.3 if rogue else 1.8)*g(q,z,17+.38*(138-z),121,3.8,17)
    f+=2.4*g(q,z,12,182,6,12)-2*g(q,z,0,184,2.8,16)
    f+=1.3*sin(x*.09+z*.037)+.55*sin(z*.23+x*.053)
    if rogue: f+=3*g(q,z,12,149,13,14)-2*g(q,z,31,160,23,6)
    f+=12*g(q,z,32,184,32,10)-8*g(q,z,33,172,22,12)+10*g(q,z,42,150,23,16)
    f+=18*g(q,z,0,159,10,30)+20*g(q,z,0,141,11,10)+10*g(q,z,12,137,6,6)
    f+=12*g(q,z,0,111,27,18)+12*g(q,z,0,81,23,12)-4*g(q,z,0,97,20,5)
    return f-.0062*x*x
def point(x,z,t=0):
    return (width*x*.001,-(plane(x,z)+t)*.001,1.498+z*.001)
def surface(a,u):
    z=68+202*u
    r=interp([(0,18),(1,50 if rogue else 43),(2,62),(3,71),(4,74),(5,76),(6,75),(7,62),(8,25)],u)[1]
    x=r*sin(a)
    edge=max(0,cos(a))
    y=64+94*cos(a)
    y+=min(1,edge*2.7)*(plane(x,z)-y)
    return (width*x*.001,-y*.001,1.498+(225+.015*(z-225) if z>225 else z)*.001)
drape(skin,surface,112,90,None,True)
loft(hair,[(1.716,0,-.063,.084,.106),(1.74,0,-.065,.086,.104),(1.767,0,-.066,.066,.084),(1.779,0,-.062,.028,.039)],.003,N=42,H=7)
for s in (-1,1):
    # Almond eye aperture and eyelid rims
    def lid(t,top):
        return 171+.72*t+((3.2 if rogue else 4.05) if top else -3.1)*(1-t*t)
    for top in (False,True):
        cord(skin,[point(s*(32+14*t),lid(t,top),2.1) for t in [i/10 for i in range(-10,11)]],.00145)
    verts=[]
    for i in range(25):
        t=(i-12)/12
        for j in range(9):
            z=lid(t,False)+(lid(t,True)-lid(t,False))*j/8
            verts.append(point(s*(32+14*t),z,1.6+1.18*(1-t*t)*sin(j*pi/8)))
    mesh(white,verts,[(k,k+1,k+10,k+9) for i in range(24) for j in range(8) for k in [9*i+j]])
    x,y,z=point(s*31,171,3.0)
    ell(iris,x,y,z,.0047,.0021,.0039)
    ell(black,x,y-.002,z,.0022,.001,.0024)
    for i in range(4):
        cord(hair,[point(s*(13+3*j),181+i+4*sin(j*.198)+(j*.36 if rogue else 1.7),1.6) for j in range(15)],.00093)
    cord(hair,[point(s*(7+i),134+sin(.46*i),1.1) for i in range(8)],.00115)
    for i in range(34):
        t=R.uniform(-3,9)
        h=R.uniform(69,137)
        cord(hair,[point(s*(53+t+6*sin(j*.25+i*.04)),238-h*j/20,4.2) for j in range(21)],.0018)
    for i in range(4):
        cord(skin,[point(s*(20+j*2),163-2*i-.7*sin(j*.36),.43) for j in range(14)],.00062)
    for i in range(55):
        end=R.uniform(206,219)+10*cos(i*.083+s*.9)
        cord(hair,[point(s*(i*1.12+7*sin(.18*j+i*.06)),end+(244-end)*j/13,7.+.9*j) for j in range(14)],.00175)
    for i in range(6):
        cord(hair,[point(s*(15+2.25*j),182+R.random()*3+6*sin(.14*j),3.) for j in range(18)],.00072)
for i in range(-2,4):
    cord(lip if i else hair,[point(x,113+i*(1-(x/24)**2)+1.1*sin(abs(x)*.26)-.055*abs(x)+.45*sin(x*.13),2+(.4 if not i else 0)) for x in range(-23,24)],.00096)
if rogue:
    for i in range(670):
        x=R.uniform(-49,49)
        z=R.uniform(76,102)+.68*abs(x)
        if abs(x)<24 and z>102:continue
        cord(hair,[point(x,z,1),point(.97*x,z-R.uniform(4,15),3.5)],.00105)
    loft(cloth,[(1.464,0,-.03,.108,.113),(1.515,0,-.064,.104,.136),(1.586,0,-.067,.094,.132)],.007)
else:
    loft(cloth,[(1.451,0,-.03,.114,.105),(1.518,0,-.057,.108,.141),(1.558,0,-.066,.093,.111)],.005)
""",(0,0,1.498))
    bpy.context.object.location.x+=.35*rogue
    make(name+'Lids',"""
for s in (-1,1):
    vertices=[]
    for i in range(29):
        t=i/14-1
        for j in range(8):
            z=176.2-j*(10.2-3.4*t*t)/7
            vertices.append(point(s*(32+15*t),z,4.+2.8*(1-t*t)*sin(pi*j/7)))
    mesh(skin,vertices,[(k,k+1,k+9,k+8) if s<0 else (k,k+8,k+9,k+1) for i in range(28) for j in range(7) for k in [8*i+j]])
    cord(hair,vertices[7::8],.00055)
""",(0,0,1.6742))
    bpy.context.object.location.x+=.35*rogue
    bpy.context.object.hide_render=True
bpy.ops.wm.save_as_mainfile(filepath=str(folder/'VillagePerformers.blend'),compress=True)
