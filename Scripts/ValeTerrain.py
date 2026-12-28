"""Shared study coordinates in metres, +Y right, before FBX axis conversion."""
import math
from math import sin, cos, hypot, exp, radians

def centre(x):return 3.6*sin(.26*x)+.13*x
def spur(y):return -3+1.55*sin(.33*y)
def dist(x,y):
    return min(abs(y-centre(x))/math.sqrt(1+(.936*cos(.26*x)+.13)**2),abs(x-spur(y))*1.35 if y>-6 else 200)
def sat(t):return min(1,max(0,t))
def land(x,y):
    road=sat((dist(x,y)-1.25)*.3)
    return (.078*x+.47*sin(.17*x+.2*y)+.51*cos(.22*y)-.22*cos(.24*x-.28*y)
        +3.9*sat((x-13)*.06)+road*(.71*sin(.43*x+.06*y)*cos(.42*y)+.27*sin(.68*y-.4*x)+.11*cos(1.34*x+1.21*y))
        +2.9*exp(-((x-35)**2+(y-9)**2)*.033)+max(abs(y)-21,0)*.25)
buildings=[('Byre',-12,3,77),('Hall',1.93,7.87,95),('Byre',9.1,11.3,73),('Hall',7.4,-5.8,163),('Byre',-9.4,-11,244)]
pads=[(x,y,land(x,y)) for _,x,y,_ in buildings]
def ground(x,y):
    z=land(x,y)
    for a,b,h in pads:
        f=sat((hypot(x-a,y-b)-3.45)/2.45)
        z=z*f+h*(1-f)
    return z

def rot(x,y,yaw,a,b):
    t=radians(yaw)
    return x+a*cos(t)-b*sin(t),y+a*sin(t)+b*cos(t)

# Interpolate the diagonal used by Fold inside the walkable boundary.
def on_fold(x,y):
    a=math.floor(x*2)*.5; b=math.floor(y*2)*.5
    u=2*(x-a);v=2*(y-b)
    return (ground(a,b)*(1-max(u,v))+ground(a+.5,b+.5)*min(u,v)
            +ground(a+.5,b)*max(u-v,0)+ground(a,b+.5)*max(v-u,0))

def from_lane(t, offset):
    theta=math.atan(.936*cos(.26*t)+.13)
    return rot(t,centre(t),math.degrees(theta),0,offset)

def clearance(x,y,walls):
    """Distance to the nearest oriented collision footprint, zero inside."""
    return min(hypot(max(0,abs(i)-w/2),max(0,abs(j)-d/2))
               for a,b,h,w,d,z,t in walls for i,j in [rot(0,0,-t,x-a,y-b)])
