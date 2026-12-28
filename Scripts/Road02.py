"""Original surface details using the same pigment and UV convention as Valemere."""
from pathlib import Path
exec(compile(Path(__file__).with_name('CryptKit.py').read_text().split('# Bonded pavers')[0].replace("'Assets'/'Crypt02'","'Assets'/'Road02'"),'CryptKit.py','exec'))
out=base.parent/'Assets'/'Road02'
out.mkdir(parents=True,exist_ok=True)
random.seed(1454)
def bag(x,y,z,s=1):
    ring=[]
    for rz,r in [(0,.18),(.08,.25),(.29,.28),(.46,.21),(.61,.09),(.64,.08),(.69,.13)]:
        current=[(x+r*cos(t*tau/14)*s*rand(.95,1.05)+rz*.08,y+r*sin(t*tau/14)*s*.79,z+rz*s) for t in range(14)]
        if ring:
            for i in range(14):poly([ring[i-1],ring[i],current[i],current[i-1]],'beam' if rz==.64 else 'straw',.9+.15*sin(i*6))
        ring=current
    poly(current,'mud')
    beam((x+.052,y,z+.62*s),(x+.22,y+.05,z+.45*s),.019,'beam')
bag(0,0,0)
save('Grist')
# Stepped plank trestle under sagging dyed canvas with hand bound ridgeline
for i in [-1,1]:
    for j in [-1,1]:
        x=i*1.79;y=j*.95
        ribs((x,y,-.36),(x+.02,y,2.46),.056,'beam')
        for z in [1.9,2.04,2.32]:ribs((x,y,z),(x,y,z+.055),.073,'straw')
    ribs((x,0,-.46),(x,0,3.13),.073,'oak')
    for j in [-1,1]:beam((x,j*1.15,2.26),(x,0,3.06),.075)
    beam((x,.96,1.52),(x,.05,2.38),.075)
ribs((-1.93,0,3.12),(1.93,0,3.12),.08,'beam')
for i in range(32):
    def v(k,j):
        a=k/32
        return ((a-.5)*4.06,j*.24,3.17-abs(j)*.17-.12*sin(a*pi)+.027*cos(a*8*pi))
    for j in range(-5,5):
        col='plaster' if i%8==0 or i%8==7 else 'glaze'
        poly([v(i,j),v(i+1,j),v(i+1,j+1),v(i,j+1)],col)
    for j in [-5,5]:
        a,b=V(v(i,j)),V(v(i+1,j))
        poly([a,b,b-Z*(.18+.065*cos((i+1)*pi/2)),a-Z*(.18+.065*cos(i*pi/2))],col)
for i in range(5):block((0,-.75+.14*i,.89),(3.26,.136,.08),'oak')
for s in [-1,1]:
    for t in [-.66,-.14]:block((s*1.36,t,.35),(.1,.1,1.03),'beam')
for i in [-1.21,-.86,-.51,-.16]:bag(i,-.45,.93,.65)
for j in range(3):
    for i in range(5):
        x=.34+i*.22
        tube((x,-.68+.21*j,.93),(x,-.68+.21*j,1.22),.103,.07,'glaze',10)
        tube((x,-.68+.21*j,1.22),(x,-.68+.21*j,1.26),.04,.04,'brass',9)
candlegroup(1.43,-.28,.94,3)
save('Awning')
for i in range(5):
    for j in range(3):bag(.43*(i-2),.34*(j-1),-.042,rand(.81,1.03))
for j in range(5):
    x=j*.3-.7
    for i in range(26):
        y=.63+rand(-.08,.08)
        ribs((x+rand(-.16,.16),y,0),(x,y,.55),.014,'straw')
        ribs((x,y,.55),(x+rand(-.16,.16),y+rand(-.16,.16),rand(.94,1.22)),.014,'straw')
    tube((x,.63,.46),(x,.63,.56),.095,.086,'beam')
save('Harvest')
# Broken roadway stones falling as individual pieces.
for i in range(3):
    lump((0,0,0),rand(.47,.65),rand(.48,.72),rand(.18,.35),'stone',9,rand(0,tau))
    save('RoadStone'+str(i))
for i,obj in enumerate(scene.objects):obj.location=(i*5,0,0)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Wayside.blend'),compress=True)
(out/'Kit.json').write_text(json.dumps(parts,indent=2))
print('ROADSIDE PASS',len(parts))
