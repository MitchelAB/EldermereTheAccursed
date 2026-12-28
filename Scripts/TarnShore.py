"""Metre grid for the two Tarn demos. Leave the original basin and island intact."""
from functools import lru_cache
from math import floor, sin, cos, hypot
from TarnProfile import height, route, WATER
from HighlandProfile import smooth

# Widen the foot of the bank with fill, keeping the road crest and masonry clear.
@lru_cache(None)
def shoreline():
    rows,ends={},{}
    for y in range(-10,66):
        for x in range(140,321):
            z=height(x,y)
            if y>=route(x)+6:
                grade=.58+.045*sin(.23*x+.25*y)+.025*cos(.57*y)
                z=max(z,rows.get((x,y-1),-50)-grade)
            rows[x,y]=z
        for xs,step in ((range(141,321),1),(range(319,139,-1),-1)):
            for x in xs:
                if y>=route(x)+6:
                    rows[x,y]=max(rows[x,y],rows[x-step,y]-.46)
        for x in range(140,321):
            if y>route(x)+6 and rows[x,y]<WATER+.65:
                ends.setdefault(x,y)
    return rows,ends


def bank(x,y):
    raw=height(x,y)
    if x<141 or x>319 or y<route(x)+6 or y>=66:
        return raw
    rows,ends=shoreline()
    if x not in ends:
        return raw
    width=smooth((x-141)/15)*smooth((319-x)/19)*smooth((abs(x-242)-2.6)/5)
    top=rows[x,y]
    # Ease into a strand, then taper below the water. Leave the far island untouched.
    cut=max(0,WATER+.78-top)
    top+=cut*.86+.035*sin(x*1.71+y*.68)*min(1.,cut)
    fade=smooth((65-y)/6)*smooth((ends[x]+10-y)/4)
    return raw+width*fade*max(0,top-raw)


def surface(x,y):
    i,j=floor(x),floor(y)
    u,v=x-i,y-j
    return (bank(i,j)*(1-u)*(1-v)+bank(i+1,j)*u*(1-v)+bank(i,j+1)*(1-u)*v+bank(i+1,j+1)*u*v)


if __name__=="__main__":
    # Compare the same points on both profiles, including the old steep faces.
    # This is a slope estimate. Runtime movement checks are separate.
    sites=[]
    for x in range(156,300):
        if abs(x-242)<8: continue
        for y in range(round(route(x))+6,65):
            if height(x,y)<WATER+.40: break
            sites.append((x,y))
    for func in (height,bank):
        slopes=[]
        for x,y in sites:
            z=func(x,y)
            slopes.append(hypot(func(x+1,y)-z,func(x,y+1)-z))
        print(func.__name__,len(slopes),"over 45 degrees",sum(s>1 for s in slopes),"max rise/run",round(max(slopes),3))
