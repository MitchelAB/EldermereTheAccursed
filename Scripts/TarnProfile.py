"""Provisional eastward extension of the test walk, metres. No campaign coordinates."""
from math import sin, cos, hypot, exp, floor
import HighlandProfile as base

route = base.route
WATER = -6.0

def height(x, y):
    if x <= 112:
        return base.height(x, y)
    d = abs(y-route(x))
    fade = base.smooth((x-112)/26)
    track = .038*sin(1.9*x+y*.32)+.018*cos(1.5*y-x)
    grade = base.profile(x) - .048*(x-112)*fade - 4.5*base.smooth((x-155)/64)
    grade += 7.0*base.smooth((x-270)/70)
    stone = abs(sin(.21*x-.12*y)+.38*cos(.42*x+.17*y))
    folds = 4*sin(.067*x+.037*y)+2*cos(.14*y-.031*x)+stone*1.4
    high = base.smooth((d-5)/62)*(22+folds+10*cos(.04*x+.028*y))
    rampart = 44*base.smooth((max(x-256,abs(y))-112)/48)
    bank = base.smooth((d-2.6)/10)
    land = grade+track+bank*(folds*.33+high)+rampart
    # Carve a sheltered tarn north of the road. Leave an elevated rocky island.
    basin = hypot((x-233)/112, (y-68)/64)+.023*folds
    shelf = base.smooth((1.2-basin)/.55)*base.smooth((d-4)/23)
    island = 21*exp(-((x-244)/19)**2-((y-67)/14)**2)
    land += shelf*(-15+.45*folds+island-land)
    return land if x>=138 else (1-fade)*(base.height(x,y)-42*base.smooth((x-112)/48))+fade*land

def surface(x,y):
    a,b=floor(x),floor(y)
    u,v=x-a,y-b
    return (height(a,b)*(1-u)*(1-v)+height(a+1,b)*u*(1-v)+
            height(a,b+1)*(1-u)*v+height(a+1,b+1)*u*v)
