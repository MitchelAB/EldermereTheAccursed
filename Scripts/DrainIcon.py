"""Original 0.2.2 enamel icon, run with numpy and Pillow alongside Vellum.py."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
import numpy as np
from math import sin, cos, pi
n=512
Y,X=(np.mgrid[:n,:n]-256)/230
R=np.hypot(X,Y)
f=np.random.default_rng(810).normal(0,1,(n,n))
swirl=np.sin(16*np.arctan2(Y,X)+13*R+.4*f)
light=np.exp(-3*R**2)
im=Image.fromarray(np.clip(np.dstack([19+73*light+6*swirl,8+7*light,19+24*light])+f[:,:,None]*3,0,255).astype('uint8')).convert('RGBA')
d=ImageDraw.Draw(im)
# Twisted gilt streams fold towards a garnet centre.
for sign in (-1,1):
    for k in range(5):
        path=[]
        for j in range(201):
            t=j/200
            a=(-.84+3.8*t+.21*k)*sign
            r=229*(1-.72*t)-6*k
            path.append((256+sign*r*cos(a),252+r*sin(a)))
        d.line(path,[(199,54,55),(241,160,84),(121,18,28),(230,82,53),(255,192,103)][k],width=[7,4,14,3,2][k])
        for i in [17,83,179]:
            x,y=path[i]
            d.polygon([(x,y-9),(x+4,y),(x,y+9),(x-4,y)],(255,203,123))
for k in range(84):
    t=k/84
    curve=[(256+(113-90*t)*sin(i*pi/130)*(1-.48*cos(i*pi/130)),250-(159-124*t)*cos(i*pi/130)-47*cos(i*pi/130)**4+24*t) for i in range(260)]
    d.polygon(curve,(255,215,123) if k<5 else (int(126+111*t),int(6+34*t),int(23+25*t)))
d.polygon([(257,139),(269,266),(299,306),(260,349),(227,313),(248,267)],(255,175,113))
d.line([(179,297),(185,332),(214,359),(236,368)],(255,215,176),8)
im.resize((256,256),Image.Resampling.LANCZOS).save(Path(__file__).resolve().parents[1]/'Content/Vellum/Drain.png')
