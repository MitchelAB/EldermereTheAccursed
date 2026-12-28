"""Provisional Tarn shore stair. Local positive X runs downhill, metres."""
from pathlib import Path
import sys
import bpy

root = Path(__file__).resolve().parent
sys.path.insert(0, str(root.parent / "TarnSanctum"))
import generate_tarn as stone

stone.ROOT = root
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
bpy.context.scene.unit_settings.system = "METRIC"


def block(a,b,c,d,base,top,slot=0,wear=.007):
    def edge(x):
        return x + stone.rand(-wear,wear)
    stone.loft([[(edge(x),edge(y),z) for x,y in ((a,c),(b,c),(b,d),(a,d))]
                for z in (base,top)],slot)


def pier(x,y,z):
    for w,lo,hi in ((.348,0,.22),(.31,.22,.32),(.255,.32,1.07),
                    (.285,1.07,1.17),(.322,1.17,1.25),(.262,1.25,1.34)):
        block(x-w,x+w,y-w,y+w,z+lo,z+hi,1)
    stone.loft([[(x+i*w,y+j*w,z+h) for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))]
                for w,h in ((.257,1.34),(.069,1.68),(.04,1.71))],0)


def course(x,end,z,index,width):
    # Bonded sidewalls extend to the lake bed. Planar treads keep the walking line smooth.
    lower = max(-19.,z-1.35-max(0.,x-2.)*.91)
    block(x,end,-width,width,lower,z-.165,0,.003)
    seam = .29 if index%2 else -.32
    for l,r in ((-width,seam),(seam,width)):
        block(x,end,l+.004,r-.004,z-.18,z,1,.003)
    for sign in (-1,1):
        y=sign*(width-.19)
        block(x,end,y-.19,y+.19,z-.21,z+.36)
        block(x,end,y-.225,y+.225,z+.36,z+.46,1)


for i in range(3):
    course(.36*i,.36*(i+1),0,i,1.65)
for i in range(38):
    start = 1.08 + .36*i + (1.08 if i>=18 else 0)
    course(start,start+.36,-.18*(i+1),i,1.65)
for i in range(3):
    start = 7.56+.36*i
    course(start,start+.36,-3.24,i,1.65)
for i in range(8):
    start = 15.84+.53*i
    course(start,start+.53,-6.84,i,2.32)
for sign in (-1,1):
    for x,z in ((.52,0),(8.1,-3.24),(16.25,-6.84),(19.68,-6.84)):
        pier(x,sign*(1.46 if x<16 else 2.13),z+.38)
    for x,z in ((4.32,-1.44),(11.88,-4.68),(15.54,-6.48)):
        y=sign*1.7
        block(x-.32,x+.32,y-.32,y+.32,-min(19,x*1.4),z)
        block(x-.38,x+.38,y-.39,y+.39,z,z+.13,1)
# Low sill at the end of the landing.
for i in range(6):
    y = -1.92 + .64*i
    block(19.75,20.08,y,y+.64,-6.9,-6.38)
    block(19.72,20.11,y,y+.64,-6.38,-6.27,1)
obj = stone.finish("SM_TarnLanding",[("LandingWall",(.13,.125,.12)),("LandingCut",(.24,.23,.21))],True)
print("Landing triangles",len(obj.data.polygons),obj.dimensions)
bpy.ops.wm.save_as_mainfile(filepath=str(root/"TarnLanding.blend"))
