"""Original copperplate emblems. Regenerate using Python 3, NumPy and Pillow."""
import numpy as np
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
from math import cos,sin,pi
root=Path(__file__).resolve().parents[1]/'Content'/'Vellum'
n=512
rng=np.random.default_rng(239)
for key in 'Pulse Lance Hunger Vitality Hood Ring XP Talent Errand Skirmish Crossing Shop Relic Steps Corruption Hearth Hammer Clue'.split():
    im=Image.new('RGBA',(n,n))
    ink=ImageDraw.Draw(im)
    brass='#e1b369'; light='#fff3cb'; shade='#65402c';wine='#bf362b';purple='#ae85d5';blue='#99c4c8'
    def pts(l):return [(x*8,y*8) for x,y in zip(l[::2],l[1::2])]
    def path(l,c=brass,w=2):ink.line(pts(l),c,int(w*8),joint='curve')
    def poly(l,c=brass):ink.polygon(pts(l),fill=c)
    def ring(x,y,r,c=brass,w=2):ink.ellipse(((x-r)*8,(y-r)*8,(x+r)*8,(y+r)*8),outline=c,width=w*8)
    def gem(x,y,r,c):
        poly([x,y-r,x+r*.66,y,x,y+r,x-r*.66,y],c)
        poly([x,y-r,x,y,x-r*.66,y],light)
    if key=='Pulse':
        for r in [24,17,10]:
            ring(32,32,r,purple,3)
            path([32-r,32,33-r,24,40-r,17],light,1)
        gem(32,32,11,light)
    if key=='Lance':
        poly([6,57,26,30,23,25,59,5,38,43,37,36],wine)
        path([8,55,59,5,37,29,27,30],light)
        for x in [10,17,24]:gem(x,46-x,4,wine)
    if key in ('Hunger','Vitality'):
        for s in (-1,1):
            path([32,56,32+s*17,42,32+s*24,16,32+s*11,30],brass,3)
            path([32+s*17,42,32+s*25,35],light)
        if key=='Hunger':
            ring(32,26,14,purple,5)
            for i in range(9):
                a=i*.698
                path([32+13*cos(a),26+13*sin(a),32+8*cos(a+.68),26+8*sin(a+.68)],light)
        else:
            poly([32,47,17,22,23,12,32,19,41,12,47,22],wine)
            path([15,28,26,28,29,22,34,35,38,28,52,28],light)
    if key=='Hood':
        poly([5,56,14,41,18,19,31,5,44,12,51,41,59,55,38,60,32,48,24,59],shade)
        path([5,56,13,41,18,19,31,5,44,12,50,40,59,55],brass,3)
        poly([21,27,32,16,44,27,40,39,32,46,23,38],'#140f19')
        path([14,40,31,48,50,40,32,55,14,40],light)
        gem(32,51,5,wine)
    if key=='Ring':
        ring(32,36,21,brass,5);ring(32,36,16,shade)
        path([12,24,31,6,52,24],light);gem(32,16,13,blue)
    if key in ('XP','Talent','Corruption'):
        c={'XP':brass,'Talent':blue,'Corruption':wine}[key]
        for j in range(8):
            a=j*pi/4
            r=24 if j%2 else 30
            poly([32+(r*cos(a)),32+r*sin(a),32+10*cos(a-.34),32+10*sin(a-.34),32+10*cos(a+.34),32+10*sin(a+.34)],c)
        if key=='XP':ring(32,32,18,light)
        gem(32,32,13,c)
    if key=='Errand':
        path([18,57,18,9],light,3);gem(18,9,5,brass)
        poly([20,12,32,8,54,14,45,23,53,32,31,28,20,33],brass);gem(33,19,8,wine)
    if key in ('Hammer','Skirmish'):
        path([13,54,46,18],shade,6);path([11,52,44,16],brass)
        if key=='Hammer':poly([21,18,34,5,57,25,46,38],blue)
        else:
            for s in (-1,1):
                path([32-s*21,54,32+s*21,9],brass,4)
                poly([32+s*24,5,32+s*17,22,32+s*9,16],light)
                path([32-s*21,34,32-s*6,49],light,3)
    if key=='Crossing':
        for x,y in [(29,5),(16,20),(47,25)]:
            poly([x,y,x+13,y+19,x-13,y+19],brass)
            path([x-8,y+20,x-8,52,x+8,52,x+8,y+20],light)
            path([x,y+22,x,y+29],wine,3)
    if key=='Shop':
        path([11,28,11,54,53,54,53,28,11,28],brass,4)
        for i in range(6):
            x=8+i*8
            poly([x,30,x+4,35,x+8,30,x+8,11,x,11],wine if i%2 else light)
        path([12,44,54,44],brass,4)
    if key in ('Steps','Relic'):
        path([11,55,11,23,32,7,53,23,53,55],blue,5)
        if key=='Relic':gem(32,33,17,brass)
        else:
            for i in range(4):path([24-i*4,31+i*8,40+i*4,31+i*8],brass,4)
    if key=='Hearth':
        poly([30,57,13,46,10,24,22,33,31,5,41,24,50,17,54,38,45,53],wine)
        poly([30,56,21,39,32,23,41,41,39,52],brass)
    if key=='Clue':
        ring(27,26,17,light,4);path([39,39,55,56],brass,6);gem(27,26,10,blue)
    a=np.array(im).astype(float)
    y,x=np.mgrid[:n,:n]
    a[:,:,:3]*=(.91+.14*np.sin((x+y)*.022)+rng.normal(0,.1,(n,n)))[...,None]
    im=Image.fromarray(np.clip(a,0,255).astype('uint8'))
    back=Image.new('RGBA',im.size,(14,8,8,0))
    back.putalpha(im.getchannel('A').filter(ImageFilter.MaxFilter(15)).filter(ImageFilter.GaussianBlur(4)))
    back.alpha_composite(im)
    back.resize((128,128),Image.Resampling.LANCZOS).save(root/(key+'.png'))
