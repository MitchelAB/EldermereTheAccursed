"""Blender 5.3. Use the existing metre-scale geometry and two UV channels."""
from pathlib import Path
base=Path(__file__).resolve().parent
exec((base/'Valemere.py').read_text().split('# End of reusable mesh helpers')[0])
out=out.parent/'Marches'
out.mkdir(exist_ok=True)
for i in range(72):
    x=(i-35.5)*.25
    block((x,rand(-.04,.04),-.085+rand(-.007,.007)),(.244,rand(4.61,4.8),.17),pick(['oak','beam','oak']),rand(-.006,.006))
    for side in (-1,1):
        if i%2==1:tube((x,side*1.81,-.04),(x,side*1.81,.012),.026,.033,'iron',6)
for sign in [-1,1]:
    y=sign*2.14
    block((0,sign*1.8,-.34),(18,.41,.42),'beam')
    for i in range(7):
        x=i*2.9-8.7
        beam((x,y,-3.05),(x,y,1.16+rand(-.03,.03)),.22)
        for h in (.72,1.07,-.52):block((x,y,h),(.244,.244,.092),'iron')
        if i<6:
            beam((x,y,.9),(x+2.9,y,.9),.142,'oak')
            beam((x,y,-.22),(x+2.9,y,-1.57),.16)
            beam((x,y,-1.57),(x+2.9,y,-.22),.16)
        if i in (0,6):
            block((x,y,1.32),(.19,.19,.31),'lit')
            block((x,y,1.51),(.32,.32,.08),'iron')
            tube((x,y,1.51),(x,y,1.72),.18,.015,'slate')
save('Span')
for j in range(36):
    a=j*tau/36
    top=round(27+5*cos(3*a)+3*sin(a))
    for i in range(-3,top):
        t=a+.5*(i%2)*tau/36
        if (i<7 and abs(t-pi)<.23) or (14<i<20 and j%9==0):continue
        r=3.4-.021*i
        cap=i in [3,11,22]
        w=1.14 if cap else rand(.88,1)
        block((r*cos(t),r*sin(t),.37*i),(w,r*tau/36+.02,.369),pick(['stone','ash','slate','stone','cobble']),t)
        if i==top-1 or (i==3 and j%3==1):
            lump((r*cos(t),r*sin(t),.37*i+.22),.5,.42,.24,'moss')
    if j%6==2:
        block((3.51*cos(a),3.51*sin(a),2.2),(1.13,.98,5.22),'stone',a)
save('Watch')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'MarchKit.blend'))
