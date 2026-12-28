"""Original fitted costumes for Eldermere. Run Blender -b -t 4 -P Scripts/People02.py.
Model in centimetres, Manny component space. Reflection at export matches legacy FBX import.
"""
import bpy, json, random, sys
from pathlib import Path
from math import sin, cos, pi, tau, sqrt, exp
from mathutils import Vector as V
root=Path(__file__).resolve().parents[1]
out=root/'Assets'/'People02'
out.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
rng=random.Random(402)
rand=rng.uniform
X,Y,Z=V((1,0,0)),V((0,1,0)),V((0,0,1))
palette=dict(dye='825a39',linen='c6b599',flax='918067',hide='643c26',russet='88482c',
    seam='ae8052',sole='332620',boot='493228',brass='c29958',iron='746e64',umber='342728',
    hose='4d4743',skin='bb8061',tan='9b6146',rose='a45c47',lip='744135',coal='281e1c',
    hair='492e23',oak='603a27',silver='928779',bone='dbceb2',slate='3d515c',
    blue='487184',moss='48543b',wine='762f26',ash='34383a',gold='ad793e',sage='727656')
keys=list(palette)
rgb={k:[(int(h[i:i+2],16)/255)**2.2 for i in (0,2,4)] for k,h in palette.items()}
manifest=dict(palette=rgb,parts={})
vs=[]; faces=[]; labels=[]
def face(ids,ink,shade):
    faces.append(tuple(ids));labels.append((keys.index(ink),shade))
def loft(rows,ink,shade=1,smooth=.06,tones=None):
    # Rings are counter-clockwise looking down the axis of the garment.
    n=len(rows[0]);a=len(vs)
    for row in rows:vs.extend(row)
    face(reversed(range(a,a+n)),ink,shade*.78)
    stripes=[rand(-smooth*1.5,smooth*1.5) for i in range(n)]
    for k in range(len(rows)-1):
        for i in range(n):
            s=a+i;t=a+(i+1)%n
            face((s,t,t+n,s+n),ink,shade*(1+stripes[i])*(tones[k] if tones else 1))
        a+=n
    face(range(a,a+n),ink,shade)
def axes(p,q):
    k=(V(q)-V(p)).normalized()
    i=(Z if abs(k.z)<.91 else X).cross(k).normalized()
    return i,k.cross(i),k
def pipe(points,r,ink,n=7,shade=1):
    pts=list(map(V,points));rows=[]
    for k,p in enumerate(pts):
        d=(pts[min(k+1,len(pts)-1)]-pts[max(k-1,0)]).normalized()
        if not rows:i,j,_=axes(p,p+d)
        j=d.cross(i).normalized();i=j.cross(d)
        size=r[k] if isinstance(r,list) else r
        rows.append([p+size*(i*cos(t*tau/n)+j*sin(t*tau/n)) for t in range(n)])
    loft(rows,ink,shade)
def ball(p,size,ink,n=12,h=7,shade=1,basis=(X,Y,Z)):
    i,j,k=[a*b for a,b in zip(basis,size)]
    p=V(p);rows=[]
    for a in range(h+1):
        u=(a/h-.5)*3.02
        rows.append([p+k*sin(u)+(i*cos(t*tau/n)+j*sin(t*tau/n))*cos(u) for t in range(n)])
    loft(rows,ink,shade,.03)
def garment(origin,profile,ink,n=32,fold=.0,shade=1,basis=(X,Y,Z),warp=None,tones=None):
    i,j,k=basis
    rows=[]
    for z,w,d,*offset in profile:
        x,y=(offset+[0,0])[:2];row=[]
        for a in range(n):
            t=tau*a/n
            f=fold*(sin(7*t+.055*z)+.53*sin(12*t-.09*z)+.38*sin(4*t+.03*z))
            p=V(origin)+i*(x+(w+f)*cos(t))+j*(y+(d+f)*sin(t))+k*z
            row.append(warp(p,t,z) if warp else p)
        rows.append(row)
    loft(rows,ink,shade,tones=tones)
def save(bone):
    name=f'SM_{role}_{bone}'
    m=bpy.data.meshes.new(name)
    m.from_pydata([(x*.01,-y*.01,z*.01) for x,y,z in vs],[],[f[::-1] for f in faces])
    m.update()
    assert not m.validate(),name
    m.materials.append(mat)
    m.uv_layers.new(name='Pigment')
    m.uv_layers.new(name='Weave')
    uv=[];tex=[];rgba=[]
    for face0,(ix,tone) in zip(m.polygons,labels):
        face0.use_smooth=len(face0.vertices)==4
        n=face0.normal
        u=(X if abs(n.z)>.84 else Z).cross(n).normalized()
        v=n.cross(u)
        for j,vid in enumerate(face0.vertices):
            p=m.vertices[vid].co
            # Small non-degenerate UV0 islands retain tangents during legacy import.
            uv.extend((ix+.5+.12*p.dot(u),tone*.5+.012*p.dot(v)))
            tex.extend((p.dot(u),p.dot(v)))
            rgba.extend([c*tone for c in rgb[keys[ix]]]+[1])
    m.uv_layers[0].data.foreach_set("uv",uv)
    m.uv_layers[1].data.foreach_set("uv",tex)
    o=bpy.data.objects.new(name,m)
    group.objects.link(o)
    bpy.context.view_layer.objects.active=o
    o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,object_types={'MESH'},
        axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',use_triangles=True)
    m.color_attributes.new(name="Pigments",type='BYTE_COLOR',domain='CORNER').data.foreach_set("color",rgba)
    m.calc_loop_triangles()
    manifest['parts'][name]=dict(tris=len(m.loop_triangles),min=[round(min(p[i] for p in vs),3) for i in range(3)],
        max=[round(max(p[i] for p in vs),3) for i in range(3)])
    o.select_set(False)
    vs.clear();faces.clear();labels.clear()


def head(base):
    def P(*xyz):return base+V(xyz)
    # Base at chin. Recessed orbital plane, tapering jaw and projected nose.
    garment(base,[(0,2.6,3,0,5),(.8,4.1,5,0,3.4),(2.9,6,7.4,0,1.1),
        (5.5,6.8,8.8,0,-.3),(8.7,7.5,9.2,0,-.5),(10,7.6,9.1,0,-.8),
        (11.6,7.7,9.7,0,-.6),(15,7.65,9.7,0,-.9),(18,7,8.7,0,-.8),
        (20.6,4.3,5.6,0,-1),(21.4,1,2,0,-1)],flesh,28,tones=[.76,.85,.9,.98,.81,1,1,1,1,1])
    garment(base,[(6.25,.6,.55,0,9.1),(6.95,1.43,1.65,0,9.7),(7.7,1,1.55,0,9.7),
        (10.1,.66,.88,0,8.9),(11.7,.89,.72,0,8.6)],flesh,12)
    for s in (-1,1):
        ball(P(s*7.37,-.53,8.4),(1.22,1.53,2.8),flesh)
        ball(P(s*8.1,-.09,8.45),(.54,1.14,1.74),'rose',10,5)
        ball(P(s*1.15,9.23,6.94),(.66,1,.54),flesh,10,5)
        ball(P(s*1,9.86,6.61),(.35,.35,.16),'lip',8,5)
        ball(P(s*3.03,7.63,9.8),(1.95,.64,.97),'lip',12,6,.85)
        ball(P(s*3.03,7.8,9.74),(1.41,.57,.52),'bone',12,5,.8)
        ball(P(s*2.97,8.26,9.73),(.52,.23,.53),'coal',10,5)
        pipe([P(s*x,y,z) for x,y,z in [(1.1,8.6,10.9),(2.7,8.56,11.25),
            (4.2,7.91,11.51),(5.8,6.1,11.01)]],[.23,.5,.44,.09],hair)
        pipe([P(s*x,y,z) for x,y,z in [(1.5,8.28,10),(3,8.4,10.23),(4.54,7.7,9.89)]],
            [.09,.23,.05],'coal')
        pipe([P(0,8.96,4.17),P(.83*s,8.93,4.26),P(2.57*s,8,3.99)],[.21,.3,.11],'lip')
    ball(P(0,8.52,3.76),(2.05,.54,.48),'rose')
    ball(P(0,-1.48,15.9),(8.62,10.22,7.45) if role=='Farmer' else (8.35,10.04,6.31),hair,24,10)
    for a in range(25):
        t=tau*a/25
        length=rand(7,10)-max(0,sin(t))**4*6
        w=1 if role=='Farmer' else .71
        pipe([P(5.2*cos(t-.4),-1.7+6*sin(t-.4),20.9),
              P(7.6*cos(t-.16),-1.1+9.2*sin(t-.16),18),
              P(8*cos(t),-1.3+9.52*sin(t),16-.51*length),
              P(8.15*cos(t+.12),-1.08+9.75*sin(t+.12),15.7-length)],
             [1.4*w,1.86*w,1.56*w,.14],hair,8,rand(.51,1.58))
    if role in ('Farmer','Resident'):
        beard=role=='Resident'
        for a in range(17):
            t=tau*a/32
            x=6.56*cos(t)
            length=(6.2 if beard else 1.6)*sin(t)+rand(0,1.8)
            pipe([P(x,8.1*sin(t),6.6-3.23*sin(t)),P(x*.91,8.34*sin(t),4.8-3.06*sin(t)),
                  P(x*.81,8.02*sin(t),3.8-3.23*sin(t)-length)],
                 [1.15,1.43,.15],hair,7,rand(.79,1.22))
        for s in (-1,1):
            pipe([P(.07*s,9.01,5.7),P(2*s,8.93,5.12),P(3.58*s,8.01,3.49)],[.45,.82,.24],hair)
    if role=='Traveller':
        # Soft tilted wool bonnet over linen band.
        garment(base,[(13,8.9,10.7,0,-1),(15.1,10,12,0,-1),(18,10.9,13,-1,-2),
            (21,11.2,12.2,-2,-3),(24.2,9,10,-3,-4),(25,4,5,-3,-4)],'slate',32,.42)
        garment(base,[(13,10.07,11.75,0,-1),(15,10.52,12.42,0,-1),(16,10.58,12.71,0,-1)],'gold',32,.16)
        ball(P(8.81,5,16.02),(1.45,1.31,1.55),'brass')
    if role=='Resident':
        garment(base,[(13,9.97,12,0,-1),(17,10.32,12.39,0,-1),(22,9,10.25,0,-2),(25.5,5,6,0,-3)],'wine',32,.23)
        garment(base,[(12,10.43,12.39,0,-1),(15,10.64,12.61,0,-1),(15.8,10.53,12.61,0,-1)],'umber',32,.16)
    if role=='Robber':
        # Open, backward falling hood in horizontal sections, front edge bound.
        rows=[]
        for z,w,d,y,cut in [(-5,11,11,-1,.97),(3,11.7,12,-1,.6),(11,11.7,14,0,.57),
                              (18,11,15,0,.97),(23,9.1,14,0,1.41),(26,6,8,-4,1.57),(28,1,1,-9,1.57)]:
            row=[]
            for a in range(27):
                t=pi-cut+(pi+2*cut)*a/26
                row.append(P((w+.36*cos(7*t))*cos(t),d*sin(t)+y,z))
            rows.append(row)
        for q,r in zip(rows,rows[1:]):
            start=len(vs)
            vs.extend(q+r)
            for a in range(26):face([start+i+a for i in (0,1,28,27)],'ash',.9+.17*sin(a*1.3))
        for s in (0,-1):pipe([q[s] for q in rows],.57,'umber',8)
        garment(base,[(-3,8.6,10),(2,9.54,11),(4,8.92,11),(7,9.6,11.53),(8.12,9.28,11.62)],'wine',32,.28,
            warp=lambda p,t,z:p+Z*(.83*cos(t)+.6*sin(2*t+.5*z)))
    save('head')

def limb(a,b,sections,ink,fold=.22,n=20,tones=None):
    # Distances along limb in fractions. Sleeves deliberately overlap at flexion points.
    length=(b-a).length
    garment(a,[(t*length,r,r*deep) for t,r,deep in sections],ink,n,fold,basis=axes(a,b),tones=tones)
def band(a,b,t,r,width,ink):
    length=(b-a).length
    k=(b-a)/length
    garment(a+k*(t*length),[(-.5*width,r-.38,r-.38),(-.36*width,r,r),
        (.36*width,r,r),(.5*width,r-.37,r-.37)],ink,20,.08,basis=axes(a,b))
def arms(side):
    shoulder,elbow,wrist=[joint[x+side] for x in ('upperarm','lowerarm','hand')]
    limb(shoulder,elbow,[(-.15,3.8,1),(-.07,7.3,1),(.09,8.95,1),(.31,8.68,1),
        (.55,7.88,1.03),(.74,7.62,1.03),(.93,6.1,1.03),(1.02,6.1,1),(1.12,3.7,1)],sleeve,.48,
        tones=[.85,1.01,1.03,1,.93,.8,.85,.68])
    if role!='Resident':
        limb(shoulder,elbow,[(-.2,3.2,1),(-.09,8.8,1),(.09,10.25,1),(.34,9.7,1),(.44,9.23,1),
            (.47,9.56,1)],cloth,.32,24)
        band(shoulder,elbow,.45,10,1.1,trim)
    for t,r in [(.73,8.39),(.81,7.83),(.89,7.34)]:
        band(shoulder,elbow,t,r,2.95,sleeve)
    save('upperarm'+side)
    limb(elbow,wrist,[(-.14,3.4,1),(-.04,6.18,1),(.13,6.4,1),(.29,6.1,1),(.52,5.43,1),
        (.83,4.01,1),(1.05,3.24,1)],flesh if role=='Farmer' else sleeve,.1)
    if role!='Farmer':
        limb(elbow,wrist,[(.2,6.63,1),(.31,6.43,1),(.45,6.02,1),(.79,5.09,1),(.98,4.18,1)],'hide')
        for t,r in [(.25,7.02),(.39,6.72),(.84,5.42),(.96,4.86)]:band(elbow,wrist,t,r,1.7,'boot')
    else:
        band(elbow,wrist,.05,6.96,4.15,'flax')
        for t,r in [(.74,4.86),(.82,4.66),(.9,4.35)]:band(elbow,wrist,t,r,2.18,'hide')
    save('lowerarm'+side)
    # Mitts on the highwayman, open hands on the others.
    knuckles=[joint[f+'_01'+side] for f in ('index','middle','ring','pinky')]
    center=sum(knuckles,V())/4
    k=(center-wrist).normalized()
    i=(knuckles[0]-knuckles[-1]).normalized()
    j=k.cross(i).normalized();i=j.cross(k)
    hand='boot' if role=='Robber' else flesh
    garment(wrist,[(-2.4,2.86,2.52),(1.4,3.57,2.66),(5.4,4.67,2.26),
        ((center-wrist).length,4.55,1.9),((center-wrist).length+1.2,3.92,1.44)],hand,16,basis=(i,j,k))
    for f in ('index','middle','ring','pinky','thumb'):
        joints=[joint[f+'_0'+str(t)+side] for t in (1,2,3)]
        tip=joints[-1]+(joints[-1]-joints[-2]).normalized()*2.52
        r=1.27 if f=='thumb' else .92 if f=='pinky' else 1.02
        pipe([wrist.lerp(joints[0],.6)]+joints+[tip],[r*1.47,r*1.15,r,r*.91,r*.67],hand,9)
        ball(tip,(r*.7,)*3,hand,8,4)
    save('hand'+side)

def legs(side):
    hip,knee,ankle,toe=[joint[x+side] for x in ('thigh','calf','foot','ball')]
    limb(hip,knee,[(-.18,5.8,1),(-.06,8.48,.96),(.16,8.8,.97),(.35,8.95,1.01),
        (.48,8.64,1.04),(.7,7.45,1),(.82,7.62,1),(.88,6.58,1),(.94,7.12,1),
        (1.05,6.84,1),(1.12,3.84,1)],trousers,.36,24,tones=[.77,.75,.85,.93,1,.93,.78,.84,.81,.67])
    save('thigh'+side)
    limb(knee,ankle,[(-.13,3.91,1),(-.04,6.24,1),(.13,6.78,1),(.23,7.12,1),(.65,5.1,1)],trousers)
    band(knee,ankle,.095,7.39,3.2,trousers)
    h=.19 if role=='Robber' else .33
    limb(knee,ankle,[(h-.02,7.83,1),(h+.09,7.5,1),(.51,7.13,1),(.71,5.45,1),
        (.77,5.95,1),(.81,5.32,1),(.85,5.61,1),(.93,5.23,1),(1.03,5.69,1)],'boot',.18,24)
    band(knee,ankle,h,8.34,5.15,'hide')
    band(knee,ankle,h-.038,8.46,.83,'seam')
    band(knee,ankle,.88,6.05,2.97,'hide')
    for t in (.49,.55,.61):
        band(knee,ankle,t,7.85-8.5*(t-.49),1.34,'russet' if role=='Traveller' else 'hide')
    save('calf'+side)
    j=toe-ankle;j.z=0;j.normalize();i=j.cross(Z)
    p=V((ankle.x,ankle.y,.42))
    # Curved last with a broad toe and raised heel.
    def last(q,t,z):
        return q+i*(.73*sin(t)*cos(t))+Z*(max(0,sin(t))**4*1.17)
    garment(p,[(0,5.91,14.97,0,7.44),(.82,6.46,15.42,0,7.44),(2.16,6.35,15.29,0,7.44)],
        'sole',28,basis=(i,j,Z),warp=last)
    garment(p,[(2,6.21,15.14,0,7.44),(3.1,6.17,15.09,0,7.44),(4.96,5.81,14.55,0,7.3),
        (6.57,5.51,12.76,0,5.98),(8.13,5.38,8.88,0,2.35),(11.2,5.29,6.13),(14,4.36,5.19)],
        'boot',28,.13,basis=(i,j,Z),warp=last)
    garment(p,[(2,6.48,15.43,0,7.44),(2.7,6.46,15.4,0,7.44)],'hide',28,basis=(i,j,Z),warp=last)
    for s in (-1,1):pipe([p+i*(s*x)+j*y+Z*z for x,y,z in [(5.37,-2,11),(5.91,2,6.2),(6.2,7,3)]],.21,'hide')
    save('foot'+side)

def body(base):
    def P(x,y,z):return base+V((x,y,z))
    def skew(p,t,z):return p+Z*(.88*sin(3*t)+.34*cos(t*7+z*.18)+.67*cos(t))
    # Split skirt under the waist. Fold shadows run into belt and hem braid.
    hem={'Farmer':-14,'Traveller':-17,'Robber':-11,'Resident':-20}[role]
    garment(base,[(hem,23.1,17.57),(hem+3,22.82,17.38),(-6,22.2,17.1),
        (2,21,15.82),(9,17.1,12.96),(15,16.3,12.25)],cloth,48,.56,warp=skew,
        tones=[.76,.89,1,.93,.74])
    for t in (hem+.33,hem+2.36):
        garment(base,[(t,23.34,17.87),(t+.73,23.27,17.74)],trim,48,.56,warp=skew)
    def belt(p,t,z):return p+Z*(1.45*cos(t))
    garment(base,[(6,19.7,14.92),(6.58,19.91,15.4),(11.02,19.56,15.37),(11.6,19.24,15.03)],
        'hide',36,warp=belt)
    for t in (6.46,10.86):
        garment(base,[(t,19.98,15.51),(t+.29,19.98,15.51)],'seam',36,warp=belt)
    def buckle(x,y,z,h,w):
        pipe([P(x+s,y,z+t) for s,t in [(-w,-h),(-w,h),(w,h),(w,-h),(-w,-h)]],.48,'brass',7)
        pipe([P(x-w,y+.21,z),P(x+.9,y+.45,z)],.29,'brass')
    buckle(0,15.76,8.8,2.56,3.61)
    for a in range(-6,7):
        if abs(a)<2:continue
        t=pi/2+a*.222
        ball(P(19.82*cos(t),15.5*sin(t),8.67+1.45*cos(t)),(.43,.43,.43),'brass',8,4)
    # Gathered pouch with bound leather flap and embossed stud.
    s=-1 if role=='Resident' else 1
    bag=P(s*16,11,-2)
    garment(bag,[(-7,3.8,2.8),(-5,6.7,4.69),(1.2,7.12,4.84),(6,6.16,4.07),(8,4.7,3.14)],'hide',20,.16)
    garment(bag,[(.6,7.21,5.35),(3.34,7.4,5.42),(6.5,6.65,4.92),(8.5,5.26,3.84)],'russet',20,
        warp=lambda p,t,z:p+Z*(1.76*(cos(t)**2)))
    for x in (-3,3):
        pipe([bag+V((x,0,4)),bag+V((x,-1,12)),bag+V((x,-3,13))],1.14,'boot')
    ball(bag+V((0,5.45,2.07)),(.89,.44,.89),'brass')
    # Belt tail in creased hide with two saddler's stitches.
    for a,b in zip([(0,15.8,8.8),(-4,16.4,7),(-6,17.32,4),(-7,17.95,-3)],
                   [(-4,16.4,7),(-6,17.32,4),(-7,17.95,-3),(-5,18.02,-9)]):
        for sign in (-1,1):
            pipe([P(a[0]+1.07*sign,a[1],a[2]),P(b[0]+1.07*sign,b[1],b[2])],.19,'seam')
        k=len(vs)
        vs.extend([P(x+w,y,z) for (x,y,z),w in [(a,-1.2),(a,1.2),(b,1.2),(b,-1.2)]])
        face((k,k+1,k+2,k+3),'hide',.86)
    save('pelvis')
    garment(base,[(5,15.93,12.41),(11.4,17.9,13.57),(14.44,19,14.45),
        (17.6,17.61,13.77),(21,17.36,13.88),(27,18.38,14.26),(33,20.6,15.05),
        (39,22.07,14.99),(44.1,21.8,13.13),(47.69,19.62,11.32),(50.12,11.21,9.21),(51,7,7)],
        cloth,48,.62,warp=skew,tones=[.78,.87,1,.86,.96,1,1.05,1.02,.99,.89,.84])
    # Cross-body baldric wraps front and back, tapering onto the shoulder.
    for s in (1,-1):
        points=[(-16,7.7,10),(-13.58,10.76,15),(-8.2,13.53,21),(-2,14.99,28),
            (4,15.98,34),(9,14.58,39),(13.8,10.93,45),(15,7.68,48),(15,0,49.23)]
        def strap(x,y,z,t):return P(x+t*.76,s*(y+.87-t*x*.032),z-t*.64)
        for a,b in zip(points,points[1:]):
            k=len(vs)
            vs.extend([strap(*a,-2.4),strap(*a,2.4),strap(*b,2.4),strap(*b,-2.4)])
            face((k,k+1,k+2,k+3) if s>0 else (k+3,k+2,k+1,k),'hide',1)
        for t in (-2.22,2.22):pipe([strap(*p,t) for p in points],.23,'seam')
        for pt in points[2:6]:ball(strap(*pt,0),(.47,.52,.47),'brass',8,4)
    if role=='Traveller':
        # Rolled blanket lashed across the shoulder blades.
        a=P(-19,-16.31,33);b=P(19,-16.31,33)
        pipe([a,a.lerp(b,.12),a.lerp(b,.48),a.lerp(b,.89),b],[5.5,6.69,6.13,6.62,5.52],'flax',22)
        for t in (.17,.83):band(a,b,t,6.89,2.72,'boot')
        for end in (a,b):
            pipe([end+X*(.24 if end==b else -.24)+(Y*cos(t*.25)+Z*sin(t*.25))*(t*.081+.69)
                 for t in range(56)],.32,'linen',6)
    # Neck tucked into a separate folded shoulder cape. Neck extends through scarf to jaw.
    ball(P(0,0,54),(6.2,6.31,11.89),flesh,20,8)
    def drape(p,t,z):return p+Z*(1.6*cos(t-.42)+1.34*sin(3*t+z*.14)+(min(0,sin(t))**2)*-3.1)
    if role!='Farmer':
        garment(base,[(38,25.75,16.95),(40,25.24,16.87),(44,24.62,15.87),(48,21.14,13.9),
            (50,12.95,10.7),(51,8.21,7.6)],cape,44,.51,warp=drape)
        garment(base,[(38,26.02,17.26),(39.21,25.83,17.21)],trim,44,.51,warp=drape)
    garment(base,[(43.47,13.61,14.57),(45.15,15.27,15.32),(48,14.7,14),(49.7,14.74,14.21),
        (51.77,11.89,12.34),(53.72,12.16,12.4),(56,9.3,10.31),(55.67,7.8,8)],
        scarf,40,.27,warp=lambda p,t,z:p+Z*(1.23*cos(t+.51*z)-max(0,sin(t))**4*3.1)+(V((cos(t)*2.36,sin(t)*3.68,2.81)) if role!='Farmer' else V()),
        tones=[.72,1.1,.87,.78,1,.86,.71])
    pin=0 if role=='Farmer' else 3.82
    ball(P(-9.23,11.65+pin,45.58),(2.2,1.18,2.26),'brass',14,6)
    ball(P(-9.23,12.58+pin,45.58),(1.53,.44,1.52),'iron',14,6)
    if role=='Farmer':
        for x in (-10,-6):
            pipe([P(x,10.71,45),P(x-1,13.91,41),P(x+1,15.04,36),P(x-1,14.22,24-x*.6)],
                [2,2.72,2.09,.26],scarf,9)
    save('spine_03')

styles={
    'Farmer':('dye','linen','hose','flax','dye','linen','hair','skin'),
    'Traveller':('blue','slate','umber','gold','slate','gold','oak','tan'),
    'Robber':('ash','boot','umber','hide','umber','wine','coal','tan'),
    'Resident':('moss','sage','hose','flax','sage','wine','silver','skin')}
mat=bpy.data.materials.new('Costume')
mat.use_nodes=True
nodes=mat.node_tree.nodes
vc=nodes.new('ShaderNodeVertexColor');vc.layer_name='Pigments'
mat.node_tree.links.new(vc.outputs['Color'],nodes.get('Principled BSDF').inputs['Base Color'])
nodes.get('Principled BSDF').inputs['Roughness'].default_value=.84

joint={}
for line in (root/'Saved'/'People02Pose.txt').read_text().splitlines():
    name,*pos=line.split()
    joint[name]=V(list(map(float,pos)))
for index,(role,style) in enumerate(styles.items()):
    group=bpy.data.collections.new(role)
    scene.collection.children.link(group)
    cloth,sleeve,trousers,trim,cape,scarf,hair,flesh=style
    base=joint['pelvis'].copy()
    base.y=.65
    body(base)
    head(joint['head']+V((0,2.33,-6.93)))
    for side in ('_l','_r'):
        arms(side)
        legs(side)
    # Display the four costumes together in Blender. FBXs were exported with zero transforms.
    for obj in group.objects:obj.location.x=(index-1.5)*1.45
    print(role,sum(data['tris'] for key,data in manifest['parts'].items() if role in key),'triangles',flush=True)
assert len(manifest['parts'])==60
(out/'People02.json').write_text(json.dumps(manifest,indent=2))
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        area.spaces.active.shading.color_type='VERTEX'
        area.spaces.active.region_3d.view_location=(0,0,.92)
        area.spaces.active.region_3d.view_distance=5.4
bpy.ops.wm.save_as_mainfile(filepath=str(out/'People02.blend'),compress=True)
if '--preview' in sys.argv:
    bpy.ops.object.camera_add(location=(2,-8,3.65))
    camera=bpy.context.object
    camera.rotation_euler=(V((0,0,1))-camera.location).to_track_quat('-Z','Y').to_euler()
    camera.data.type='ORTHO'
    camera.data.ortho_scale=5.82
    scene.camera=camera
    scene.render.resolution_x=1800
    scene.render.resolution_y=840
    scene.render.resolution_percentage=100
    scene.render.engine='CYCLES'
    scene.cycles.samples=4
    scene.cycles.max_bounces=2
    scene.cycles.use_denoising=True
    scene.world=bpy.data.worlds.new('Sky')
    scene.world.color=(.16,.19,.23)
    for loc,power,size,c in [((-3,-4,6),650,4,(1,.87,.72)),((2,1,4),540,3,(.76,.85,1))]:
        bpy.ops.object.light_add(type='AREA',location=loc)
        lamp=bpy.context.object
        lamp.data.energy=power;lamp.data.size=size;lamp.data.color=c
        lamp.rotation_euler=(V((0,0,1))-lamp.location).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath=str(out/'Preview.png')
    bpy.ops.render.render(write_still=True)
