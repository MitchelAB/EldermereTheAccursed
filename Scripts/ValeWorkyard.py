"""Valemere workyard studies. Run from Blender 5.3 with --background --factory-startup
--threads 1 --python-exit-code 1 --python Scripts/ValeWorkyard.py. Add -- --verify
to re-import each FBX in a fresh scene after saving the editable kit.
"""
from pathlib import Path

# Use the same palette, UV encoding, FBX transform and primitives as the landscape.
shared, marker, _ = Path(__file__).with_name('Valemere.py').read_text(encoding='utf8').partition('# End of reusable mesh helpers')
assert marker, 'Review Valemere geometry helpers before exporting'
exec(shared)
out = out / 'Workyard'
out.mkdir(exist_ok=True)
random.seed(59761)


contacts = {}


def finish(key):
    lo = V(tuple(map(min, zip(*verts))))
    hi = V(tuple(map(max, zip(*verts))))
    pivot = (lo + hi) / 2
    pivot.z = lo.z
    verts[:] = [V(p) - pivot for p in verts]
    contacts[key] = sorted({tuple(round(f,6) for f in v) for v in verts if v.z < 1e-5})
    save(key)
    parts[key].update(min=list(lo-pivot), max=list(hi-pivot))
    audit(bpy.context.active_object, key)


def audit(obj, key):
    mesh = obj.data
    mesh.calc_loop_triangles()
    assert len(mesh.loop_triangles) == parts[key]['tris']
    assert min(t.area for t in mesh.loop_triangles) > 1e-9
    assert [layer.name for layer in mesh.uv_layers] == ['Paint', 'Surface']
    for layer in mesh.uv_layers:
        assert all(math.isfinite(f) for item in layer.data for f in item.uv)
    for uv in mesh.uv_layers[0].data:
        assert 0 <= uv.uv.x < len(swatches) and 0 < uv.uv.y < 1
    bpy.context.view_layer.update()
    points = [obj.matrix_world @ v.co for v in mesh.vertices]
    for label, fn in [('min', min), ('max', max)]:
        bound = V(tuple(map(fn, zip(*points))))
        assert (bound - V(parts[key][label])).length < .0001, (key, label, bound)


def loft(rings, color, cap=None):
    """Closed section sweep. Each ring winds CCW looking back down its axis."""
    poly(rings[0][::-1], cap or color)
    for a, b in zip(rings, rings[1:]):
        for k in range(len(a)):
            poly([a[k-1], a[k], b[k], b[k-1]], color, rand(.8, 1.08))
    poly(rings[-1], cap or color)



def polar(angle):
    return X*cos(angle)+Y*sin(angle)


def billet(x, z, half, h):
    # A flat riven underside opposite the surviving arc of bark. Alternate
    # split faces upwards. Keep the two long bearing faces on course heights.
    flip = pick([-1, 1])
    cross = [(-.85,-1), (.84,-1), (1,-.48), (.74,.59), (.36,1),
             (-.43,1), (-.89,.46), (-1,-.21)]
    rings = []
    for sign in (-1, 1):
        y = sign*rand(.235,.324)
        rings.append([V((x + u*half*flip*rand(.92,1.01), y,
                         z + h*(1+v*flip)*.5)) for u,v in cross])
    end = pick(['cut','cut','oak','road'])
    poly(rings[0],end)
    poly(rings[1][::-1],end)
    bark = pick(['beam','bark','mud'])
    a,b = rings
    for k in range(len(a)):
        poly([a[k],a[k-1],b[k-1],b[k]],bark if k in (4,5,6) else 'oak')
    for sign,ring in zip((-1,1),rings):
        if rand(0,1) < .62:
            corner = ring[2]
            heart = V((x,corner.y,z+h*.5))
            crack = [heart.lerp(corner,.9), heart.lerp(corner,.31),
                     heart.lerp(ring[3],.87).lerp(corner,.82)]
            if (crack[1]-crack[0]).cross(crack[2]-crack[0]).y*sign < 0:
                crack.reverse()
            poly([p+Y*sign*.0015 for p in crack], 'beam')


def woodpile():
    for s in (-1,1):
        block((0,.18*s,.053),(1.735,.092,.106),'beam')
        for side in (-1,1):
            foot = V((.798*side,.18*s,.064))
            top = V((.835*side,.193*s,rand(.736,.843)))
            beam(foot,top,.067,'bark')
            tube(foot,foot+Y*.062*s,.022,.017,'iron',6)
            for f in (.79,.82,.85):
                p = foot.lerp(top,f)
                tube(p,p+Z*.021,.052,.051,'earth',9)
    z = .105
    for n,left,right in [(10,-.755,.755),(11,-.762,.752),(10,-.76,.762),
                         (9,-.753,.746),(10,-.747,.763),(9,-.74,.634),
                         (7,-.628,.453),(4,-.335,.274)]:
        h = rand(.092,.119)
        widths = [rand(.8,1.25) for _ in range(n)]
        scale = (right-left)/sum(widths)
        for width in widths:
            span=width*scale
            billet(left+span*.5,z,span*.5,h)
            left += span
        z += h-.002
    finish('Woodpile')


def axe():
    # Flared edge sunk into the hewn face, narrow cheeks, heavier poll.
    def section(z,left,right,w):
        return [V((x,y,z)) for x,y in
                [(left,-w),(right,-w),(right,w),(left,w)]]

    edge = section(.479,-.129,.028,.012)
    loft([section(.433,-.146,.042,.003),edge],'ash')
    loft([edge,section(.535,-.106,-.005,.019),section(.579,-.098,-.023,.032),
          section(.643,-.104,-.013,.035),section(.679,-.106,-.019,.029)],'iron')
    # Bent ash haft with a narrow waist and worn wrap at the palm swell.
    def grip(x,z,r):
        return [V((x,r*cos(t),z+r*1.28*sin(t))) for t in [i*tau/8 for i in range(8)]]

    loft([grip(x,z,r) for x,z,r in [(-.115,.574,.022),(.014,.629,.024),
          (.23,.748,.019),(.485,.858,.018),(.687,.977,.024),(.727,.991,.029)]],
         'oak','cut')
    for i in range(7):
        x=.529+i*.021
        z=.858+(x-.485)*.119/.202
        r=.022+.00075*i
        loft([grip(x,z,r),grip(x+.019,z+.011,r+.001)], 'bark' if i%3 else 'earth')


def chopping_block():
    rays = [polar((i+rand(-.13,.13))*tau/19)*rand(.92,1.06) for i in range(19)]
    rings = []
    for z,r in [(0,.309),(.096,.271),(.371,.248),(.443,.253),(.457,.232)]:
        rings.append([d*r + X*z*.038 + Z*z for d in rays])
    poly(rings[0][::-1],'mud')
    for k in range(len(rays)):
        bark = pick(['beam','bark','earth','mud'])
        for j,(a,b) in enumerate(zip(rings,rings[1:])):
            poly([a[k-1],a[k],b[k],b[k-1]],bark if j<3 else 'oak')
    poly(rings[-1],'cut',.91)
    for k in (0,3,6,8,14,17):
        p = rings[-1][k] + Z*.001
        tangent = Z.cross(rays[k])*.008
        poly([p-tangent,p+tangent,p-rays[k]*rand(.065,.16)],'bark')
    for _ in range(10):
        p=V((rand(-.148,.124),rand(-.103,.101),.4585))
        d=polar(rand(-.63,.55))
        poly([p-d*.047,p-Z.cross(d)*.007,p+d*.039],'oak')
    axe()
    for _ in range(21):
        d=polar(rand(0,tau))
        p=d*rand(.33,.476)
        u=polar(rand(0,tau))*rand(.027,.086)
        w=Z.cross(u)*rand(.18,.47)
        loft([[p-u,p-w,p+u,p+w],[p-u*.78+Z*.009,p-w*.76+Z*.023,
              p+u*.83+Z*.011,p+w*.64+Z*.021]],'oak',pick(['cut','road','oak']))
    finish('ChoppingBlock')


def turned(p, profile, segments, color):
    """Revolve a radius/height profile from the base towards the lip and inside."""
    rings = [[p+polar(i*tau/segments)*r+Z*z for i in range(segments)] for r,z in profile]
    for a,b in zip(rings,rings[1:]):
        for k in range(segments):
            poly([a[k-1],a[k],b[k],b[k-1]],color,rand(.79,1.04))
    if profile[0] != profile[-1]:
        poly(rings[0][::-1],color)
        poly(rings[-1],color)


def rain_tub():
    count = 22
    step = tau/count

    def radius(z):
        return .342+z*.126

    # Tight joints backed by dark seams, slightly splayed profile and uneven lip.
    for j in range(count):
        t=j*step
        z=rand(.688,.712)
        outer=radius(z)
        def stave(angle, bevel):
            return [polar(angle+(bevel if h==z else 0))*r+Z*h for r,h in
                    [(.342,0),(outer,z-.008),(outer-.006,z),
                     (outer-.029,z),(.31,.014)]]
        a,b=stave(t-step*.5,.009),stave(t+step*.5,-.009)
        ink=pick(['oak','beam','oak','bark'])
        value=rand(.77,1.09)
        for k in range(len(a)):
            poly([a[k-1],b[k-1],b[k],a[k]],'road' if k==3 else ink,value)
        poly([a[1],a[2],a[3],a[4].lerp(a[3],.94)-polar(t)*.001],'beam')
        poly([b[1],b[2],b[3],b[4].lerp(b[3],.94)-polar(t)*.001][::-1],'beam')
        if j%3:
            d=polar(t)*cos(step*.5)
            w=Z.cross(d)
            z0=rand(.13,.29)
            z1=rand(.398,.588)
            poly([d*(radius(z0)+.002)+Z*z0,
                  d*(radius(z1)+.002)+Z*z1+w*.007,
                  d*(radius(z1)+.002)+Z*z1-w*.003],'earth')
    for z in (.092,.302,.612):
        r=radius(z)
        turned(V((0,0,z)),[(r-.009,-.028),(r+.009,-.028),(r+.016,.028),
                           (r-.003,.028),(r-.009,-.028)],count*2,'iron')
        for j in range(0,count,4):
            d=polar(j*step)
            p=d*(r+.009)+Z*z
            tube(p,p+d*.014,.014,.009,'ash',6)
    # A quiet, dark water plane below the rim. The dipper floats at one end
    # with its handle resting across the opposite lip.
    turned(V((0,0,0)),[(.318,.028),(.39,.544)],count*2,'glaze')
    bowl=V((-.115,-.038,.509))
    turned(bowl,[(.056,0),(.097,.035),(.117,.106),(.112,.118),
                 (.099,.116),(.084,.043),(.048,.019)],14,'oak')
    d=V((1,.202,.316))
    a=bowl+V((.084,.016,.064))
    tube(a,a+d*.297,.025,.016,'oak',9)
    tube(a+d*.295,a+d*.559,.016,.023,'oak',9)
    tube(a+d*.537,a+d*.579,.026,.021,'beam',9)
    for j in range(3):
        p=a+d*(.054+j*.014)
        tube(p,p+d*.013,.026,.027,'earth',8)
    finish('RainTub')


woodpile()
chopping_block()
rain_tub()
(out/'Kit.json').write_text(json.dumps(parts,indent=2))
(out/'Ground.json').write_text(json.dumps(contacts,indent=2))
bpy.context.preferences.filepaths.file_preview_type = 'NONE'
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Workyard.blend'))
if '--verify' in sys.argv:
    bpy.ops.wm.open_mainfile(filepath=str(out/'Workyard.blend'))
    for name in parts:
        audit(bpy.data.objects['SM_'+name], name)
    for name in parts:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(out/('SM_'+name+'.fbx')))
        obj, = bpy.context.selected_objects
        audit(obj,name)
        print('Verified',name)
