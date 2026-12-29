"""Original Valemere roadside and market kit. Blender 5.3, metres, Z up."""
from pathlib import Path
exec(Path(__file__).with_name("Valemere.py").read_text().split("# End of reusable mesh helpers")[0])
out=out.parent/'Crossing'
out.mkdir(exist_ok=True)
random.seed(303)
def finish(k):
    lo=list(map(min,zip(*verts)))
    save(k)
    parts[k]['min']=lo
    bpy.context.active_object.location.x=4*len(parts)
def wheel(y,ox=0,z=.51):
    def p(i):return (ox+.5*cos(i*tau/20),y,z+.5*sin(i*tau/20))
    for i in range(20):
        beam(p(i),p(i+1),.072,'oak')
        if not i%2:beam((ox,y,z),p(i),.042)
    tube((ox,y-.14,z),(ox,y+.14,z),.104,.11,'iron',12)
wheel(.84)
wheel(-.84)
beam((0,-.91,.51),(0,.91,.51),.14)
for i in range(8):
    block((0,(i-3.5)*.18,.67),(rand(2.1,2.5),.172,.09),'oak')
for sign in [-1,1]:
    for x in (-1,.05,1):
        beam((x,.66*sign,.58),(x,.79*sign,1.23),.085)
    for j in range(3):
        block((0,sign*(.71+j*.045),.79+.145*j),(rand(2,2.32),.056,.13),'oak')
    beam((-.6,.5*sign,.56),(-2.75,.58*sign,.026),.09)
    for j in range(3):
        lump((rand(-.7,.65),sign*.32,.92),.32,.3,.31,'straw')
finish("Wain")
for x in (-.56,.56):
    block((x,0,1.05),(.136,.14,2.5),'beam')
    beam((x,0,1.94),(0,0,2.44),.12)
for k in range(6):block((0,0,1.1+k*.145),(1.46,.103,.138),'oak')
for i in range(7):
    block((rand(-.5,.5),-.061-.004*i,rand(1.27,1.69)),(.24,.01,.29),pick(['cut','ash','straw']))
for s in (-1,1):
    beam((0,0,2.43),(.78*s,0,1.92),.58,'slate',.065)
finish("Bills")
for s in (-1,1):
    for x in (-.58,.58):beam((x,s*1.1,-.17),(x,s*1.1,2.08+x*.29),.09)
    beam((-.72,s*1.1,1.87),(.72,s*1.1,2.27),.105)
    block((0,s*.88,.4),(.96,.12,.96),'beam')
for i in range(14):
    y=(i-6.5)*.185
    col='wine' if i%4<2 else 'straw'
    beam((-.77,y,1.9),(.72,y,2.34),.181,col,.055)
    block((-.78,y,1.8+rand(-.02,.02)),(.05,.184,.22),col)
    block((0,y,.9),(1.18,.177,.09),'oak')
for j in range(4):
    y=(j-1.5)*.55
    for x in (-.35,.35):block((x,y,1.04),(.048,.47,.2),'beam')
    for s in (-1,1):block((0,y+s*.22,1.04),(.72,.044,.2),'beam')
    for k in range(14):
        lump((rand(-.27,.27),y+rand(-.15,.15),rand(1.04,1.17)),.077,.08,.087,['wine','moss','straw','cut'][j],5)
finish("Produce")
for j in range(4):
    for k in range(6-j):
        y=(k-(5-j)*.5)*.244
        z=.095+j*.21
        a=rand(.44,.68)
        tube((-a,y,z),(a,y,z),.12,.118,'bark',9)
        for s in (-1,1):tube((s*a,y,z),(s*(a+.009),y,z),.10,.098,'cut',9)
finish("Firewood")
for i in range(9):
    a=tau*i/9
    mid=V((cos(a)*.49,sin(a)*.49,.071))
    tube((0,0,.25),mid,.115,.067,'bark')
    tube(mid,mid*2.1-Z*.17,.067,.018,'bark',5)
    if i%2:lump(mid,.21,.18,.072,'moss')
finish("Root")
for i in range(19):
    x,y=rand(-.41,.41),rand(-.36,.36)
    h=rand(.39,1.15)
    beam((x,y,-.22),(x+.16,y,h),.018,'pine')
    if i%3==0:tube((x+.16,y,h),(x+.19,y,h+.15),.033,.022,'straw')
    for s in (-1,1):
        poly([(x-.031,y,.06),(x+.034,y,.04),(x+rand(-.15,.3),y+.19*s,h*.78)],'moss')
finish("Rush")
for i in range(6):
    z=i*.152
    lump((rand(-.28,.28),rand(-.18,.18),z),1.58-.10*i,.82,.148,'slate' if i%3 else 'stone',8,.05)
for i in range(8):lump((rand(-.78,.78),rand(-.43,.43),.91),.25,.21,.072,'moss')
finish("Shelf")
tube((-1.33,0,.10),(1.56,.12,.18),.19,.115,'bark',11)
for s in [-1,1]:
    tube((s*.52,0,.17),(s*.86,s*.33,.52),.08,.036,'bark')
    lump((s*.34,.06,.29),.28,.095,.06,'moss')
finish("Snag")
for i in range(3):
    block((0,0,i*.19+.06),(.99-i*.17,.97-i*.17,.21),'stone')
block((0,0,1.09),(.38,.4,1.16),'stone')
for s in [-1,1]:beam((.39*s,0,1.55),(0,0,2.03),.14,'slate',.45)
block((0,-.226,1.35),(.18,.08,.37),'lit')
finish("Shrine")
(out/'Kit.json').write_text(json.dumps(parts,indent=2))
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Crossing.blend'))
