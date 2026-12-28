"""Valemere roadside studies. Run from Blender 5.3 with --background --factory-startup
--threads 1 --python-exit-code 1 --python Scripts/ValeRoadside.py. Add -- --verify
to re-import each FBX in a fresh scene after saving the editable kit.
"""
from pathlib import Path

# Use the same palette, UV encoding, FBX transform and primitives as the landscape.
shared, marker, _ = Path(__file__).with_name('Valemere.py').read_text(encoding='utf8').partition('# End of reusable mesh helpers')
assert marker, 'Review Valemere geometry helpers before exporting'
exec(shared)
out = out / 'Roadside'
out.mkdir(exist_ok=True)
random.seed(13572)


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


def wheel(p, damaged=False):
    # The broken wheel rests on its intact tyre, with the split above the hub.
    lean = .38 if damaged else 0
    up = Z*cos(lean) + Y*sin(lean)
    axle = X.cross(up)

    def spoke(t):
        return X*cos(t) + up*sin(t)

    def rim(t, end, inner, outer, width, ink):
        rings = []
        for angle in (t, (t+end)/2, end):
            d = spoke(angle)
            rings.append([p+d*r+axle*w for r,w in
                          [(inner,-width),(inner,width),(outer,width),(outer,-width)]])
        loft(rings, ink, 'cut' if damaged and ink == 'oak' else ink)

    for j in range(12):
        t = j*tau/12
        short = damaged and j in (1,2,3)
        d = spoke(t+pi/12)
        beam(p+d*.076, p+d*(rand(.16,.29) if short else .431), .044,
             'beam' if damaged else 'oak', .052)
        if short:
            continue
        rim(t+.002, t+pi/6-.002, .408, .477, .048, 'oak')
        rim(t, t+pi/6, .473, .492, .052, 'iron')
        for sign in (-1,1):
            a = p+d*.443+axle*sign*.046
            tube(a, a+axle*sign*.011, .016, .012, 'iron', 5)
    for sign in (-1,1):
        d = axle*sign
        tube(p,p+d*.133,.122,.088,'beam',12)
        tube(p+d*.083,p+d*.121,.112,.106,'iron',12)
        tube(p+d*.13,p+d*.146,.062,.054,'iron',8)
        beam(p+d*.154-up*.057,p+d*.154+up*.049,.017,'ash')


def sack(x,y,h,r,ink):
    # Coarse linen pulled up to a cord, with a folded lip and short tie ends.
    base = V((x,y,.788))
    folds = [V((cos(t),sin(t)*.88,0))*rand(.9,1.07) for t in [k*tau/12 for k in range(12)]]
    rings = []
    for z,w in [(0,.68),(.16,.99),(.51,1),(.72,.83),(.88,.21),(1,.37)]:
        rings.append([base+d*r*w+Z*h*(z+rand(-.017,.017))+X*.051*z for d in folds])
    loft(rings,ink)
    neck = base+Z*h*.88+X*.045
    tube(neck-Z*.019,neck+Z*.013,.082,.075,'earth',10)
    for s in (-1,1):
        tube(neck-Y*.062,neck-Y*.149+X*.038*s-Z*.076,.011,.008,'straw',5)


def handcart():
    for s in (-1,1):
        wheel(V((.59,.647*s,.492)))
        beam((-.35,.37*s,.596),(1.45,.37*s,.596),.108)
        # Long draw shafts, leather grips, and two parking legs with iron shoes.
        beam((-.13,.37*s,.60),(-1.32,.30*s,.76),.073,'oak')
        tube((-1.29,.302*s,.756),(-1.61,.281*s,.799),.044,.034,'bark',10)
        tube((-1.56,.284*s,.792),(-1.594,.282*s,.797),.041,.04,'iron',10)
        beam((-.22,.374*s,.62),(-.33,.411*s,.055),.073)
        block((-.33,.411*s,.036),(.118,.092,.072),'iron')
        beam((.066,.37*s,.58),(-.29,.39*s,.245),.048,'oak')
        for x in (-.236,.53,1.376):
            beam((x,.452*s,.675),(x,.514*s,1.30),.065)
            block((x,.51*s,1.284),(.077,.077,.047),'iron')
            for z in (.88,1.178):
                a=V((x,(.494+.10*(z-.675))*s,z))
                tube(a-Y*s*.018,a+Y*s*.012,.018,.014,'iron',6)
        for j in range(3):
            z=.875+j*.156
            beam((-.285,(.414+j*.016)*s,z),(1.454,(.414+j*.016)*s,z+rand(-.015,.012)),
                 .047,'oak' if j!=1 else 'beam',.138)
            beam((.56+.815*s,-.416,z),(.56+.815*s,.416,z),.05,'oak',.137)
    tube((.59,-.66,.492),(.59,.66,.492),.077,.077,'iron',10)
    for x in (-.214,.59,1.35):
        block((x,0,.685),(.104,1.015,.096),'beam')
    for j in range(7):
        block((.568,(j-3)*.127,.76),(1.789,.123,.056),'oak')
    # Iron-bound plank coffer behind the grain sacks.
    for j in range(4):
        block((1.021,0,.856+j*.131),(.597,.723,.128),'oak' if j%2 else 'beam')
    for j in range(5):
        block((.785+j*.118,0,1.34),(.115,.744,.062),'oak')
    for y in (-.245,.245):
        block((1.02,y,1.376),(.635,.054,.02),'iron')
        for x in (.713,1.329):
            block((x,y,1.08),(.021,.054,.595),'iron')
            for z in (1.309,1.22):
                tube((x,y,z),(x+.017*math.copysign(1,x-1),y,z),.012,.01,'ash',6)
    block((1.342,0,1.273),(.025,.09,.142),'iron')
    block((1.365,0,1.254),(.027,.057,.052),'brass')
    sack(.006,-.187,.657,.222,'ash')
    sack(.063,.18,.573,.226,'straw')
    sack(.476,.012,.764,.267,'plaster')
    finish('Handcart')


def waypost():
    beam((0,0,.07),(-.036,.024,1.29),.164,'bark')
    beam((-.036,.024,1.23),(.041,0,2.294),.144,'beam')
    block((0,0,.093),(.207,.211,.186),'beam')
    for z in (.184,.264,1.246,2.248):
        width=.205 if z<1.5 else .179
        block((-.03 if z==1.246 else .003,0,z),(width,width,.035),'iron')
    tube((.041,0,2.28),(.042,0,2.46),.157,.014,'iron',4)
    for z,angle,length,slope in [(2.059,.14,.765,.052),(1.741,pi-.19,.745,-.059)]:
        d = X*cos(angle)+Y*sin(angle)
        side = d.cross(Z)
        centre = V((.018,0,z))+side*.093
        outline = [(-.17,-.104),(length-.156,-.119),(length,-.008),
                   (length-.162,.116),(-.168,.10),(-.114,.047),(-.172,.016)]

        def point(x,h,w):
            return centre+d*x+Z*(h+x*slope)+side*w

        loft([[point(x,h,w) for x,h in outline] for w in (-.028,.028)],'oak')
        for s in (-1,1):
            for h in (-.058,.055):
                a=point(0,h,s*.026)
                tube(a,a+side*s*.017,.021,.016,'iron',7)
            for j in range(5):
                h=rand(-.079,.08)
                x=rand(.102,.407)
                poly([point(u,v,s*.029) for u,v in
                      [(x,h),(x+.046,h+.009*s),(x+rand(.13,.23),h+.013*s)]][::-1],
                     pick(['beam','cut','bark']))
    for z in (1.422,1.452,1.482):
        tube((-.019,.016,z),(-.018,.016,z+.027),.118,.119,'earth',9)
    finish('Waypost')


def broken_wheel():
    wheel(V((0,0,.492*cos(.38)+.052*sin(.38))),True)
    for x,y,yaw,length in [(.356,-.24,-.32,.423),(.558,-.121,.32,.236),(-.178,-.32,.1,.319)]:
        d=X*cos(yaw)+Y*sin(yaw)
        p=V((x,y,.032))
        v=Z.cross(d)
        loft([[p+d*t+v*w+Z*h for w,h in [(-r,-.032),(r,-.032),(r,.032),(-r,.032)]]
              for t,r in [(-length/2,.036),(.22*length,.03),(.5*length,.006)]],'oak','cut')
    finish('BrokenWheel')


handcart()
waypost()
broken_wheel()
(out/'Kit.json').write_text(json.dumps(parts,indent=2))
(out/'Ground.json').write_text(json.dumps(contacts,indent=2))
bpy.context.preferences.filepaths.file_preview_type = 'NONE'
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Roadside.blend'))
if '--verify' in sys.argv:
    bpy.ops.wm.open_mainfile(filepath=str(out/'Roadside.blend'))
    for name in parts:
        audit(bpy.data.objects['SM_'+name], name)
    for name in parts:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(out/('SM_'+name+'.fbx')))
        obj, = bpy.context.selected_objects
        audit(obj,name)
        print('Verified',name)
