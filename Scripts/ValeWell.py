"""Valemere well and junction lantern studies. Run from Blender 5.3 with --background --factory-startup
--threads 1 --python-exit-code 1 --python Scripts/ValeWell.py. Add -- --verify
to re-import each FBX in a fresh scene after saving the editable kit.
"""
from pathlib import Path

# Use the same palette, UV encoding, FBX transform and primitives as the landscape.
shared, marker, _ = Path(__file__).with_name('Valemere.py').read_text(encoding='utf8').partition('# End of reusable mesh helpers')
assert marker, 'Review Valemere geometry helpers before exporting'
exec(shared)
out = out / 'Wellhouse'
out.mkdir(exist_ok=True)
random.seed(428611)


def finish(key):
    lo = V(tuple(map(min, zip(*verts))))
    hi = V(tuple(map(max, zip(*verts))))
    save(key)
    parts[key].update(min=list(lo), max=list(hi))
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
    if key == 'CrookedLantern':
        amber = [points[v] for face in mesh.polygons if mesh.materials[face.material_index].name.split('.')[0]=='lit' for v in face.vertices]
        centre = (V(tuple(map(min,zip(*amber))))+V(tuple(map(max,zip(*amber)))))*.5
        assert (centre - V((-.55,0,1.97))).length < 1e-5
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



def radial(t):
    return X*cos(t)+Y*sin(t)


def masonry():
    # Dark backing behind recessed mortar. Hollow all the way to the water.
    for i in range(32):
        a,b=[radial(j*tau/32) for j in (i,i+1)]
        for u,v in ((a*.865,b*.865),(b*.675,a*.675)):
            poly([u-Z*.61,v-Z*.61,v+Z*.909,u+Z*.909],'mud',.64)
    for row,count in enumerate((12,13,12,13,12,11)):
        cap = row==5
        low = -.62+row*.264
        high = low+.259
        delta = tau/count
        joints = [(i+row*.47+rand(-.079,.079))*delta for i in range(count)]
        joints.append(joints[0]+tau)
        for a,b in zip(joints,joints[1:]):
            inner = (.59 if cap else .636)+rand(-.012,.012)
            outer = (.986 if cap else .942)+rand(-.019,.013)
            chamfer = rand(.027,.045)
            a+=.004
            b-=.004
            # Wedge with clipped corners, battered lip and a slight twist.
            curve=[(a,inner+.04),(a,outer-.045),(a+chamfer,outer),
                   (b-chamfer,outer),(b,outer-.036),(b,inner+.034),
                   (b-.045,inner),(a+.048,inner)]
            base = [radial(t)*r + Z*(low+rand(-.004,.003)) for t,r in curve]
            shoulder = [radial(t)*r + Z*(high-rand(.017,.036)) for t,r in curve]
            p=radial((a+b)*.5)*((inner+outer)*.5)+Z*(high+rand(-.008,.011))
            lip=[V((v.x,v.y,p.z+rand(-.006,.005))).lerp(p,rand(.073,.142)) for v in shoulder]
            tone=pick(['stone','stone','ash','cobble'] if cap else ['stone','ash','stone','slate'])
            shade=rand(.79,1.06)*(.76 if row<3 else 1)
            poly(base[::-1],tone,.52)
            for k in range(8):
                poly([base[k-1],base[k],shoulder[k],shoulder[k-1]],tone,shade*(.65 if k in (6,7,0) else 1))
                poly([shoulder[k-1],shoulder[k],lip[k],lip[k-1]],tone,shade*1.04)
            poly(lip,tone,shade*1.11)
    # Water stays below the coping, clear of the protruding hillside.
    poly([radial(i*tau/28)*.692+Z*.39 for i in range(28)],'glaze',.46)


def roof():
    # Paired trestles, pegged collars and knee braces.
    for s in (-1,1):
        y=.801*s
        beam((0,y,.712),(.018*s,y,3.082),.175,'beam',.188)
        for z in (1.02,1.634,2.294):
            block((.007*s,y,z),(.219,.203,.084),'iron')
        beam((-.93,y,2.39),(.93,y,2.39),.135,'oak')
        for e in (-1,1):
            beam((0,y,1.961),(.484*e,y,2.395),.102,'beam')
            beam((.24*e,y,2.385),(.24*e,y,2.879),.077,'oak')
            for x,z in ((.44*e,2.38),(.23*e,2.41),(.24*e,2.859)):
                tube((x,y,z),(x,y+s*.082,z),.024,.018,'iron',7)
        beam((.856*s,-1.282,2.343),(.856*s,1.282,2.343),.108)
        for j in (-1.206,-.8,0,.8,1.206):
            beam((0,j,3.127),(.98*s,j,2.268),.095,'oak',.113)
        for u in (.13,.42,.71,.946):
            z=3.207-u*.877
            beam((u*s,-1.273,z),(u*s,1.273,z),.082,'bark',.058)
        # Stagger the lap joints. Each shingle lifts at the exposed edge.
        for row in range(6):
            joints=[-1.297]+[-1.297+(i+.44*(row%2))*.236+rand(-.024,.021)
                              for i in range(1,11)]+[1.297]
            for a,b in zip(joints,joints[1:]):
                a+=.001
                b-=.001
                u=row*.163
                v=min(1.043,u+.238)+rand(-.021,.015)
                drift=rand(-.014,.016)
                level=rand(-.006,.008)
                def point(x,y):
                    return V((s*x,y+drift*(x-u)*4,3.234-.877*x+.184*(x-u)+level))
                tile=[point(u,a),point(v-.026,a),point(v,a+.029),
                      point(v+rand(-.012,.013),b-.026),point(v-.021,b),point(u,b)]
                if s<0:
                    tile.reverse()
                ink=pick(['slate','slate','tile','tile','bark'])
                loft([tile,[p+Z*.029 for p in tile]],ink)
    beam((0,-1.332,3.274),(0,1.332,3.274),.157,'beam',.134)
    for y in (-1.247,-.563,.561,1.247):
        block((0,y,3.274),(.174,.063,.158),'iron')


def spindle():
    c=Z*1.63
    tube(c-Y*1.02,c+Y*.988,.073,.071,'iron',12)
    tube(c-Y*.672,c+Y*.67,.126,.12,'oak',14)
    for s in (-1,1):
        tube(c+Y*.597*s,c+Y*.654*s,.139,.136,'iron',14)
        tube(c+Y*.894*s,c+Y*.947*s,.114,.101,'iron',10)
        tube(c+Y*.946*s,c+Y*.997*s,.079,.063,'ash',8)
    # Spiral rope keeps the descending length tangent to the drum.
    coils=[]
    for i in range(121):
        t=i*tau/12
        d=X*cos(t)-Z*sin(t)
        centre=c+d*.139+Y*(i*.003-.18)
        coils.append([centre+(d*cos(a*tau/5)-Y*sin(a*tau/5))*.02 for a in range(5)])
    loft(coils,'road')
    tube((.139,.18,1.641),(.139,.18,.368),.022,.018,'road',8)
    for i in range(4):
        z=.973+i*.018
        tube((.139,.18,z),(.139,.18,z+.017),.029,.028,'earth',7)
    end=c-Y*1.017
    grip=end+X*.268-Z*.19
    beam(end,grip,.064,'iron',.078)
    tube(end+Y*.039,end-Y*.077,.062,.048,'iron',8)
    tube(grip+Y*.048,grip-Y*.247,.026,.021,'iron',8)
    tube(grip-Y*.055,grip-Y*.228,.037,.043,'oak',9)
    tube(grip-Y*.219,grip-Y*.258,.046,.037,'iron',9)


masonry()
roof()
spindle()
finish('WindlassWell')
assert parts['WindlassWell']['tris']<10000


def plate(p,w,d,clip):
    return [p+X*x+Y*y for x,y in
            [(-w+clip,-d),(w-clip,-d),(w,-d+clip),(w,d-clip),
             (w-clip,d),(-w+clip,d),(-w,d-clip),(-w,-d+clip)]]


def iron_curve(path,r):
    for a,b in zip(path,path[1:]):
        tube(a,b,r,r,'iron',6)


def post():
    # Weathered, slightly bowed oak with a buried stone socket.
    loft([plate(Z*z,r,r,.041) for z,r in ((-.36,.162),(.155,.158),(.222,.116))],'ash')
    shaft=[(.01,.0,.16,.097),(.009,-.004,.62,.088),(-.016,.018,1.36,.082),
           (.017,.005,2.021,.079),(.0,.0,2.741,.074),(.009,.0,2.846,.066)]
    loft([plate(V((x,y,z)),r,r*.938,.017) for x,y,z,r in shaft],'beam','oak')
    for z,x,y,r in [(.278,.009,0,.104),(.467,.009,0,.101),(1.984,.017,.006,.089),
                    (2.598,0,0,.092),(2.793,.003,0,.084)]:
        p=V((x,y,z))
        loft([plate(p+Z*h,r,r,.018) for h in (-.034,.034)],'iron')
        for s in (-1,1):
            tube(p+Y*s*(r-.004),p+Y*s*(r+.015),.019,.013,'ash',6)
    beam((.164,0,2.61),(-.741,0,2.581),.119,'oak',.137)
    beam((.003,0,2.019),(-.396,0,2.587),.092,'beam')
    for x in (-.686,-.555,-.357,.133):
        block((x,0,2.605+.032*x),(.044,.136,.157),'iron')
    # Forged scroll terminates in a tightly rolled end on the crossarm.
    for sign in (-1,1):
        points=[V((-.018,sign*.068,2.758)),V((-.227,sign*.068,2.699))]
        points.extend(V((-.426+.146*cos(t),sign*.068,2.796+.137*sin(t)))
                      for t in [-1.08-j*.32 for j in range(14)])
        points.append(V((-.384,sign*.068,2.809)))
        iron_curve(points,.017)
    tube((.007,0,2.823),(.007,0,2.882),.108,.094,'iron',8)
    tube((.007,0,2.881),(.007,0,3.097),.102,.008,'iron',6)


def cage():
    c=V((-.55,0,1.97))
    # Symmetric glass, broad rain hood, wrought cage and peaked vent.
    loft([plate(c+Z*z,.114,.114,.038) for z in (-.166,.166)],'lit')
    for s in (-1,1):
        loft([plate(c+Z*s*.154+Z*h,.147,.147,.044) for h in (-.017,.017)],'iron')
        loft([plate(c+Z*s*.198+Z*h,.165,.165,.047) for h in (-.015,.015)],'iron')
        for e in (-1,1):
            p=c+X*s*.103+Y*e*.103
            beam(p-Z*.195,p+Z*.195,.023,'iron')
            p=c+X*s*.136+Y*e*.086
            tube(p-Z*.205,p+Z*.208,.013,.013,'iron',6)
        for d in (X*s,Y*s):
            side=Z.cross(d)
            for dy in (-.066,.066):
                p=c+d*.12
                beam(p+side*dy-Z*.144,p-side*dy+Z*.144,.012,'iron')
    loft([plate(c+Z*z,r,r,r*.31) for z,r in [(.207,.179),(.232,.165),(.322,.071)]],'iron')
    tube(c+Z*.319,c+Z*.361,.067,.057,'brass',8)
    tube(c+Z*.357,c+Z*.387,.072,.041,'iron',8)
    tube(c-Z*.203,c-Z*.259,.093,.041,'iron',8)
    tube(c-Z*.257,c-Z*.299,.041,.009,'brass',6)
    for axis,z in ((X,.435),(Y,.511)):
        iron_curve([c+Z*z+axis*.038*cos(t)+Z*.061*sin(t) for t in [i*tau/12 for i in range(13)]],.011)
    tube(c+Z*.54,c+Z*.619,.018,.018,'iron',7)


post()
cage()
finish('CrookedLantern')
(out/'Kit.json').write_text(json.dumps(parts,indent=2))
bpy.context.preferences.filepaths.file_preview_type = 'NONE'
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Wellhouse.blend'))
if '--verify' in sys.argv:
    bpy.ops.wm.open_mainfile(filepath=str(out/'Wellhouse.blend'))
    for name in parts:
        audit(bpy.data.objects['SM_'+name], name)
    for name in parts:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(out/('SM_'+name+'.fbx')))
        obj, = bpy.context.selected_objects
        audit(obj,name)
        print('Verified',name)
