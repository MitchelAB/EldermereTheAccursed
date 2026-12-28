"""Draw the design plan in metres, optionally overlay actual packaged traversal stops."""
import math
import re
import sys
from pathlib import Path
from math import sin, cos, hypot

root = Path(__file__).resolve().parents[1]
source = (root / 'Source/EldermereTheAccursed/Private/ValeMarch.cpp').read_text()
sites = re.findall(r'\{(-?\d+),(-?\d+),(-?\d+),(true|false)\}', source.split('constexpr FSite Sites[]=')[1].split('};')[0])
def ease(a,b,t):
    q = max(0,min(1,(t-a)/(b-a)))
    return q*q*(3-2*q)
def lane(x):
    t = ease(31,56,abs(x))
    return (1-t)*(3.6*sin(.26*x)+.13*x)+t*(14*sin(.029*x)+.086*x)
def spur(y):
    t = ease(24,55,abs(y))
    return (1-t)*(-3+1.55*sin(.33*y))+t*(-13+12*sin(.039*y))
def river(y):
    return 156+13*sin(.029*y)+4*sin(.057*y)
def ring(x):
    return 230+18*sin(.026*x)
out = ['<svg xmlns="http://www.w3.org/2000/svg" width="1220" height="1370" viewBox="0 0 1220 1370">',
       '<rect width="1220" height="1370" fill="#10191a"/>']
def text(x,y,words,size=19,c='#e4d7ac'):
    out.append(f'<text x="{x}" y="{y}" fill="{c}" font-size="{size}" font-family="Georgia,serif">{words}</text>')
text(100,64,'ELDERMERE    /    THE ACCURSED                                        VAL EMERE     •     STUDY    02'.replace('VAL EMERE','VALEMERE'),19)
text(100,126,'The roads beyond the crypt',48)
text(100,160,'Provisional layout    ·    1,000 × 1,000 metres    ·    north up    ·    100 m grid    ·    not a campaign map',20)
out.append('<g transform="translate(610 700)"><rect x="-500" y="-500" width="1000" height="1000" fill="#25282a" stroke="#bf9d67" stroke-width="2"/>')
# Tonal bands indicate broad woodland and elevation trends, not individual trees.
for y in range(-476,476,7):
    for x in range(-476,476,7):
        grove=.5+.22*sin(.043*x+.017*y)+.25*cos(.058*y-.021*x)+.17*cos(.126*x+.074*y)
        h=8.7*sin(.018*x+.007*y)*cos(.022*y)+5*sin(.024*y-.01*x)+2.4*cos(.048*x+.033*y)
        rgb=(48,72,61) if grove>.52 else (93,96,69)
        shade=''.join(f'{int(v+h):02x}' for v in rgb)
        out.append(f'<path fill="#{shade}" d="M{y},{-x}h7v-7h-7Z"/>')
def trace(seq,col,width):
    coords=' '.join(f'{y:.1f},{-x:.1f}' for x,y in seq)
    out.append(f'<polyline fill="none" stroke="{col}" stroke-width="{width}" points="{coords}"/>')
for v in range(-400,401,100):
    trace([(-500,v),(500,v)],'#a4ab8e',.45)
    trace([(v,-500),(v,500)],'#a4ab8e',.45)
r=range(-475,476,2)
trace([(river(y),y) for y in r],'#65969d',11)
for road in (lane,ring,lambda x:-ring(x)):
    trace([(x,road(x)) for x in r],'#cda96f',3.2)
    y=road(156)
    for i in range(12):y=road(river(y))
    trace([(river(y)-9,y),(river(y)+9,y)],'#fff4d1',6)
for road in (spur,lambda y:-211+14*sin(.028*y),lambda y:304-21*sin(.025*y)):
    trace([(road(y),y) for y in r],'#cda96f',2.7)
trace([(-126+102*cos(t*.04),103+102*sin(t*.04)) for t in range(159)],'#cda96f',2)
for x,y,a,farm in sites:
    k=f'translate({int(y)} {-int(x)})'
    if farm=='true':
        out.append(f'<path transform="{k}" d="M-7,6V-1L0,-8L7,-1V6Z" fill="#fac97c" stroke="#382d22" stroke-width="2"/>')
    else:
        out.append(f'<path transform="{k}" d="M-6,7V-7H-3V-4H3V-7H6V7Z" fill="#c4c7b8" stroke="#242726" stroke-width="2"/>')
log=Path(sys.argv[2]) if len(sys.argv)>2 else None
if log:
    for x,y in re.findall(r'MARCH stop \d+ at X=([-\d.]+) Y=([-\d.]+)',log.read_text(errors='replace')):
        out.append(f'<circle cx="{float(y)/100:.1f}" cy="{-float(x)/100:.1f}" r="3.3" fill="#ccfcff" stroke="#184245"/>')
out.append('<circle cx="4" cy="-8" r="10" fill="#d2a540" stroke="#fff4d1" stroke-width="3"/><path d="M-2,-31l9,-9 9,9 -9,9Z" fill="#18121e" stroke="#c69bbc" stroke-width="2"/>')
text(25,-32,'Crypt',18,'white')
text(25,-4,'First settlement',18,'white')
out.append('</g>')
text(110,1246,'Gold roads    /    Ivory crossings    /    Pale ruins    /    Ochre farmsteads    /    Blue river',21)
text(110,1286,'Dark green indicates denser woodland. The outer ridge bounds the walkable basin.',19,'#b6c5b8')
if log:text(110,1322,'Cyan dots mark sampled stops from the packaged walk. Other roads are shown for orientation.',18,'#b9eef2')
out.append('</svg>')
Path(sys.argv[1]).write_text('\n'.join(out),encoding='utf8')
