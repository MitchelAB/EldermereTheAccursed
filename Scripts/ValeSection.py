"""Draw the centre line through the original and revised crypt entrance, in metres."""
from ValeApproach import start,steps,climb,n,travel,toe,sample,cz,folder
from ValeTerrain import on_fold

dest=folder.parents[1]/'Saved/Review/Approach'
dest.mkdir(exist_ok=True,parents=True)
s=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1100 490">',
   '<rect width="1100" height="490" fill="#192222"/>']
def pos(x,z):
    return f'{(x+3.12)*154:.2f},{130-z*154:.2f}'
def text(x,y,msg,size=20,ink='#e8d9bc'):
    s.append(f'<text font-family="Georgia" font-size="{size}" fill="{ink}" x="{x}" y="{y}">{msg}</text>')
def terrain(x):
    a,b,_=sample(x,0)
    return on_fold(a,b)-cz
for side,label in enumerate(('Original threshold','Fitted threshold')):
    s.append(f'<g transform="translate({12+side*544},0)">')
    text(26,46,label,29)
    points=' '.join(pos(i/100,terrain(i/100)) for i in range(-300,5))
    s.append(f'<polygon fill="#4a493d" points="{points} 487,453 18,453"/>')
    s.append(f'<polyline fill="none" stroke="#b3ab82" stroke-width="2" points="{points}"/>')
    count=n if side else 4
    for i in range(count):
        x=start+i*steps['run'] if side else -1.96+i*.42
        w=steps['run'] if side else .48
        top=toe+(i+.5)*steps['rise'] if side else -.01+i*.105
        bottom=terrain(x)-.12 if side else top-.34
        points=' '.join([pos(x,top),pos(x+w,top),pos(x+w,bottom),pos(x,bottom)])
        s.append(f'<polygon fill="#837664" stroke="#292a27" stroke-width="1.6" points="{points}"/>')
    if side:
        s.append(f'<polyline fill="none" stroke="#b6e3d4" stroke-width="3" points="{pos(start,toe)} {pos(start+travel,toe+climb)}"/>')
        text(32,116,'Walking surface',20,'#b6e3d4')
        for i in range(n):
            x,z=pos(start+(i+.5)*steps['run'],toe+(i+.5)*steps['rise']).split(',')
            s.append(f'<circle cx="{x}" cy="{z}" r="3.6" fill="#d1fcf0"/>')
        text(90,426,'Nine steps · 17.9 cm rise · 26 cm run')
    else:
        gap=-.35-terrain(-1.72)
        s.append(f'<polyline fill="none" stroke="#f7ba89" stroke-width="2" points="{pos(-1.72,-.35)} {pos(-1.72,terrain(-1.72))}"/>')
        text(33,234,f'{gap*100:.0f} cm air gap',21,'#f7ba89')
        text(98,426,'Original four steps above the hillside')
    s.append('</g>')
s.append('</svg>')
(dest/'Stairs.svg').write_text('\n'.join(s),encoding='utf8')
print('SECTION PASS')
