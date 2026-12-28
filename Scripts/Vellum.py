"""Original procedural interface art. Run with Python, numpy and Pillow. No external imagery."""
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
from math import sin,cos,tau
import random
root=Path(__file__).resolve().parents[1]/'Content'/'Vellum'
root.mkdir(parents=True,exist_ok=True)
random.seed(38)
rng=np.random.default_rng(817)
def save(im,name):
    im.save(root/(name+'.png'),optimize=True)
def noise(n,w):
    return np.asarray(Image.fromarray(rng.normal(size=(w,w)).astype('f')).resize((n,n),Image.Resampling.BICUBIC))
def rgba(v,a):
    return Image.fromarray(np.clip(np.dstack([v,a]),0,255).astype('uint8'))
def shade(c,m):
    return np.array(c)*m[...,None]
N=512
y,x=(np.mgrid[0:N,0:N]+.5)*2/N-1
r=np.hypot(x,y)
f=noise(N,6)*.38+noise(N,15)*.28+noise(N,35)*.18+noise(N,77)*.11+noise(N,255)*.08
fleck=noise(N,N)
save(rgba(shade((25,29,34),.98+f*.21+fleck*.091+(.6-r)*.34)+shade((8,5,3),np.maximum(0,f-.45)),255+0*x),'Hide')
# A slightly asymmetric bevel lights the top left of the stamped ornament.
G='#c09858'
def metal(im,name):
    a=np.array(im,dtype=float)/255
    bump=np.asarray(im.filter(ImageFilter.GaussianBlur(1.65)),dtype=float)/255
    dy,dx=np.gradient(bump)
    m=np.clip(.79+f*.24+fleck*.061+(dy+dx*.6)*3.4-y*.13,.14,1.52)
    rgb=shade((191,148,87),m)+shade((25,31,37),np.maximum(0,m-1)*2)
    save(rgba(rgb,a*255),name)
def circle(t,rad,x=256,y=256):
    return x-rad,y-rad,x+rad,y+rad
def p(rad,t):
    return (256+cos(t)*rad,256+sin(t)*rad)
for ring in ['Rim','Seal','Corner','Socket','Line']:
    im=Image.new('L',(512,512))
    d=ImageDraw.Draw(im)
    def stroke(pts,w=3,v=255):d.line(pts,v,w,joint='curve')
    if ring in ('Rim','Seal'):
        for k,w in [(181,4),(190,12),(202,3),(208,3)] if ring=='Rim' else [(67,9),(81,3),(138,4),(149,3),(183,3)]:
            d.ellipse(circle(0,k),outline=255,width=w)
        count=24 if ring=='Rim' else 16
        for i in range(count):
            t=i*tau/count
            def arm(pt,w=3):stroke([p(a,t+b*tau/count) for a,b in pt],w)
            if ring=='Rim':
                k=[254,219,227,219,235,219][i%6]
                arm([(206,-.49),(k-9,-.18),(k,0),(k-9,.18),(206,.49)],4)
                arm([(178,-.42),(192,0),(178,.42)],3)
                if i%3==0:
                    arm([(184,-.51),(215,0),(184,.51)],7)
                    d.ellipse(circle(0,6,*p(206,t)),fill=255)
            else:
                arm([(82,-.32),(145,0),(82,.32)],4)
                arm([(150,-.5),(173,0),(150,.5)])
                arm([(158,0),(246 if i%4==0 else 209,0)],6)
                arm([(169,-.37),(233 if i%4==0 else 193,0),(169,.37)],3)
                d.ellipse(circle(0,4,*p(138,t)),fill=255)
    if ring=='Corner':
        for rot in range(2):
            def vine(pts,w):stroke([(b,a) if rot else (a,b) for a,b in pts],w)
            vine([(0,507),(0,0),(507,0)],13)
            vine([(25,465),(25,132),(132,25),(465,25)],5)
            vine([(51,383),(76,189),(145,108),(328,48),(249,54),(157,73),(78,143),(51,383)],7)
            vine([(8,375),(33,336),(66,251),(80,195),(140,153),(115,198),(65,255),(8,375)],5)
            vine([(8,12),(12,88),(62,56),(111,109),(54,66),(44,35),(8,12)],8)
            vine([(25,500),(48,408),(25,353),(9,408),(25,500)],6)
            vine([(94,255),(123,191),(195,126),(261,91),(196,154),(94,255)],5)
        d.polygon([(44,64),(64,44),(158,158)],fill=255)
    if ring=='Socket':
        for inset,w in [(9,7),(24,14),(46,4)]:
            l=inset;h=511-l;k=35
            stroke([(l+k,l),(h-k,l),(h,l+k),(h,h-k),(h-k,h),(l+k,h),(l,h-k),(l,l+k),(l+k,l)],w)
        for i in range(4):
            d.polygon([(5,5),(159,5),(71,32),(31,72),(5,158)],255)
            stroke([(22,22),(100,100),(44,83),(81,44),(22,22)],6)
            im=im.transpose(Image.Transpose.ROTATE_90);d=ImageDraw.Draw(im)
    if ring=='Line':
        d.rectangle((0,236,512,276),fill=204)
        stroke([(0,256),(202,256),(256,13),(310,256),(512,256)],12)
        stroke([(0,256),(202,256),(256,499),(310,256),(512,256)],12)
        d.polygon([(232,256),(256,116),(280,256),(256,395)],fill=255)
        for sign in [-1,1]:
            stroke([(256+sign*93,256),(256+sign*70,168),(256+sign*48,256),(256+sign*70,344),(256+sign*93,256)],8)
    metal(im,ring)
for key,dark,col,light in [
        ('Blood',(22,4,13),(164,12,28),(255,99,46)),
        ('Azure',(3,11,28),(11,77,148),(75,197,245)),
        ('Glass',(7,9,13),(16,21,24),(56,49,36))]:
    wisps=np.cos(17*y+2.6*np.sin(x*6+y*3)+f*3.8)
    core=np.clip((1-r**3)*(.92+.34*y+.19*wisps+.31*f),0,1.5)
    rim=np.exp(-((r-.893)/.066)**2)*.5
    fire=np.clip((core-.86)*.73+rim+np.exp(-((r-.66)/.16)**2)*np.maximum(y,0),0,1)
    v=shade(dark,1-core)+shade(col,core)+shade(light,fire)
    glare=np.exp(-((r-.784)/.054)**2-((x+.39)/.36)**2)*(y<0)*.62+np.exp(-((x+.55)**2+(y+.51)**2)/.006)*.8
    v+=shade((223,226,219),glare)
    save(rgba(v,255*(r<=.998)),key)
# Painted ability sigils and inventory illustrations, in local 256-unit coordinates.
for name,color in [('Void',(172,109,255)),('Soul',(122,220,238)),('Dodge',(225,184,103)),('Bag',(190,129,61)),('Tonic',(242,53,55)),('Phial',(48,173,247)),('Conduit',(106,208,226)),('Lock',(189,159,117)),('Coin',(229,165,72)),('Quill',(207,181,127)),('Stag',(240,196,121))]:
    v=shade((11,12,17),1+.18*f)+shade(color,np.maximum(0,.52-r*.48+f*.1)*(.82 if name!='Lock' else .13))
    im=rgba(v,255+0*x)
    d=ImageDraw.Draw(im)
    ivory=(255,238,192);ink=(24,19,22)
    def pts(coords):return [(xx*2,yy*2) for xx,yy in coords]
    def line(coords,w=3,c=ivory):d.line(pts(coords),c,2*w,joint='curve')
    def poly(coords,c):d.polygon(pts(coords),c)
    def oval(xx,yy,a,b,c,o=None,w=1):d.ellipse(((xx-a)*2,(yy-b)*2,(xx+a)*2,(yy+b)*2),fill=c,outline=o,width=w*2)
    if name in ('Void','Soul'):
        for j in range(24):
            a=random.random()*tau
            if name=='Void':path=[p(68+i*9,a+i*.069+random.uniform(-.04,.04)) for i in range(random.randint(9,29))]
            else:
                xx=random.randint(-65,65)
                path=[(260+xx+21*sin(i*.24+a)+.15*i*i,354-i*12) for i in range(random.randint(11,27))]
            d.line(path,color,random.randint(1,8))
            d.line(path,ivory,2)
        if name=='Void':
            oval(128,128,50,52,ink,color,7)
            oval(128,128,45,49,(10,4,19),(244,197,255),4)
            d.arc((119,117,393,395),192,327,ivory,width=8)
        else:
            poly([(129,49),(165,128),(129,207),(94,128)],ivory)
            poly([(129,70),(154,128),(129,188),(105,128)],color)
            line([(114,194),(71,133),(95,100)],5)
    if name in ('Tonic','Phial'):
        oval(128,147,61,67,ink,(231,191,115),4)
        oval(128,149,52,56,color)
        poly([(80,110),(102,89),(107,67),(150,67),(158,96),(176,114)],ink)
        line([(78,128),(103,116),(149,128),(176,119)],4)
        oval(96,150,5,12,ivory);oval(139,174,4,4,ivory)
        poly([(97,57),(106,37),(150,37),(158,57),(153,79),(105,79)],(171,110,46))
        for v1 in [44,60,75]:line([(97,v1),(160,v1)],4)
        line([(76,109),(128,198),(180,109)],4,(253,185,65))
    if name=='Conduit':
        for w,c in [(23,ink),(17,(211,152,71)),(9,(68,40,28))]:line([(47,207),(162,92)],w,c)
        for i in range(4):line([(56+i*19,175-i*19),(79+i*19,198-i*19)],5)
        line([(92,88),(128,126),(167,161)],10,(237,166,78))
        line([(115,82),(140,117),(176,134),(206,51),(115,82)],6)
        poly([(137,86),(199,56),(165,118)],color)
        line([(151,92),(191,66),(171,98)],4)
    if name=='Bag':
        poly([(91,71),(95,40),(157,40),(166,71)],ink)
        line([(91,71),(95,40),(157,40),(166,71)],7)
        poly([(48,72),(199,72),(212,190),(187,207),(62,207),(45,187)],(143,76,36))
        line([(48,72),(199,72),(212,190),(187,207),(62,207),(45,187),(48,72)],5)
        line([(50,99),(124,140),(200,99)],8)
        for xpos in [82,171]:line([(xpos,68),(xpos,195)],13,ink);line([(xpos,73),(xpos,188)],4,color)
        oval(126,143,16,17,ink,ivory,6)
    if name=='Dodge':
        for i in range(3):
            xx=54+i*44
            poly([(xx,65),(xx+65,125),(xx-9,201),(xx+32,125)],color if i<2 else ivory)
    if name=='Lock':
        d.arc((184,124,328,340),160,380,color,width=16)
        poly([(78,114),(178,114),(178,181),(128,204),(78,181)],color)
        oval(128,148,11,14,ink);line([(128,148),(128,178)],7,ink)
    if name=='Coin':
        for radius in [81,72,62]:oval(128,128,radius,radius,ink,color,5)
        line([(128,69),(167,128),(128,187),(89,128),(128,69)],7)
        line([(128,88),(128,164)],6,color)
    if name=='Quill':
        poly([(60,187),(81,115),(159,42),(213,36),(195,111),(131,164)],color)
        line([(40,218),(195,55)],5)
        for i in range(5):line([(90+i*21,168-i*21),(145+i*21,151-i*21)],4,ink)
    if name=='Stag':
        for k in [-1,1]:
            for path in [[(0,207),(23,147),(20,119),(68,93),(92,41)],[(65,94),(52,62),(60,27)],[(23,120),(33,81),(23,49)],[(82,63),(106,61)],[(24,130),(65,121),(36,149)],[(4,160),(14,147)]]:
                line([(128+k*a,b) for a,b in path],6,color)
    if name in ('Void','Soul'):
        im=Image.blend(im,im.filter(ImageFilter.GaussianBlur(7)),.29)
    save(im.resize((192,192),Image.Resampling.LANCZOS),name)
print('Vellum',len(list(root.glob('*.png'))))
