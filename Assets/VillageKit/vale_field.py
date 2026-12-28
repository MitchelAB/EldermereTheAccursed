"""Provisional terrain in metres. Positive X is downhill from the arch."""
from math import sin,cos,exp,hypot
def path(x):
    return 9*sin(x*.056)-4*sin(x*.125)
def natural(x,y):
    hills=2.4*sin(x*.076+y*.068)+1.8*cos(y*.105-x*.041)+.5*sin(.23*y+.31*x)
    hills+=8*exp(-((x-54)**2+(abs(y)-34)**2)/480)
    hills+=21*exp(-((x-142)**2+(y-22)**2)/1420)
    hills-=13*exp(-((x-90)**2+(y+38)**2)/960)
    hills+=max(0,abs(y)-68)*.52+max(0,x-172)*.58
    fade=min(1,max(0,(x-2)/22))
    return -min(15,max(0,x-3)*.163)+fade*hills+min(1,abs(y)/22)**2*max(0,1-x/28)*8

# Shared metres for the Blender lattice and Unreal placements. Include a
# metre of clearance beyond the footprint for interpolation between samples.
crofts=((88,39,1),(99,52,1.2),(112,38,1),(74,46,1))
keep=(143,22)
keep_base=natural(*keep)-6
def grade(distance,width):
    t=min(1,max(0,distance/width))
    return 1-t*t*(3-2*t)
def height(x,y):
    z=natural(x,y)
    # Retain the hill within the walls, building up only the unsupported skirts.
    edge=max(abs(x-keep[0])-21.5,abs(y-keep[1])-34)
    z+=max(0,keep_base+.38-z)*grade(edge,10)
    for i,(cx,cy,s) in enumerate(crofts):
        dx,dy=x-cx,y-cy
        if abs(dx)>11 or abs(dy)>11:continue
        a=(-80+12*i)*.017453292519943295
        u,v=dx*cos(a)+dy*sin(a),dy*cos(a)-dx*sin(a)
        edge=max(abs(u)-4.04*s,abs(v)-3.29*s)-1.42
        z+=(natural(cx,cy)-z)*grade(edge,2.4)
    return z
