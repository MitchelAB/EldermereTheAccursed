"""Non-canon northern terrain sample. Coordinates are in metres, +X along the pass."""
from math import sin, cos, exp, floor, hypot, pi

SEED = 5731
LIMIT = 160


def smooth(x):
    t = min(1., max(0., x))
    return t*t*(3-2*t)


def route(x):
    t = x+112
    return 10*sin(t*.052) - 4*sin(t*.114)


def profile(x):
    t=x+112
    return 3.3*cos(.041*t)-3.3 + .048*t + 1.1*sin(.092*t)


def height(x,y):
    d=abs(y-route(x))
    hills=sin(x*.072+y*.085)+.58*cos(x*.15-y*.09)+.29*sin(y*.26+x*.19)
    rock=abs(sin(.19*x-.13*y)+.48*cos(.47*x+.16*y))+.22*sin(.74*x+y*.43)
    shoulders=smooth((d-2.4)/8.)
    rise=smooth((d-8)/60.)
    flank=10.5+8.5*cos(x*.048+y*.034)+5.6*sin(y*.067-x*.04)+hills*3.
    ridge=42*smooth((max(abs(x),abs(y))-112.)/48.)
    track=.038*sin(1.9*x+y*.32)+.018*cos(1.5*y-x)
    return profile(x)+track+shoulders*(.81*hills+.24*rock)+rise*(flank+rock*3)+ridge*(.9+.14*hills)


def surface(x,y):
    # Match the tessellated ground used by the art study.
    a,b=floor(x),floor(y)
    u,v=x-a,y-b
    return (height(a,b)*(1-u)*(1-v)+height(a+1,b)*u*(1-v)+
            height(a,b+1)*(1-u)*v+height(a+1,b+1)*u*v)
