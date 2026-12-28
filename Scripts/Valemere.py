"""Build modular hand-laid Valemere studies with Blender 5.3 in background mode.
Metres, bottom pivots, local -X front. Export positions and placements in Unreal axes.
UV0 carries the pigment swatch and value. UV1 is a tiling projection in metres.
"""
import bpy, json, math, random, sys
from pathlib import Path
from math import sin,cos,pi,radians,exp,hypot
from mathutils import Vector as V
out=Path(__file__).resolve().parents[1]/'Assets'/'Valemere'
out.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=1
bpy.context.preferences.filepaths.save_version=0
seed=734
random.seed(seed)
rand=random.uniform
pick=random.choice
tau=pi*2
X=V((1,0,0));Y=V((0,1,0));Z=V((0,0,1))
palette={'earth':'554936','road':'887054','grass':'60603a','stone':'887f70','slate':'434443','tile':'49403a',
    'beam':'533b2b','oak':'846043','plaster':'928268','black':'241e1d','bark':'493627','moss':'596335','leaf':'5d682e',
    'needle':'303b2e','pine':'454d35','straw':'a18b51','iron':'393636','lit':'ff9334','ash':'847864','cobble':'918978',
    'brass':'a97a42','wine':'6c3224','lichen':'86915c','mud':'40372b','cut':'bc9c6e','glaze':'53554d'}
swatches=list(palette)
def rgb(h):
    return tuple(int(h[i:i+2],16)/255 for i in (0,2,4))
materials=[]
for k,h in palette.items():
    mat=bpy.data.materials.new(k);mat.diffuse_color=tuple(a**2.2 for a in rgb(h))+(1,);materials.append(mat)
verts=[];faces=[];inks=[];parts={};sites=[];lights=[];walls=[]
def poly(vs,col,shade=None):
    i=len(verts)
    verts.extend(vs)
    faces.append(tuple(range(i,i+len(vs))))
    inks.append((swatches.index(col),shade if shade!=None else rand(.75,1.2)))
def save(key,smooth=False):
    name='SM_'+key
    m=bpy.data.meshes.new(name)
    m.from_pydata([(x,-y,z) for x,y,z in verts],[],[f[::-1] for f in faces])
    m.update()
    for mat in materials:m.materials.append(mat)
    payload=m.uv_layers.new(name='Paint')
    projected=m.uv_layers.new(name='Surface')
    uv=[];tex=[]
    for face,(ix,value) in zip(m.polygons,inks):
        face.material_index=ix
        face.use_smooth=smooth
        n=face.normal
        u=(V((0,1,0)) if abs(n.z)>.8 else Z).cross(n).normalized()
        v=n.cross(u)
        for j,vid in enumerate(face.vertices):
            p=m.vertices[vid].co
            a=p.dot(u);b=p.dot(v)
            uv.extend((ix+.45+.08*cos(j*tau/len(face.vertices)),.5*value+.035*sin(j*tau/len(face.vertices))))
            tex.extend((a,b))
    payload.data.foreach_set("uv",uv)
    projected.data.foreach_set("uv",tex)
    o=bpy.data.objects.new(name,m)
    scene.collection.objects.link(o)
    bpy.context.view_layer.objects.active=o
    o.select_set(True)
    bpy.ops.object.material_slot_remove_unused()
    bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',use_triangles=True)
    m.calc_loop_triangles()
    parts[key]=dict(tris=len(m.loop_triangles),size=list(o.dimensions))
    print('VALE',key,parts[key],flush=True)
    o.select_set(False)
    verts.clear();faces.clear();inks.clear()
def block(p,size,col,yaw=0,basis=None):
    a,b,c=size
    if basis is None:basis=(V((cos(yaw),sin(yaw),0)),V((-sin(yaw),cos(yaw),0)),Z)
    i,j,k=[v*s*.5 for v,s in zip(basis,(a,b,c))]
    p=V(p)
    ring=[p-i-j,p+i-j,p+i+j,p-i+j]
    shade=rand(.78,1.16)
    poly([v+k for v in ring],col,shade*1.08)
    poly([v-k for v in reversed(ring)],col,shade*.72)
    for e,f in zip(ring,ring[1:]+ring[:1]):poly([e-k,f-k,f+k,e+k],col,shade)
def axes(a,b):
    v=V(b)-V(a);k=v.normalized()
    i=(Z if abs(k.z)<.91 else X).cross(k).normalized()
    return i,k.cross(i),k,v.length
def beam(a,b,r,col='beam',w=0):
    i,j,k,L=axes(a,b)
    block((V(a)+V(b))*.5,(r,w or r,L+.025),col,basis=(i,j,k))
def tube(a,b,r,s,col,n=7):
    i,j,k,L=axes(a,b)
    ring=[i*cos(t*tau/n)+j*sin(t*tau/n) for t in range(n)]
    for u,v in zip(ring,ring[1:]+ring[:1]):
        poly([V(a)+u*r,V(a)+v*r,V(b)+v*s,V(b)+u*s],col)
    poly([V(b)+v*s for v in ring],col)
def lump(p,rx,ry,h,col='stone',steps=7,ang=0):
    p=V(p)
    vec=[]
    for i in range(steps):
        a=tau*(i+rand(-.16,.16))/steps
        x=rx*cos(a)*rand(.86,1.12);y=ry*sin(a)*rand(.9,1.1)
        vec.append(V((x*cos(ang)-y*sin(ang),x*sin(ang)+y*cos(ang),0)))
    shade=rand(.7,1.17)
    a=[p+v-Z*h*.78 for v in vec];b=[p+v*rand(.76,.96)+Z*h*rand(.42,.73) for v in vec]
    c=[p+v*.68+Z*h*rand(.89,1.05) for v in vec]
    for lo,hi in [(a,b),(b,c)]:
        for i in range(steps):poly([lo[i-1],lo[i],hi[i],hi[i-1]],col,shade*rand(.71,1))
    poly(c,col,shade*1.09)
# End of reusable mesh helpers
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ValeTerrain import centre, spur, dist, sat, land, buildings, pads, ground, rot, on_fold
def site(key,x,y,yaw=0,scale=1,z=None,fade=True):
    sites.append((key,x,y,ground(x,y) if z is None else z,yaw,scale,fade))
def solid(x,y,z,w,d,h,ang=0):walls.append((x,y,z,w,d,h,ang))
def lamp(x,y,z):lights.append((x,y,z))

# Continuous sculpt, densely sampled under the sinuous road. Shared vertices for smooth lighting.
width=304;depth=260
for j in range(depth+1):
    for i in range(width+1):
        x=(i-width/2)*.5;y=(j-depth/2)*.5
        # Raised distant collar keeps sky gaps outside the maximum zoom footprint.
        rim=max(0,abs(x)-41,abs(y)-29)
        verts.append((x,y,ground(x,y)+rim*.28*(1+.28*sin(x*.46+y*.29))))
for j in range(depth):
    for i in range(width):
        s=j*(width+1)+i
        faces.append((s,s+1,s+width+2,s+width+1));inks.append((0,1))
save('Fold',True)
site('Fold',0,0,z=0,fade=False)
# Broken, differently worn stones in staggered courses and dirt shoulders.
for side in (False,True):
    t=-5 if side else -38
    while t<(27 if side else 31):
        x,y=(spur(t),t) if side else (t,centre(t))
        a=math.atan2(1,.512*cos(.33*t)) if side else math.atan2(.936*cos(.26*t)+.13,1)
        for n in range(-4,5):
            w=n*.32+rand(-.127,.127)
            xx=x-sin(a)*w+rand(-.035,.035);yy=y+cos(a)*w+rand(-.035,.035)
            if side and (abs(yy-centre(xx))<1.6 or abs(w)>1.05):continue
            if rand(0,1)<(.05+abs(w)**3*.29+.57*sat((abs(t)-11)/8)):continue
            z=ground(xx,yy)
            lump((xx,yy,z-.045),rand(.16,.282),rand(.16,.236),rand(.068,.104),pick(['stone','cobble','cobble','ash']),6,a)
        t+=.34*(sin(a) if side else cos(a))
for _ in range(1650):
    x=rand(-36,34);y=centre(x)+rand(-2.4,2.4)
    r=rand(.026,.105)
    lump((x,y,ground(x,y)),r,r*.75,r*.46,pick(['ash','stone','earth']),5)
# Put the paving back into the soil. Off-road leaf drifts follow the actual
# triangulated Fold surface, including where the shoulders fall away.
state=random.getstate()
random.seed(2739)
for key,x,y,yaw in buildings:
    front=3.15 if key=='Hall' else 2.36
    for row in range(4):
        for col in range(-2,3):
            a,b=rot(x,y,yaw,-front-1.23-row*.29,.34*col+rand(-.05,.05))
            if dist(a,b)>.98:
                lump((a,b,on_fold(a,b)-.062),rand(.16,.24),rand(.14,.22),.103,'ash',6,radians(yaw))
for _ in range(153):
    x=rand(-24,30)
    y=centre(x)+pick((-1,1))*rand(1.32,3.78)
    for _ in range(24):
        px=x+rand(-.72,.72);py=y+rand(-.47,.47)
        p=V((px,py,on_fold(px,py)+.019))
        t=rand(0,tau); d=V((cos(t),sin(t),0))*rand(.048,.112)
        w=Z.cross(d)*rand(.28,.5)
        poly([p-d,p-w+Z*.009,p+d,p+w+Z*.013],pick(['earth','oak','grass','mud','moss','bark']))
random.setstate(state)
save('Cartway')
site('Cartway',0,0,z=0,fade=False)
# Mortised timber frames, stone skirts, overlapping courses, amber leaded windows.
def lantern(x,y,z):
    block((x,y,z),(.2,.2,.33),'lit')
    for h in (-.2,.19):block((x,y,z+h),(.29,.29,.07),'iron')
    tube((x,y,z+.21),(x,y,z+.42),.21,.025,'iron',4)
    for a in (-.1,.1):
        for b in (-.1,.1):block((x+a,y+b,z),(.022,.022,.36),'iron')
def window(p,right,num=4):
    p=V(p);up=Z
    normal=right.cross(up)
    def plank(a,b,w,h,t,c):block(p+a*right+b*up+normal*t,(w,.07,h),c,basis=(right,-normal,Z))
    plank(0,0,1.13,1.41,.015,'black')
    plank(0,0,.87,1.09,.061,'lit')
    for i in range(4):plank(-.45+i*.3,0,.052,1.16,.114,'beam')
    for j in range(3):plank(0,-.54+j*.54,.98,.063,.12,'beam')
    plank(0,-.7,1.35,.12,.16,'oak')
    for s in (-1,1):
        plank(.74*s,0,.35,1.25,.052,'oak')
        for h in (-.38,.38):plank(.74*s,h,.42,.09,.1,'beam')
def creeper(origin,along,outward,length,drop):
    # Sparse pointed leaves hang from tapered stems at wall junctions.
    for k in range(12):
        root=V(origin)+along*rand(0,length)
        old=root
        for j in range(random.randint(3,9)):
            at=old-Z*drop*.11+along*rand(-.071,.071)
            tube(old,at,.014,.009,'bark',4)
            for s in (-1,1):
                v=(along*s-Z*.8+outward*rand(.22,.84))*rand(.055,.134)
                w=outward.cross(v)*.44
                poly([at,at+v*.44+w,at+v,at+v*.44-w],pick(['pine','moss','grass','needle']))
            old=at

def joinery(d,w,e,rise,big):
    # The storage houses have low wood racks. The taller halls have a
    # projecting shuttered loft in the visible pitch of the roof.
    for s in (-1,1):
        x=d*s
        for j in range(11):
            a=(j-5)*w/5.7
            h=(w-abs(a))*1.19-.15
            if abs(a)>.68 and h>.2:block((x+s*.058,a,e+h*.5),(.081,.079,h),'oak')
        for j in range(7):
            block((x+.09*s,w*(j-3)*.291,e-.23),(.34,.108,.203),'oak')
        z=e+rise
        tube((s*(d+.45),0,z+.24),(s*(d+.45),0,z+.84),.089,.028,'iron',5)
        block((s*(d+.45),0,z+.58),(.17,.17,.12),'brass')
    # Worn overlapping ridge caps, with a slight dip along the tie.
    for j in range(17):
        x=(j-8)*(d+.44)/8.5
        block((x,0,e+rise+.445+.049*(x/d)**2),((d+.46)/8.5-.012,.315,.108),pick(['slate','slate','tile']))
    for a in (-1,1):
        for i in range(7):
            x=-d-1.24+.17*i
            beam((x,0,2.84+i*.034),(x,1.12*a,2.61+i*.014),.185,'slate',.08)
        beam((-d-1.3,0,2.84),(-d-1.3,1.14*a,2.58),.089,'oak')
    for i in range(12):
        y=.31+.106*cos(i*tau/12); z=1.17+.106*sin(i*tau/12)
        tube((-d-.333,y,z),(-d-.333,.31+.106*cos((i+1)*tau/12),1.17+.106*sin((i+1)*tau/12)),.022,.022,'brass',5)
    if big:
        # Dormer on the +Y slope. Plank faces are recessed behind oak trim.
        xc=-.72;yf=w-.01;z=e+.41
        block((xc,yf-.5,z+.43),(1.47,1.04,1.14),'beam')
        poly([(xc-.76,yf,z+.94),(xc+.76,yf,z+.94),(xc,yf,z+1.97)],'oak')
        block((xc,yf+.055,z+.59),(.89,.08,.76),'lit')
        for i in range(4):block((xc+(i-1.5)*.285,yf+.11,z+.59),(.057,.069,.88),'beam')
        for h in (.14,.59,1.02):block((xc,yf+.12,z+h),(1.58,.17,.084),'oak')
        for s in (-1,1):
            for i in range(9):
                y=yf+.19-i*.226
                beam((xc,y,z+2.04),(xc+s*.93,y,z+.79),.238,pick(['tile','slate','slate']),.085)
            beam((xc,yf+.34,z+2.08),(xc+s*.96,yf+.34,z+.76),.124,'oak')
            beam((xc+s*.61,yf+.06,z-.08),(xc+s*.61,yf+.06,z+1.19),.13)
        creeper((-d-.17,w-.19,e),-Y,-X,.92,2.12)
    else:
        # Split firewood under the side eaves, with the cut ends facing out.
        for i in range(6):
            for j in range(8-i):
                x=d*.49+(j-(7-i)*.5)*.184
                p=V((x,-w-.039,.148+i*.159))
                tube(p,p-Y*rand(.32,.47),.094,.085,'bark',7)
                end=verts[-1].y-.003
                tube((x,end,.148+i*.159),(x,end-.009,.148+i*.159),.069,.064,'oak',7)
        creeper((d+.175,-w+.14,e-.08),Y,X,1.24,1.8)
    creeper((-d-.19,-w+.15,e-.13),Y,-X,.63,1.56)
def cottage(big):
    d=3.15 if big else 2.36;w=2.56 if big else 2.06
    e=3.52 if big else 2.77
    rise=w*1.19
    block((0,0,-.09),(d*2-.03,w*2-.03,1.51),'stone')
    block((0,0,(e+.52)/2),(d*2,w*2,e-.52),'plaster')
    for s in (-1,1):
        x=s*d
        for row in range(4):
            for i in range(9):
                y=w*(i-4)/4.5
                block((x,y,row*.235-.125),(.175,2*w/9-.022,.221),'stone',rand(-.04,.04))
        for i in range(12):
            block((d*(i-5.5)/6,w*s,.32),(d/6-.024,.17,.59),'stone')
        for h in (.73,e-.06):
            block((x,0,h),(.22,2*w+.23,.22),'beam')
            block((0,w*s,h),(2*d+.24,.21,.23),'beam')
        for j in range(5):
            y=w*(j-2)*.5
            top=e+(w-abs(y))*1.19
            block((x,y,(top+.35)/2),(.2,.165,top-.35),'beam')
        for j in range(5):
            a=d*(j-2)*.5
            block((a,w*s,e*.57),(.19,.21,e*.91),'beam')
            if j<4:beam((a,w*s,e-.8),(a+.64,w*s,e),.115)
        poly([(x,-w,e-.04),(x,w,e-.04),(x,0,e+rise)],'plaster')
        for sign in (-1,1):
            beam((x,sign*w,e),(x,0,e+rise),.23)
            beam((x,sign*w,e),(x,sign*.18,e+.6),.125,'oak')
        window((x*1.0,0,e+.89),Y*s)
        window((-.25*d,w*s,1.72),X*-s)
        for i in range(3):
            y=pick([-1,1])*rand(.1,w-.25)
            block((x,y,rand(.95,e-.52)),(.055,.31,.17),'ash')
    # Cross-braced front and recessed door
    front=-d
    block((front-.104,0,1.34),(.18,1.43,2.45),'black')
    for i in range(7):block((front-.21,(i-3)*.166,1.33),(.08,.153,2.15),'oak')
    for h in (.56,2.04):block((front-.28,0,h),(.065,1.12,.108),'iron')
    for side in (-1,1):
        block((front-.245,.71*side,1.38),(.24,.2,2.55),'beam')
        beam((front-.11,.77*side,1.05),(front-.11,(w-.12)*side,e-.34),.16,'beam')
        beam((front-.32,side*.74,2.01),(front-1.02,side*.74,2.45),.12,'oak')
    block((front-.61,0,2.56),(1.24,2.23,.16),'beam')
    block((front-.27,0,2.42),(.23,1.5,.14),'cut')
    lantern(front-.48,-1,1.88)
    for j in range(3):block((front-.27-j*.32,0,.04-.07*j),(.44,1.78+j*.08,.46),'stone')
    for side in (-1,1):
        # The roof sags slightly between the tie beams. Each shingle is a separate solid.
        y=side*(w+.48);top=e+rise+.15
        length=hypot(y,rise+.51)
        fall=V((0,y,-rise-.51)).normalized()
        normal=V((0,-fall.z*side,abs(fall.y)))
        basis=(X*side,fall,normal)
        mid=V((0,0,top))+fall*(length/2)
        block(mid,(2*d+.86,length,.13),'black',basis=basis)
        for row in range(int(length/.285)+1):
            count=int((2*d+.8)/.38)
            for col in range(count):
                xx=(col-(count-1)*.5+.27*(row%2-.5))*(2*d+.8)/count
                pt=V((xx,0,top))+fall*(row*.285+.136+rand(-.024,.024))
                pt+=normal*(.105+.048*(xx/d)**2+rand(0,.028))
                block(pt,((2*d+.8)/count-.009,.365,.064),pick(['slate','slate','glaze','slate','tile'] if big else ['tile','glaze','tile','slate']),basis=basis)
        for i in (-1,1):
            p=V((i*(d+.46),0,top))
            beam(p+normal*.09,p+fall*length+normal*.09,.18,'beam')
        for j in range(9):
            x=(j-4)*d/4
            beam((x,y,e-.41),(x,y*.76,e+.23),.13,'beam')
    beam((-d-.55,0,e+rise+.33),(d+.55,0,e+rise+.33),.23,'oak')
    cx=d*.56;cy=w*.45
    for h in range(11):
        block((cx,cy,e+rise-1.53+h*.265),(.74,.72,.253),'stone',rand(-.04,.04))
    block((cx,cy,e+rise+1.28),(.93,.91,.22),'ash')
    block((cx,cy,e+rise+1.41),(.49,.52,.07),'black')
    state=random.getstate()
    random.seed(801+int(big))
    joinery(d,w,e,rise,big)
    random.setstate(state)
    save('Hall' if big else 'Byre')
cottage(True);cottage(False)
for key,x,y,ang in buildings:
    d,w=(3.15,2.56) if key=='Hall' else (2.36,2.06)
    z=ground(x,y)
    site(key,x,y,ang)
    solid(x,y,z+2.4,2*d+.32,2*w+.29,6.2,ang)
    lamp(*rot(x,y,ang,-d-1.06,-1),z+1.95)
    lamp(*rot(x,y,ang,-.25*d,-w-.38),z+1.9)
# Fan of voussoirs and a recessed oak crypt door. Masonry disappears into the hillside.
def arch(x,width,spring,col):
    for row in range(6):
        for s in (-1,1):
            block((x,s*(width+.22),spring*(row+.5)/6),(.63,.46,spring/6-.018),col)
    for i in range(15):
        t=(i+.5)*pi/15
        u=V((0,cos(t),sin(t)))
        block(V((x,0,spring))+u*(width+.225),(.68,.445 if i!=7 else .62,(width+.22)*pi/15-.014),col,basis=(X,u,X.cross(u)))
def ruin(crypt):
    for sign in (-1,1):
        for j in range(6):
            h=12-j+(1 if crypt else -2)+random.randint(-2,1)
            for row in range(max(1,h)):
                y=sign*(1.81+j*.6+.12*(row%2))
                block((.25+abs(y)*.12,y,row*.335-.25),(.96,.586,.318),pick(['stone','ash','stone']),rand(-.045,.045))
                if row==h-1:lump((.56,y,row*.335-.062),.55,.36,.13,'moss')
        for i in (1.86,3.62):
            x,y=-.39,sign*i
            h=(4.64 if i<2 else 3.34) if crypt else rand(1.6,3.3)
            block((x,y,h/2-.12),(.82,.85,h+.5),'stone')
            for top in (.2,h*.73,h):
                block((x,y,top),(.99,.99,.22),'ash')
            if crypt:
                tube((x,y,h+.11),(x,y,h+1.26),.55,.04,'slate',4)
                lantern(x-.57,y,1.85)
            for j in range(7):lump((x+rand(-.58,.55),y+rand(-.49,.45),.13),.41,.29,.32,'stone')
    arch(-.31,1.16,2.4,'stone')
    if crypt:
        block((.43,0,1.95),(1,4.2,4.1),'black')
        for i in range(-6,7):
            h=2.42+math.sqrt(1.22**2-(i*.172)**2)
            block((-.135,i*.172,h*.5),(.16,.161,h),'beam')
        for z in (.73,1.78,2.5):block((-.26,0,z),(.14,2.29,.115),'iron')
        for i in range(4):
            block((-1.72+i*.42,0,-.18+i*.105),(.48,2.9,.34),'stone')
        for j in range(-1,2):
            beam((-.61,j*.12,3.78),(-.61,j*.12,4.9-abs(j)*.42),.135,'ash')
        for s in (-1,1):
            beam((0,s*2.1,3.41),(0,0,4.68),.43,'slate')
    state=random.getstate()
    for s in (-1,1):
        creeper((-.916,1.42*s,4.57 if crypt else 1.55),Y*s,-X,.75,1.57)
        if crypt:
            for h in (.78,1.84,2.59):
                for i in range(4):
                    t=i*.16
                    beam((-.357,s*(1.07-t),h),(-.357,s*(.89-t),h+.18),.042,'iron')
            beam((-.42,.023*s,.25),(-.42,.023*s,3.61),.053,'iron')
            for j in range(9):
                t=(j-4)*.24
                a=V((-.851,1.86*s+t*.32,2.86+.36*abs(t)))
                beam(a,a+Z*.79,.066,'slate')
    random.setstate(state)
    save('Crypt' if crypt else 'Ruin')
ruin(True);ruin(False)
for key,x,y,a in [('Crypt',31,centre(31),13),('Ruin',18,centre(18),3)]:
    z=ground(x,y)
    site(key,x,y,a)
    for s in (-1,1):
        solid(*rot(x,y,a,.2,3.14*s),z+2,1.87,4.04,5,a)
        if key=='Crypt':lamp(*rot(x,y,a,-1.51,s*1.81),z+1.96)
    if key=='Crypt':solid(x,y,z+1.75,.77,2.7,4.2,a)
# Woodland kit. Branches are tapered in local axes and root flares meet the ground.
for variant in range(2):
    tube((0,0,-.38),(0,0,1.18),.59,.43,'bark',9)
    def branch(p,d,r,n):
        v=V(d)
        a=p+v*.48+V((rand(-.23,.23),rand(-.22,.22),.13))
        b=p+v
        tube(p,a,r,r*.74,'bark',7 if n>1 else 4)
        tube(a,b,r*.79,r*.57,'bark',7 if n>1 else 4)
        if n:
            for k in range(3 if n>1 else 2):
                t=rand(0,tau)
                length=v.length*rand(.42,.77)
                branch(b if k else a,(v.normalized()+V((1.33*cos(t),1.33*sin(t),rand(-.42,1.21)))).normalized()*length,r*.54,n-1)
    for i in range(8):
        a=i*.78
        b=V((cos(a),sin(a),0))
        tube(V((0,0,.86)),b*.91,.27,.18,'bark')
        tube(b*.88,b*1.88-Z*.24,.19,.029,'bark')
    branch(V((0,0,-.48)),V((rand(-.73,.76),rand(-.58,.91),3.35)),.49,4)
    for i in range(4):
        t=i*pi/2
        branch(V((0,0,.62)),V((2.42*cos(t),2.42*sin(t),1.79)),.18,2)
    save('Thorn'+str(variant))
tube((0,0,-.33),(.18,0,8.55),.32,.032,'bark',9)
frond=random.Random(9461)
for j in range(12):
    for i in range(8):
        z=1.66+j*.58+rand(-.16,.16)
        t=i*.785+j*1.45+rand(-.2,.22)
        p=V((z*.019,0,z));d=V((cos(t),sin(t),0))
        length=(8.96-z)*.31*rand(.72,1.23)
        end=p+d*length-Z*length*.17
        tube(p,end,.041,.008,'bark',4)
        for k in range(5):
            at=p.lerp(end,(k+1)/6)
            for s in (-1,1):
                tip=at+(d*.47+Z.cross(d)*s*.24-Z*rand(.18,.51))*length*(1-k*.13)
                col=pick(['needle','needle','pine'])
                # Split needle sprays into fine drooping fans, with ragged silhouettes.
                for q in range(5):
                    base=at.lerp(tip,q*.16)
                    reach=(tip-at)*(.43+frond.uniform(-.08,.05))
                    end=base+reach+d*frond.uniform(-.22,.22)-Z*frond.uniform(.025,.19)
                    poly([base-d*.084,end,base+d*.092],col,frond.uniform(.72,1.17))
save('Fir')
for i in range(13):
    t=rand(0,tau)
    tip=V((cos(t)*.54,sin(t)*.54,rand(.4,1.21)))
    tube((0,0,-.12),tip,.029,.011,'beam',4)
    for j in range(12):
        v=tip*rand(.36,1.02);t+=2.41
        d=V((cos(t),sin(t),rand(-.17,.92)))*rand(.105,.21)
        q=Z.cross(d)*.27
        poly([v,v+d*.47+q,v+d,v+d*.49-q],pick(['leaf','pine','moss','lichen']))
save('Bramble')
for i in range(56):
    p=V((rand(-.5,.5),rand(-.5,.5),-.095))
    t=rand(0,tau);q=V((.016*cos(t),.016*sin(t),0))
    poly([p-q,p+q,p+Z*rand(.18,.5)+V((rand(-.15,.13),rand(-.14,.14),0))],pick(['straw','grass','moss']))
save('Sedge')
# Keep placement stable across revisions to rock geometry.
for _ in range(819):random.random()
layout_rng=random.getstate()
random.seed(312)
# Broken beds of slate. Irregular fracture planes share an inclination.
for j in range(13):
    x,y=rand(-1.27,1.2),rand(-.65,.64)
    r=rand(.38,.86)
    h=rand(.32,1.23)*(1-.26*abs(x))
    n=8
    ring=[]
    for i in range(n):
        a=tau*(i+rand(-.27,.27))/n
        ring.append(V((r*cos(a)*rand(.74,1.25),r*sin(a)*rand(.5,.95),0)))
    tint=pick(['ash','stone','stone','slate'])
    layers=[]
    for dz,w in [(-.76,1.31),(.38,1.02),(.44,.94),(.49,1.03),(.81,.94),(1,.63)]:
        layer=[]
        for v in ring:
            p=v*w+V((x+.22*dz,y,h*dz))
            p.z+=.34*v.x+.11*v.y+rand(-.043,.043)
            layer.append(p)
        if layers:
            lo=layers[-1]
            for i in range(n):
                poly([lo[i-1],lo[i],layer[i],layer[i-1]],tint,rand(.65,.95) if dz!=.44 else .41)
        layers.append(layer)
    peak=V((x+.23,y,h+.08))
    for i in range(n):
        poly([layer[i-1],layer[i],peak],pick([tint,tint,tint,tint,'moss']),rand(.72,1.14))
random.setstate(layout_rng)
save('Crag')
for x in (-1.47,0,1.46):
    block((x,0,.49),(.14,.15,1.72),'beam',rand(-.12,.12))
for z in (.43,.95):beam((-1.54,.04,z),(1.57,.04,z+.13),.115,'oak')
beam((-1.44,.08,.28),(-.04,.08,.99),.084)
save('Hurdle')
block((0,0,1.24),(.17,.18,3.07),'beam')
beam((-.67,0,2.58),(.32,0,2.58),.13,'oak')
beam((0,0,1.93),(-.54,0,2.59),.1,'oak')
tube((-.55,0,2.62),(-.55,0,2.14),.02,.02,'iron')
lantern(-.55,0,1.96)
state=random.getstate()
for z in (.12,.36,1.54,2.22,2.71):block((0,0,z),(.206,.214,.082),'iron')
tube((0,0,2.74),(0,0,3.12),.125,.008,'iron',5)
for i in range(8):
    t=i*pi/8
    tube((-.55+.23*cos(t),0,2.58+.24*sin(t)),(-.55+.23*cos(t+pi/8),0,2.58+.24*sin(t+pi/8)),.027,.024,'iron',5)
random.setstate(state)
save('Beacon')
for row in range(4):
    for i in range(12):
        t=tau*(i+.5*(row%2))/12
        block((.91*cos(t),.91*sin(t),.216*row),(.34,.452,.203),'stone',t)
for s in (-1,1):
    block((0,s*.92,1.35),(.21,.2,2.86),'beam')
    beam((s*.9,-1.26,2.21),(s*.9,1.26,2.21),.14)
    for j in range(9):beam((0,(j-4)*.29,3.1),(s*.97,(j-4)*.29,2.22),.275,'slate',.12)
beam((0,-1.36,3.17),(0,1.36,3.17),.16)
tube((0,-1.16,1.63),(0,1.15,1.63),.113,.113,'oak')
tube((0,0,1.64),(0,0,.04),.03,.03,'cut')
save('Well')
for i in range(3):
    y=i*.71
    tube((0,y,-.16),(0,y,.51),.285,.37,'oak',12)
    tube((0,y,.51),(0,y,1),.37,.291,'oak',12)
    for j in (.13,.73,.91):tube((0,y,j),(0,y,j+.067),.374-abs(.51-j)*.16,.374-abs(.51-j)*.16,'iron',12)
save('Casks')
for x,y,a in [(-4.9,1.16,71),(2.75,-1.66,156),(12.3,3.23,171),(20.6,1,27),(26.3,3.5,112),(-17,3.86,90),(-3.6,10.6,-60)]:
    site('Beacon',x,y,a)
    lamp(*rot(x,y,a,-.55,0),ground(x,y)+1.97)
    solid(x,y,ground(x,y)+1,.22,.22,3)
site('Well',1.6,-2.39,19)
solid(1.6,-2.39,ground(1.6,-2.39)+1,1.91,1.91,3)
for x,y,a in [(-9,1.35,18),(-2,3.5,104),(4,-7.45,-12),(5.6,7.46,15)]:
    site('Casks',x,y,a)
    solid(*rot(x,y,a,0,.7),ground(x,y)+.31,.67,2,.96,a)
for t in [-25,-22,-19,-15,-8,10,14,17,23,26]:
    s=pick([-1,1])
    y=centre(t)+s*rand(2.9,3.65)
    a=math.degrees(math.atan(.936*cos(.26*t)+.13))
    if min(hypot(t-x,y-b) for x,b,_ in pads)<4:continue
    if t==17:continue
    site('Hurdle',t,y,a)
    solid(t,y,ground(t,y)+.5,2.96,.15,1.42,a)
treepos=[]
def space(x,y,buf=0):
    if dist(x,y)<2.27+buf:return False
    if min(hypot(x-a,y-b) for a,b,_ in pads)<3.85+buf:return False
    if hypot(x-13,y-1)<5+buf or hypot(x-1,y)<4+buf:return False
    if abs(x-18)<3+buf and abs(y+4)<6+buf:return False
    if abs(x-31)<2+buf and abs(y-centre(31))<5+buf:return False
    return not any(hypot(x-a,y-b)<1.5+buf for a,b,c,d,e,f,g in walls if d<1)
for x,y in [(-7,1.2),(4.86,8),(-14,-4),(12,-6),(18,5),(23,-1.62),(28,11),(-7,12)]:
    if dist(x,y)>1.9:treepos.append((x,y))
for _ in range(830):
    x=rand(-40,40);y=rand(-29,30)
    if not space(x,y,.52) or min(hypot(x-a,y-b) for a,b in treepos)<rand(2.9,5.6):continue
    treepos.append((x,y))
for i,(x,y) in enumerate(treepos):
    k=pick(['Thorn0','Thorn1']) if i<8 or rand(0,1)<.28 else 'Fir'
    sc=rand(.63,1.28)
    # Keep the old random sequence so other trees, props and collision stay paired.
    if min(hypot(x-a,y-b) for a,b,_ in pads)<4.55+(1.4 if k=='Fir' else 2.75)*sc or (abs(x-18)<2.85 and abs(y-centre(18))<6.4):
        for _ in range(9):random.random()
        continue
    site(k,x,y,rand(0,360),sc)
    solid(x,y,ground(x,y)+1.53,.78*sc,.78*sc,4.1)
    for _ in range(2):
        a,b=x+rand(-1,1),y+rand(-1,1)
        site('Bramble',a,b,rand(0,360),rand(.51,1.22),fade=False)
for _ in range(140):
    x=rand(-39,41);y=rand(-27,25)
    if not space(x,y,1.05):continue
    s=rand(.59,1.59)
    a=rand(0,360)
    site('Crag',x,y,a,s)
    solid(x,y,ground(x,y)+.26,3*s,1.89*s,1.96*s,a)
for _ in range(1550):
    x=rand(-37,37);y=rand(-22,25)
    if dist(x,y)<rand(1.3,2.08):continue
    site('Sedge',x,y,rand(0,360),rand(.56,1.26),fade=False)
for i in range(3):
    x=34+i*1.1
    for y in (3,8,12.6):site('Crag',x,y,rand(0,360),2.42)
# A second belt of fir silhouettes beyond the walkable boundary.
for _ in range(360):
    x,y=rand(-55,55),rand(-42,42)
    if abs(x)<42 and abs(y)<30:continue
    site('Fir',x,y,rand(0,360),rand(.87,1.63),ground(x,y)-.35,False)
data={'sites':sites,'lights':lights,'walls':walls,'parts':parts,'palette':palette,'start':[-5,centre(-5),ground(-5,centre(-5))]}
(out/'Layout.json').write_text(json.dumps(data,indent=1))
# Library overview in Blender. Asset origins are restored individually for FBX export above.
for i,o in enumerate(list(scene.collection.objects)):
    if i<2:o.hide_set(True)
    else:o.location=((i-2)%5*12,(i-2)//5*13,0)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Valemere.blend'))
print('VALE PASS',len(parts),len(sites),len(walls),flush=True)
