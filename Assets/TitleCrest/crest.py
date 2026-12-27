"""Blender 5.3 -b -t 8 -P crest.py [-- draft]. Metre scale, Z up."""
import bpy as b, random, os, sys
from math import *
from mathutils import Vector
b.ops.wm.read_factory_settings(use_empty=True)
R=random.Random(56)
draft='draft' in sys.argv
root=os.path.dirname(os.path.realpath(__file__))
scene=b.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=6 if draft else 24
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
scene.world.color=(.082,.073,.061)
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

gold=mat('Worn gold',(.65,.394,.157),10,.88)
bronze=mat('Old bronze',(.162,.079,.029),14,.77)
steel=mat('Blackened iron',(.041,.04,.038),9,.84)
pale=mat('Electrum',(.72,.546,.334),14,.79)
vellum=mat('Vellum',(.354,.186,.071),5,.03)
night=mat('Obsidian',(.008,.006,.007),7,.48)
def path(m,points,z,r,close=False):
    cord(m,[(x,y,z) for x,y in points],r,close)
def plate(m,p,z,h=.04,bevel=.011):
    n=len(p)
    if sum(p[i-1][0]*p[i][1]-p[i-1][1]*p[i][0] for i in range(n))<0:p=p[::-1]
    f=[tuple(range(n-1,-1,-1)),tuple(range(n,n*2))]+[(j,(j+1)%n,(j+1)%n+n,j+n) for j in range(n)]
    mesh(m,[(x,y,k) for k in (z-h,z) for x,y in p],f,False,bevel)
def circ(x,y,r,n=88):
    return [(x+r*cos(tau*i/n),y+r*sin(tau*i/n)) for i in range(n)]
def pin(x,y,z,r=.04):
    p=circ(x,y,r,8)
    mesh(gold,[(a,b,z) for a,b in p]+[(x,y,z+r*.72)],[(i,(i+1)%8,8) for i in range(8)],False)
def bez(a,b,c,d):
    return [tuple(A*(1-t)**3+3*B*t*(1-t)**2+3*C*t*t*(1-t)+D*t**3 for A,B,C,D in zip(a,b,c,d)) for t in [i/36 for i in range(37)]]
def polar(a,p):
    return [(x*cos(a)-y*sin(a),x*sin(a)+y*cos(a)) for x,y in p]
# Two mirrored manuscript clasps
for side in [-1,1]:
    def flip(p): return [(x*side,y) for x,y in p]
    p=[(.6,.417),(1.14,.383),(1.64,.216),(4.42,.093),(5.754,0)]
    p=p+[(x,-y) for x,y in p[:-1][::-1]]
    plate(steel,flip(p),0,.09)
    path(gold,flip(p),.004,.022,True)
    p=[(.63,.322),(1.086,.31),(1.61,.164),(4.42,.056),(5.36,0)]
    plate(vellum,flip(p+[(x,-y) for x,y in p[:-1][::-1]]),.016,.02,.002)
    for sign in [-1,1]:
        def quad(p):return [(side*x,sign*y) for x,y in p]
        spine=bez((.28,1.072),(1.14,.516),(1.84,.205),(4.22,.171))
        path(bronze,quad(spine),.04,.033)
        path(pale,quad(spine),.076,.009)
        path(gold,quad(bez((.831,.78),(1.4,.452),(2.22,.305),(3.315,.262))),.038,.012)
        for x,y,w,h in [(.66,.43,1.18,.558),(1.1,.271,1.48,.392),(1.59,.223,1.96,.19),(2.44,.165,1.87,.107)]:
            leaf=bez((x,y),(x+.17,y+h*.64),(x+w*.52,y+h*.90),(x+w,y+h))
            belly=bez((x+w,y+h),(x+w*.44,y+h*.69),(x+w*.52,y-.115),(x,y))
            plate(steel,quad(leaf+belly[1:-1]),.012,.026,.004)
            path(gold,quad(leaf+belly[1:-1]),.024,.016,True)
            path(bronze,quad(bez((x,y),(x+w*.4,y+h*.83),(x+w*.61,y+h*.47),(x+w*.894,y+h*.914))),.026,.019)
            scroll=[(x+h*.575+h*(.45-.025*t)*cos(t),y+h*.394+h*(.34-.021*t)*sin(t)) for t in [i*.092 for i in range(97)]]
            path(pale,quad(scroll),.055,.011)
        for i in range(5):
            x=1.175+i*.318
            p=bez((x,0),(x+.093,.026),(x+.079,.102),(x+.163,.146-i*.009))
            path(bronze,quad(p+[(2*x+.324-u,v) for u,v in p[::-1]]),.038,.016)
        path(bronze,quad([(2.8,0),(3.1,.076),(4.39,0)]),.024,.012)
    for i in range(11):
        x=1.17+.32*i
        pin(side*x,0,.05,.043-i*.0017)
    for x,w,h in [(4.54,.3,.12),(5.31,.435,.108)]:
        p=flip([(x-w,0),(x,h),(x+w,0),(x,-h)])
        plate(steel,p,.085)
        path(gold,p,.092,.018,True)
        pin(x*side,0,.096,.079)
# Openwork rose window with embossed iron and gold rays
plate(steel,circ(0,0,.91),.108,.106)
plate(vellum,circ(0,0,.79),.125)
for r,w,m in [(1.09,.013,gold),(1.035,.029,bronze),(.898,.039,gold),(.795,.017,pale),(.704,.026,bronze)]:
    path(m,circ(0,0,r,144),.129,w,True)
for i in range(16):
    a=tau*i/16
    h=1.594 if i%8==4 else 1.29 if i%2==0 else 1.085
    p=polar(a,[(.675,0),(.906,.146),(1.016,.075),(h,0),(1.016,-.075),(.906,-.146)])
    plate(steel,p,.153)
    path(gold,p,.163,.018,True)
    p=polar(a,[(.78,0),(.909,.062),(h-.055,0),(.908,-.062)])
    mesh(pale,[(x,y,.165) for x,y in p]+[(.925*cos(a),.925*sin(a),.236)],[(4,(j+1)%4,j) for j in range(4)],False)
    pin(.791*cos(a+pi/16),.791*sin(a+pi/16),.156,.036)
    for s in (-1,1):
        path(gold,polar(a,bez((.416,0),(.592,s*.203),(.682,s*.106),(.794,0))),.185,.017)
    path(bronze,polar(a,[(.468,0),(.649,0)]),.173,.019)
plate(night,circ(0,0,.48),.21,.085)
for r,m,w in [(.489,bronze,.036),(.452,pale,.018),(.413,gold,.009)]:
    path(m,circ(0,0,r),.234,w,True)
for i in range(40):
    a=i*tau/40
    pin(.363*cos(a),.363*sin(a),.211,.012)
# Broken ring of burnished leaf inside dark central seal
for i in range(46):
    a=i*tau/46
    p=polar(a,[(.208,0),(.239,.017),(.265+.063*R.random(),.006),(.223,-.013)])
    plate(gold,p,.234,.021,.003)
path(pale,circ(0,0,.215),.244,.017,True)
def light(pos,col,power,size):
    l=b.data.lights.new('Softbox','AREA')
    l.energy=power
    l.color=col
    l.shape='DISK'
    l.size=size
    o=obj('Softbox',l)
    o.location=pos
    o.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
light((-3.5,4.1,4.6),(1,.83,.65),505,4)
light((4.6,2.9,2.4),(.75,.82,1),417,2)
light((.7,-3.2,1.21),(1,.48,.17),148,2.5)
c=b.data.cameras.new('Camera')
scene.camera=obj('Camera',c)
scene.camera.location=(0,0,15)
c.type='ORTHO'
c.ortho_scale=12
scene.render.resolution_x=1200
scene.render.resolution_y=350
scene.render.resolution_percentage=100
scene.render.film_transparent=True
scene.render.image_settings.color_mode='RGBA'
scene.render.filepath=os.path.join(root,'draft.png' if draft else 'T_TitleCrest.png')
if not draft:b.ops.wm.save_as_mainfile(filepath=os.path.join(root,'TitleCrest.blend'),compress=True)
b.ops.render.render(write_still=True)
