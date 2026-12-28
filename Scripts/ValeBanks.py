"""Valemere. Build small, terrain-fitted roadside cuttings without rendering.
Run with Blender --background --factory-startup --threads 1 --python-exit-code 1.
"""
from pathlib import Path

prefix,marker,_=Path(__file__).with_name('Valemere.py').read_text(encoding='utf8').partition('# End of reusable mesh helpers')
assert marker
exec(prefix)
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ValeTerrain import on_fold,from_lane,dist,clearance

data=json.loads((out/'Layout.json').read_text())
assert palette==data['palette']
out=out/'Banks'
out.mkdir(exist_ok=True)
random.seed(271804)
counts={'ferns':0,'outcrops':0,'roots':0}
def surface(x,y):
    return V((x,y,on_fold(x,y)))

def fern(p,scale):
    # Tapering central rachis, opposing leaflets. Colours stay below the road value.
    counts['ferns']+=1
    for j in range(6):
        a=tau*(j+rand(-.25,.25))/6
        u=V((cos(a),sin(a),0));v=Z.cross(u)
        length=scale*rand(.26,.48)
        def blade(t):
            return p+length*(u*t+Z*(1.52*t-1.23*t*t))-.021*Z
        old=blade(0)
        shade=pick(['pine','grass','moss','needle'])
        for k in range(1,7):
            t=k/6
            tip=blade(t)
            poly([old-v*.008,tip,old+v*.008],shade)
            for side in (-1,1):
                if k==1:continue
                w=v*side*length*(1.23-t)*.265
                point=tip+w+u*(1.15-t)*.10+Z*.018
                poly([old,old.lerp(point,.56)+w*.2,point,tip],shade,rand(.64,.95))
            old=tip

def cut(t,side,radius):
    # An exposed bank with a low, broken rock face on the downhill side.
    # Each strip runs between the road toe and undisturbed ground.
    counts['outcrops']+=1
    edge=rand(1.82,2.02)
    prev=None
    for i in range(17):
        p=i/16
        along=t+radius*(2*p-1)
        amp=sin(p*pi)**.68
        jitter=.065*sin(along*5.3)+.034*cos(along*11.)
        strip=[]
        for j,(w,h) in enumerate(((0,-.085),(.22,.028),(.31,.121),(.55,.155),(.91,.106),(1.27,-.112))):
            x,y=from_lane(along,side*(edge+w+jitter))
            pos=surface(x,y)
            pos.z+=amp*(h+rand(-.012,.012))-.075*(1-amp)
            strip.append(pos)
        if prev:
            for j,c in enumerate(('mud','ash','earth','grass','moss')):
                quad=[prev[j],strip[j],strip[j+1],prev[j+1]]
                poly(quad if side==1 else quad[::-1],c,rand(.6,.9))
        prev=strip
    for i in range(int(6*radius)):
        along=t+rand(-radius,radius)
        w=edge+rand(.06,.34)
        x,y=from_lane(along,w*side)
        p=surface(x,y)
        # Buried low slate slivers with seams following the curve.
        a=math.atan(.936*cos(.26*along)+.13)
        lump(p-Z*.048,rand(.12,.34),rand(.085,.16),rand(.086,.189),pick(['stone','ash','slate']),6,a)
    for j in range(9):
        a=t+rand(-radius*.88,radius*.88)
        x,y=from_lane(a,side*(edge+rand(.55,.82)))
        p=surface(x,y)
        fern(p+Z*.088*sin(pi*((a-t)/radius+1)/2),rand(.62,1.04))

def root(x,y,heading,length):
    counts['roots']+=1
    old=surface(x,y)-Z*.015
    for j in range(1,9):
        heading+=rand(-.31,.31)
        x+=length*cos(heading)/8
        y+=length*sin(heading)/8
        pt=surface(x,y)+Z*(-.017+sin(j*.49)*.043)
        tube(old,pt,.098*(1-(j-1)/9),.098*(1-j/9),'bark',6)
        if j in (3,5):
            b=heading+pick([-1,1])*.82
            tube(pt,surface(x+.46*cos(b),y+.46*sin(b))-Z*.04,.049,.013,'bark',5)
        old=pt

def export(key):
    # Static decorative clusters share the terrain's world origin. Keep the
    # ground collision on Fold and the foreground heights below step height.
    lo=list(map(min,zip(*verts)));hi=list(map(max,zip(*verts)))
    assert all(math.isfinite(c) for v in verts for c in v)
    nearest=min(dist(v[0],v[1]) for v in verts)
    assert nearest>1.12,(key,nearest)
    save(key)
    parts[key].update(min=lo,max=hi,roadDistance=nearest)
    assert parts[key]['tris']<15000
    print('VERGE',key,parts[key],flush=True)

# Discontinuous runs leave the junction, main spell clearing and arch clear.
cut(-10.63,-1,1.12)
cut(-3.08,-1,.70)
cut(11.92,1,.93)
export('LaneVerges')
cut(21.94,1,.66)
cut(24.06,-1,1.05)
cut(27.6,-1,.81)
export('CryptVerges')
# In the shaded woodland, follow the exposed roots by the existing thorn.
for x,y in [(-7,12),(-.4,-8.7)]:
    for i in range(7):
        t=i*tau/7+.32
        root(x+.44*cos(t),y+.44*sin(t),t,rand(.95,1.85))
for j in range(96):
    y=rand(9,20)
    x=-3+1.55*sin(.33*y)+pick([-1,1])*rand(1.7,3.4)
    if clearance(x,y,data['walls'])<.53:continue
    fern(surface(x,y),rand(.56,1.23))
export('WoodlandRoots')
(out/'Banks.json').write_text(json.dumps({'parts':parts,'counts':counts},indent=2))
bpy.context.preferences.filepaths.file_preview_type='NONE'
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Banks.blend'))
bpy.ops.wm.open_mainfile(filepath=str(out/'Banks.blend'))
for key,spec in parts.items():
    m=bpy.data.objects['SM_'+key].data
    m.calc_loop_triangles()
    assert len(m.loop_triangles)==spec['tris'] and len(m.uv_layers)==2
for key,spec in parts.items():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(out/('SM_'+key+'.fbx')))
    obj,=bpy.context.selected_objects
    assert len(obj.data.uv_layers)==2 and len(obj.data.polygons)==spec['tris']
    assert max(abs(a-b) for a,b in zip(obj.dimensions,spec['size']))<.004
print('BANKS PASS',counts,flush=True)
