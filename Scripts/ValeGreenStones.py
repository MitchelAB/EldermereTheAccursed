"""Through-worn stone sets and damp kerbs, fitted to the existing Fold triangles."""
from pathlib import Path
prefix,marker,_=Path(__file__).with_name('Valemere.py').read_text(encoding='utf8').partition('# End of reusable mesh helpers')
assert marker
exec(prefix)
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ValeTerrain import on_fold,rot,dist
from ValeGreenLayout import well,lamp,door,fx,fy,ft
out=out/'Green'
out.mkdir(exist_ok=True)
random.seed(6514)
def surface(x,y,h=0):
    return V((x,y,on_fold(x,y)+h))

def pebble(x,y,r):
    lump(surface(x,y,-.005),r,rand(.48,.85)*r,min(.044,r*.51),pick(['ash','earth','slate','stone']),5,rand(0,tau))

def flag(corners,tint):
    # Hand-chipped corners, a shadow edge and a narrow bevel. At the centre
    # a shallow dish breaks up glints and keeps the surface close to collision.
    high=rand(.022,.043)
    c=sum((V(v) for v in corners),V((0,0)))/4
    rim=[]
    for j,pt in enumerate(corners):
        for k in [j-1,(j+1)%4]:
            q=V(pt).lerp(V(corners[k]),rand(.065,.185)).lerp(c,rand(.014,.075))
            rim.append(q)
    foundation=[surface(*p,-.068) for p in rim]
    waist=[surface(*p,high-.014) for p in rim]
    crown=[surface(*p.lerp(c,rand(.055,.14)),high+rand(-.006,.004)) for p in rim]
    cup=surface(*c,high-.006)
    ink=rand(.68,1.02)
    for i in range(8):
        for lo,hi,f in [(foundation,waist,.69),(waist,crown,1.13)]:
            poly([lo[i-1],lo[i],hi[i],hi[i-1]],tint,ink*f)
        poly([crown[i-1],crown[i],cup],tint,ink)

def export(key,count):
    assert count and all(math.isfinite(c) for v in verts for c in v)
    lo=list(map(min,zip(*verts)))
    hi=list(map(max,zip(*verts)))
    save(key)
    obj=bpy.context.active_object
    mesh=obj.data
    mesh.calc_loop_triangles()
    assert min(t.area for t in mesh.loop_triangles)>1e-9
    heights=[]
    for t in mesh.loop_triangles:
        x,y,h=t.center
        heights.append(h-on_fold(x,-y))
    assert max(heights)<.07 and min(heights)>-.13,(key,min(heights),max(heights))
    assert parts[key]['tris']<8500
    parts[key].update(min=lo,max=hi,flags=count,maxSurfaceHeight=max(heights))

# Continuous inner lip around the draw well. Outside it, interlocking courses
# thin out where earth and grasses take over. Leave the nearby lamp foot clear.
_,x,y,_,_,_,_=well
def ring(a,r):
    r+=.031*sin(3*a)+.038*cos(5*a)
    return x+cos(a)*r,y+sin(a)*r
count=0
for row,(r,depth,total) in enumerate([(.946,.29,19),(1.243,.338,24),(1.59,.315,30),(1.914,.28,34)]):
    phase=rand(0,.35)
    angles=[i*tau/total+phase+rand(-.022,.022) for i in range(total)]
    for j,a in enumerate(angles):
        b=angles[(j+1)%total]+(tau if j+1==total else 0)
        mid=(a+b)*.5
        xx,yy=ring(mid,r+depth/2)
        if hypot(xx-lamp[1],yy-lamp[2])<.245 or dist(xx,yy)<1.23:continue
        wear=.5+.5*cos(mid*3-.9)
        if row>=2 and rand(0,1)<(.08 if row==2 else .44)+wear*.24:
            if rand(0,1)<.55:pebble(xx,yy,rand(.045,.093))
            continue
        tint=pick(['ash','stone','slate','stone'] if row==0 else ['ash','stone','cobble','stone','ash'])
        flag([ring(a,r),ring(a,r+depth),ring(b,r+depth),ring(b,r)],tint)
        count+=1
# Pale chips washed downhill, dark moss patches along the north side.
for i in range(78):
    a=rand(1.76,4.85)
    xx,yy=ring(a,rand(1.85,2.43))
    if dist(xx,yy)>1.2:pebble(xx,yy,rand(.025,.074))
for i in range(16):
    a=rand(3.72,5.86)
    xx,yy=ring(a,rand(1.93,2.25))
    lump(surface(xx,yy,-.018),.12,.064,.052,pick(['needle','moss','pine']),6,a)
export('WellFlags',count)

# The original byre doorstep already carries four rows of cobbles. Continue
# the approach around the fence and dissolve it into the winding cartway.
def lane(u,v):
    return door(4.71+u,v+.118*u*u)
count=0
for row in range(8):
    for col in range(-2,3):
        u=.291*row
        v=col*.315-.155+(.082 if row%2 else -.066)
        a,b=lane(u+.144,v+.155)
        if dist(a,b)<1.19 or (abs(col)==2 and rand(0,1)<.61):continue
        flag([lane(u,v),lane(u,v+.31),lane(u+.286,v+.31),lane(u+.286,v)],pick(['ash','stone','cobble','earth']))
        count+=1
for side in (-1,1):
    for j in range(36):
        u=rand(-.18,2.2)
        a,b=lane(u,side*rand(.54,1.06))
        if dist(a,b)>1.17:pebble(a,b,rand(.025,.097))
# Unmortared remnants at the fence base, below the low weave.
for j in range(15):
    a,b=rot(fx,fy,ft,(j-7)*.202,rand(.125,.206))
    lump(surface(a,b,-.024),.149,.093,rand(.054,.078),pick(['moss','earth','slate','ash']),6,radians(ft))
export('ByreWalk',count)
(out/'Kit.json').write_text(json.dumps(parts,indent=2))
bpy.context.preferences.filepaths.file_preview_type='NONE'
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Green.blend'))
bpy.ops.wm.open_mainfile(filepath=str(out/'Green.blend'))
for name,spec in parts.items():
    mesh=bpy.data.objects['SM_'+name].data
    mesh.calc_loop_triangles()
    assert len(mesh.loop_triangles)==spec['tris'] and len(mesh.uv_layers)==2
for name,spec in parts.items():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(out/('SM_'+name+'.fbx')))
    obj,=bpy.context.selected_objects
    assert len(obj.data.uv_layers)==2 and len(obj.data.polygons)==spec['tris']
    assert max(abs(a-b) for a,b in zip(obj.dimensions,spec['size']))<.004
print('GREEN STONES PASS',parts)
