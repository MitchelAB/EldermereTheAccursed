"""Briarhaven burial kit. Metres and Unreal axes. Run with Blender in background."""
from pathlib import Path
base=Path(__file__).resolve().parent
# Share the project's pigment encoding and hand-built mesh helpers.
helpers=(base/'Valemere.py').read_text().split('# End of reusable mesh helpers')[0]
exec(compile(helpers.replace(".'Valemere'",".'Crypt02'").replace("'Assets'/'Valemere'","'Assets'/'Crypt02'").replace("bpy.ops.object.material_slot_remove_unused()","m.materials.clear();m.materials.append(materials[3])"),'Valemere.py','exec'))
random.seed(6125)
def slab(x,y,z,a,b,h,c='stone',edge=.027,age=.06):
    # Irregular cut corners and a worn lip catch raking light. z is the top.
    a*=.5;b*=.5
    k=min(a*.27,b*.27,age*rand(.58,1.54))
    top=[(-a+k,-b),(a-k,-b),(a,-b+k),(a,b-k),(a-k,b),(-a+k,b),(-a,b-k),(-a,-b+k)]
    edge=min(edge,h*.34,a*.2,b*.2)
    ring=[V((x+dx+rand(-1,1)*edge*.41,y+dy+rand(-1,1)*edge*.41,z)) for dx,dy in top]
    bot=[p-Z*h for p in ring]; lip=[p-Z*edge for p in ring]
    cap=[p+(V((x,y,z))-p).normalized()*edge*1.22 for p in ring]
    f=rand(.78,1.16)
    poly(cap,c,f)
    for j in range(8):
        poly([bot[j-1],bot[j],lip[j],lip[j-1]],c,f*.81)
        poly([lip[j-1],lip[j],cap[j],cap[j-1]],c,f*1.11)
def arc(x,y,z,r,w,c='brass',n=48,a=0,b=tau):
    for j in range(n):
        p,q=a+(b-a)*j/n,a+(b-a)*(j+1)/n
        poly([(x+cos(t)*s,y+sin(t)*s,z) for t,s in ((p,r),(p,r+w),(q,r+w),(q,r))],c,1)
def taper(x,y,z,h,r=.033):
    tube((x,y,z),(x,y,z+h),r*1.15,r,'plaster',9)
    tube((x,y,z+h),(x+.009,y,z+h+.077),.025,.001,'lit',7)
    tube((x,y,z+h),(x,y,z+h+.031),.018,.029,'lit',7)
def candlegroup(x,y,z,n=6):
    for j in range(n):
        t=tau*j/n
        taper(x+.128*cos(t),y+.128*sin(t),z,rand(.09,.31),rand(.023,.045))
def ribs(p,q,r,c):
    tube(p,q,r,r,c,10)
def carving(x,y,z,d):
    for t in [0,pi/2,pi,pi*1.5]:
        def pt(a,b):return (x+d*(a*cos(t)-b*sin(t)),y+d*(a*sin(t)+b*cos(t)),z)
        for a in [-1,1]:poly([pt(.06,0),pt(.28,.12*a),pt(.7,0),pt(.3,.045*a)],'brass',1)
    for r in [.09,.44,.47]:arc(x,y,z+.001,r*d,.014*d,'brass',32)
# Bonded pavers. Each panel has different joint positions and wear.
for index in range(3):
    block((0,0,-.106),(4,4,.144),'mud')
    y=-2
    for row in range(7):
        b=(2-y)/(7-row)+(rand(-.095,.095) if row!=6 else 0)
        x=-2
        count=pick([4,5,6])
        for col in range(count):
            a=(2-x)/(count-col)+(rand(-.21,.21) if col!=count-1 else 0)
            slab(x+a/2,y+b/2,rand(-.007,.009),a-.013,b-.011,.089,pick(['stone','ash','stone','cobble','slate']),.018,.075)
            x+=a
        y+=b
    save('Paving'+str(index))
for index in range(3):
    block((0,0,1.51),(3,.47,3.23),'slate')
    for i in range(10):
        n=pick([4,5,6]);x=-1.5
        for j in range(n):
            a=(1.5-x)/(n-j)+(rand(-.14,.14) if j<n-1 else 0)
            slab(x+a*.5,0,.32*(i+1),a-.014,rand(.53,.61),.308,pick(['stone','slate','stone','ash']),.025,.049)
            x+=a
    for z,w,h,c in [(.23,.83,.31,'slate'),(.33,.73,.1,'stone'),(2.95,.65,.12,'ash'),(3.32,.73,.18,'stone'),(3.41,.82,.09,'ash')]:
        slab(0,0,z,3,w,h,c)
    save('Course'+str(index))
for height,key in [(3.65,'Pier'),(1.17,'Ruin')]:
    for z,a,h,c in [(.21,1.26,.3,'slate'),(.32,1.16,.12,'ash'),(.56,.98,.24,'stone'),(.62,1.03,.072,'cobble')]:
        slab(0,0,z,a,a,h,c)
    tube((0,0,.59),(0,0,height),.49,.424,'stone',8)
    for i in range(8):
        x=.42*cos(i*pi/4);y=.42*sin(i*pi/4)
        tube((x,y,.62),(x,y,height),.116,.086,'ash',9)
        for z in [.7,height-.17]:
            tube((x,y,z),(x,y,z+.08),.14,.138,'stone',10)
    for i,(d,r) in enumerate([(-.08,.58),(.05,.65),(.18,.71)]):
        slab(0,0,height+d,r*2,r*2,.14,'ash' if i!=1 else 'slate')
    if key=='Ruin':candlegroup(0,0,height+.18)
    save(key)
# Lancet arch, radiating voussoirs and concentric mouldings. Opening along local Y.
def gothic(x,y,z,r,depth,n):
    for sign in [-1,1]:
        for j in range(n):
            def point(f,d,k):
                t=f*pi/3
                return (x+sign*((2*r+d)*cos(t)-r),y+k,z+(2*r+d)*sin(t))
            a=(j+.018)/n;b=(j+.982)/n
            for t,w,s,c in [(0,.31*r,depth,'stone'),(.035*r,.046*r,depth*1.22,'ash'),(.28*r,.057*r,depth*1.17,'ash')]:
                q=[point(f,d,0) for f,d in [(a,t),(b,t),(b,t+w),(a,t+w)]]
                hi=[V(v)+Y*s*.5 for v in q];lo=[V(v)-Y*s*.5 for v in q]
                poly(hi,c);poly(lo[::-1],c)
                for i in range(4):poly([hi[i-1],hi[i],lo[i],lo[i-1]],c)
for side in [-1,1]:
    for j in range(6):slab(side*1.67,0,.35*(j+1),.52,.78,.346,'ash')
    for z in [.3,2.12]:slab(side*1.67,0,z,.7,.9,.22,'slate')
    for y in [-.37,.37]:ribs((side*1.52,y,.21),(side*1.52,y,2.13),.11,'stone')
gothic(0,0,2.12,1.43,.71,11)
save('Archivolt')
# Recessed votive niche
block((0,0,1.16),(1.74,.29,2.31),'slate')
block((0,-.16,1.22),(1.14,.12,1.91),'black')
for side in [-1,1]:
    tube((side*.64,-.26,.1),(side*.64,-.26,1.81),.13,.09,'stone',9)
    for z in [.26,1.79]:slab(side*.64,-.26,z,.32,.46,.16,'ash')
gothic(0,-.245,1.83,.56,.41,7)
for z in [.42,.91,1.4]:slab(0,-.23,z,1.25,.55,.085,'ash')
for z in [.43,.92]:
    for j in range(4):
        x=-.39+.26*j
        tube((x,-.29,z),(x,-.29,z+.23),.105,.11,'glaze',9)
        tube((x,-.29,z+.23),(x,-.29,z+.34),.11,.057,'iron',9)
        tube((x,-.29,z+.33),(x,-.29,z+.37),.065,.076,'brass',10)
candlegroup(0,-.34,1.41,5)
save('Niche')
# Gabled tomb lid, brass bosses, foot candles and eroded limestone mouldings.
for z,a,b,h,c in [(.14,2.75,1.34,.21,'slate'),(.25,2.6,1.23,.13,'ash'),(.78,2.36,1.04,.55,'stone'),(.83,2.5,1.13,.08,'iron'),(.99,2.64,1.23,.17,'ash'),(1.08,2.38,.99,.10,'stone')]:
    slab(0,0,z,a,b,h,c)
for i in [-1,1]:
    for x in [-.96,-.48,0,.48,.96]:
        slab(x,i*.535,.74,.09,.08,.445,'ash')
        tube((x,i*.549,.55),(x,i*.61,.55),.055,.032,'brass')
    block((.92*i,0,1.089),(.067,1,.025),'brass')
carving(0,0,1.093,.65)
candlegroup(.99,.23,1.11,4)
save('Reliquary')
# Processional ring like the inlaid routes at the seal
for r,w in [(1.83,.032),(1.96,.084),(2.13,.025),(2.72,.038),(2.84,.023)]:arc(0,0,.018,r,w,'brass' if w<.04 else 'slate',96)
for i in range(24):
    a=i*tau/24
    def xy(r,t):return (r*cos(a+t),r*sin(a+t),.022)
    poly([xy(2.21,0),xy(2.43,.066),xy(2.66,0),xy(2.43,-.066)],'slate')
    poly([xy(2.28,0),xy(2.43,.032),xy(2.58,0),xy(2.43,-.032)],'brass')
carving(0,0,.024,2.31)
save('Inlay')
# Crumbled masonry and curved root spurs
for i in range(47):
    a=rand(0,tau);r=rand(0,1.1);k=rand(.024,.24)*(1.1-r*.48)
    lump((cos(a)*r,sin(a)*r*.7,.014),k,k*.72,k*.6,pick(['ash','mud','stone','slate']),6,a)
save('Spall')
for i in range(9):
    start=V((rand(-.28,.28),rand(-.14,.14),3.52))
    t=rand(0,tau)
    for j in range(13):
        end=start+V((rand(-.23,.23),rand(-.14,.14),-.34)) if j<10 else start+V((cos(t)*.36,sin(t)*.36,-.11))
        end.z=max(.03,end.z)
        tube(start,end,.013*(13-j),.013*(12-j),'bark',8)
        if j==7 or j==11:
            p=start
            for k in range(5):
                q=p+V((rand(-.25,.25),rand(-.15,.15),-.22))
                q.z=max(.014,q.z);tube(p,q,.009*(5-k),.009*(4-k),'bark',6);p=q
        start=end
save('Roots')
# Shrine lantern on an octagonal plinth with an iron cage
for z,h,r,s,c in [(0,.2,.48,.45,'slate'),(.19,.16,.44,.35,'ash'),(.35,.78,.31,.23,'stone'),(1.1,.14,.29,.37,'brass'),(1.23,.12,.4,.4,'slate'),(1.35,.04,.36,.36,'iron'),(1.39,.42,.18,.13,'lit'),(1.81,.09,.33,.33,'iron'),(1.9,.24,.34,.065,'brass'),(2.14,.17,.072,.002,'iron')]:
    tube((0,0,z),(0,0,z+h),r,s,c,8)
for j in range(8):
    a=tau*j/8
    x,y=.239*cos(a),.239*sin(a)
    ribs((x,y,1.32),(x,y,1.84),.024,'iron')
save('Lantern')
# Tall gate, diamond-studded oak planks bound in blackened iron
for j in range(15):
    y=(j-7)*.20
    h=2.14+(max(0,2.86**2-(abs(y)+1.43)**2))**.5
    block((0,y,h/2),(.19,.196,h),'beam')
    for x in [-.13,.13]:
        for z in [.49,1.52,2.17]:
            tube((0,y,z),(x*1.3,y,z),.052,.036,'brass',6)
for z in [.49,1.52,2.17]:block((0,0,z),(.27,3,.128),'iron')
for y in [-1.32,0,1.32]:block((0,y,1.37),(.247,.15,2.74),'iron')
for i in [-1,1]:
    beam((0,0,2.22),(0,i*1.36,3.05),.26,'iron',.08)
save('Portcullis')
for radius in [.59,.465,.29]:
    for j in range(40):
        def rune(k):return (0,cos(k*tau/40)*radius,sin(k*tau/40)*radius)
        ribs(rune(j),rune(j+1),.015 if radius!=.465 else .04,'brass')
for j in range(8):
    a=tau*j/8
    for sign in [-1,1]:ribs((0,cos(a)*.71,sin(a)*.71),(0,cos(a+.39*sign)*.38,sin(a+.39*sign)*.38),.019,'brass')
tube((-.02,0,0),(.02,0,0),.18,.18,'lit',9)
save('GravenSeal')
for j in range(16):
    slab((j+.5)*.375-3,0,(j+.5)*.1,.386,3.9,.26,'stone',.028)
    for sign in [-1,1]:slab((j+.5)*.375-3,sign*1.81,(j+.5)*.1+.18,.374,.36,.42,'ash')
save('Ascent')
# Shrine flags
for j in range(10):
    y=(j-4.5)*.106
    x=lambda k:.045*sin(k*1.8)
    h=.93+abs(y)*1.48+rand(-.1,.1)
    poly([(x(j),y,h),(x(j+1),y+.108,h+.018),(x(j+1),y+.108,3.36),(x(j),y,3.36)],'brass' if j in (0,9) else 'wine')
ribs((0,-.71,3.4),(0,.71,3.4),.046,'brass')
save('Pall')
for i,obj in enumerate(scene.objects):obj.location=((i%6)*6,-(i//6)*6,0)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Briarhaven.blend'),compress=True)
(out/'Kit.json').write_text(json.dumps(parts,indent=2))
print('BURIAL KIT PASS',len(parts),sum(a['tris'] for a in parts.values()))
