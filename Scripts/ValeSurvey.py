"""Static top-down drawing of actual Valemere placements and measured Unreal stops."""
import json, math, re, sys
from pathlib import Path
from ValeTerrain import centre, spur, on_fold, from_lane
from ValeDressing import placements, base, kit, project
green='--green' in sys.argv
if green:
    from ValeGreenLayout import door,well,fx,fy,ft,old_fence,lamp
run='GreenDetails' if green else 'RoadsideWalk'
log=(project/'Saved/Logs'/(run+'.log')).read_text(encoding='utf8',errors='replace')
points=re.findall(r'TRIAL Vale stop (\d+) X=([.\d-]+) Y=([.\d-]+) Z=([.\d-]+)',log)
count=29 if green else 21
assert [int(p[0]) for p in points]==list(range(count)) and f'TRIAL PASS Vale {count} stops' in log
dest=project/'Saved/Review'/('Green' if green else 'Roadside')
dest.mkdir(exist_ok=True,parents=True)
svg=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1080 608"><rect width="1080" height="608" fill="#1c2424"/>',
     '<g transform="translate(320 263) scale(21)">']
def path(pts,ink,w):
    coords=' '.join(f'{x:.2f},{y:.2f}' for x,y in pts)
    svg.append(f'<polyline points="{coords}" fill="none" stroke="{ink}" stroke-width="{w}" stroke-linecap="round"/>')
def circle(x,y,r,ink):
    svg.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="{r}" fill="{ink}"/>')
# Contours at 0.5 m intervals. Read from the same terrain triangles as the prop feet.
z={(x,y):on_fold(x*.5,y*.5) for x in range(-32,75) for y in range(-27,33)}
for (i,j),h in z.items():
    if i==74 or j==32:continue
    seq=[(i,j),(i+1,j),(i+1,j+1),(i,j+1),(i,j)]
    vs=[z[p] for p in seq]
    for step in range(math.ceil(min(vs)*2),math.ceil(max(vs)*2)):
        hits=[]
        for a,b in zip(seq,seq[1:]):
            if (z[a]>step/2)==(z[b]>step/2):continue
            t=(step/2-z[a])/(z[b]-z[a])
            hits.append(tuple((a[k]+t*(b[k]-a[k]))*.5 for k in (0,1)))
        for k in range(0,len(hits),2):path(hits[k:k+2],'#404a42' if step%2 else '#4b564a',.035)
road=[(x/10,centre(x/10)) for x in range(-162,306)]
side=[(spur(y/10),y/10) for y in range(-50,165)]
for pts,w in ((road,2.45),(side,1.64)):
    path(pts,'#665849',w)
    path(pts,'#877359',w*.76)
if green:
    path([door(d/10,max(d/10-4.71,0)**2*.118) for d in range(31,68)],'#9c866a',1.18)
    circle(*well[1:3],1.91,'#746c5d')
    circle(*well[1:3],1,'#463b2f')
for key,x,y,z,yaw,scale,fade in base['sites']:
    if green and key=='Hurdle' and x==old_fence[1]:x,y,yaw=fx,fy,ft
    if not (-17<x<39 and -14<y<19):continue
    if key.startswith(('Fir','Thorn')):
        circle(x,y,round(.92*scale,2),'#303f38')
        circle(x,y,round(.53*scale,2),'#435246')
    elif key=='Crag':circle(x,y,round(.84*scale,2),'#515652')
    elif key in ('Beacon','Well','Casks'):circle(x,y,.18 if key=='Beacon' else .45,'#e6b275' if key=='Beacon' else '#b0875f')
    elif key in ('Hall','Byre','Crypt','Ruin','Hurdle'):
        w,h={'Hall':(6.4,5.24),'Byre':(4.8,4.25),'Crypt':(2.5,10),'Ruin':(1.6,10),'Hurdle':(3,.15)}[key]
        svg.append(f'<g transform="translate({x} {y}) rotate({yaw})"><rect x="{-w/2}" y="{-h/2}" width="{w}" height="{h}" fill="#493d33" stroke="#a28763" stroke-width=".07"/>')
        path([(-w/2,0),(w/2,0)],'#b18a61',.07)
        if key in ('Crypt','Ruin'):
            path([(-w/2,0),(w/2,0)],'#795e41' if key=='Crypt' else '#877359',2)
        svg.append('</g>')
for n,x,y,z in points:
    circle(float(x)/100,float(y)/100,.126,'#b8e8db')
features=placements
if green:
    features=[('Hurdle',fx,fy,0,ft,None),('Well',*well[1:5],None),('Beacon',*lamp[1:5],None)]
    kit=base['parts']
for n,(key,x,y,z,a,box) in enumerate(features,1):
    w,h,_=kit[key]['size']
    svg.append(f'<g transform="translate({x} {y}) rotate({a})"><rect x="{-w/2}" y="{-h/2}" width="{w}" height="{h}" fill="#a6633d" stroke="#f9d899" stroke-width=".08"/></g>')
    if green:
        path([(x,y),(x+.6,y-2.6)],'#ffe0a3',.05)
        x+=1.5
        y-=1.1
    else:path([(x,y),(x-.9,y-1.5)],'#ffe0a3',.05)
    circle(x-.9,y-1.5,.56,'#f4d18c')
    svg.append(f'<text x="{x-.9}" y="{y-1.24}" text-anchor="middle" font-family="Georgia" font-size=".77" fill="#261b13">{n}</text>')
svg.append('</g><rect y="551" width="1080" height="57" fill="#111a1a"/>')
for x,s,c in [(27,'1    Handcart','#f4d18c'),(215,'2    Waypost','#f4d18c'),(402,'3    Broken wheel','#f4d18c'),(642,'●   Walk stops','#b8e8db'),(851,'0.5 m contours','#a7b6a6')]:
    if green:s={27:'1    Wattle fence',215:'2    Well',402:'3    Lantern'}.get(x,s)
    svg.append(f'<text x="{x}" y="586" font-family="Georgia" font-size="21" fill="{c}">{s}</text>')
svg.append('</svg>')
(dest/'Plan.svg').write_text('\n'.join(svg),encoding='utf8')
print('SURVEY PASS',len(points),'stops')
