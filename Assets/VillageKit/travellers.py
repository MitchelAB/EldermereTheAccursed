"""Generate hooded village cast parts, metres, +X forward, local joint pivots."""
from pathlib import Path
import bpy
from mathutils import Vector
folder=Path(__file__).resolve().parent
source=folder.parent/'GraveServant'/'servant.py'
setup, body=source.read_text().split('# boots, breeches, sleeves and gloves')
env={'__file__':str(source)}
exec(setup,env)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
# Share the existing preview's triangulation, pivot correction and 2.4m UV scale.
helper=(source.parent/'Articulated'/'articulate.py').read_text()
helper=helper[helper.index('def make('):helper.index('# Shorten the front cloth')]
exec(helper.replace('SM_Walker','SM_Traveller').replace("if name == 'Torso':","if False:"))
coat=body.split('# Undercoat and cutaway surcoat')[1].split('# Ridged breastplate')[0]
coat=coat[coat.index('def coat'):].replace('.173,0,0,.333,.222','.68,0,0,.239,.204').replace('.53,0,0,.267,.192','.83,0,0,.222,.184')
coat=coat.replace('.55*max','.134*max').replace('.058*sin(27*a)+.057*sin(34*a)','.009*sin(27*a)')
coat+=body[body.index('def scarf'):body.index('# Cowl')]
coat+="""
# Cross-body harness, strapped pouch and seam stitching
for t in range(2):
    cord(boot,[(.14-.295*i/24,-.148-.021*sin(i/24*pi)+.008*t,1.43-.32*i/24+.015*t) for i in range(25)],.016)
loft(boot,[(.91,-.129,-.105,.06,.031),(.94,-.129,-.105,.086,.064),(1.06,-.129,-.11,.075,.053),(1.09,-.129,-.11,.063,.032)],.006)
ring(brass,-.128,-.17,1.01,.013,.015,.004,12)
"""
make('Coat',coat,(0,0,.923))
hood=body[body.index('def hood'):body.index("cowl.modifiers.new")]+"""
cowl.modifiers.new('Lining','SOLIDIFY').thickness=.006
loft(black,[(1.473,0,-.053,.065,.075),(1.535,0,-.08,.079,.095),(1.67,0,-.05,.094,.119),(1.763,0,-.047,.078,.088)],.002)
loft(cloth,[(1.455,0,0,.106,.098),(1.536,0,-.053,.109,.131),(1.615,0,-.067,.089,.123)],.004,lambda a,u,z,g:(z+.016*sin(3*a+u*6),g))
cord(boot,[hood(i*tau/64,0) for i in range(64)],.004,True)
"""
make('Cowl',hood,(0,0,1.498))
for side,key in ((-1,'A'),(1,'B')):
    env.update(s=side)
    make('Sleeve'+key,"""
loft(cloth,[(1.132,.243*s,0,.047,.056),(1.17,.242*s,0,.062,.066),(1.24,.237*s,0,.064,.077),(1.41,.202*s,0,.076,.091),(1.469,.182*s,0,.047,.066),(1.49,.179*s,0,.016,.031)],.005,lambda a,u,z,g:(z,g+.004*sin(80*z+2*a)),N=24,H=20)
""",(.194*side,0,1.417))
    make('Glove'+key,"""
loft(cloth,[(.938,0,0,.033,.037),(1.018,0,0,.043,.053),(1.102,0,0,.054,.056),(1.178,0,0,.056,.055),(1.214,0,0,.022,.026)],.004)
for z,r in [(.953,.043),(1.028,.054)]:
    loft(boot,[(z,0,0,r,r+.006),(z+.027,0,0,r+.003,r+.008)],.001,H=2)
loft(boot,[(.858,0,0,.024,.033),(.916,0,0,.032,.05),(.98,0,0,.034,.04)],.002)
for i in range(4):
    y=(i-1.5)*.018
    tube(boot,[(0,y,.889),(-.004*s,y,.841),(-.024*s,y,.81+.008*abs(i-1))],[.012,.011,.008])
tube(boot,[(-.016*s,-.027,.934),(-.033*s,-.046,.903),(-.039*s,-.038,.878)],[.019,.016,.011])
""",(0,0,1.166))
bpy.ops.wm.save_as_mainfile(filepath=str(folder/'Travellers.blend'),compress=True)
