"""Valemere woven hazel hurdle studies. Run from Blender 5.3 with --background --factory-startup
--threads 1 --python-exit-code 1 --python Scripts/ValeWattle.py. Add -- --verify
to re-import each FBX in a fresh scene after saving the editable kit.
"""
from pathlib import Path

# Use the same palette, UV encoding, FBX transform and primitives as the landscape.
shared, marker, _ = Path(__file__).with_name('Valemere.py').read_text(encoding='utf8').partition('# End of reusable mesh helpers')
assert marker, 'Review Valemere geometry helpers before exporting'
exec(shared)
out = out / 'Wattle'
out.mkdir(exist_ok=True)
random.seed(58716)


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
    for label, fn in [('min', min), ('max', max)]:
        bound = V(tuple(map(fn, zip(*points))))
        assert (bound - V(parts[key][label])).length < .0001, (key, label, bound)



def sweep(rows, colours, end, shade):
    """Use continuous strips of bark on each crooked length of wood."""
    poly(rows[0][::-1],end,shade*.8)
    for a,b in zip(rows,rows[1:]):
        for j,(tone,value) in enumerate(colours):
            poly([a[j-1],a[j],b[j],b[j-1]],tone,shade*value)
    poly(rows[-1],end,shade)


# Eight irregular bays. The larger end sails carry the twisted bindings.
stakes=[]
for i in range(9):
    outer=i in (0,8)
    x=(i-4)*.345+(0 if outer else rand(-.027,.027))
    r=.053 if outer else rand(.031,.042)
    lean=rand(-.03,.03) if not outer else .007*(i-4)
    top=rand(1.135,1.225) if not outer else (1.249 if i==0 else 1.217)
    stakes.append((x,r,lean))
    rings=[]
    profile=[(X*cos(j*tau/8)+Y*sin(j*tau/8))*rand(.97,1.04) for j in range(8)]
    for z,w in [(-.405,1.07),(.21,1.03),(.736,.98),(top-.048,.93),(top,.79)]:
        p=X*(x+lean*z)+Z*z
        rings.append([p+d*r*w+Z*(d.x*.022 if z==top else 0) for d in profile])
    grain=[(pick(['beam','beam','bark']),rand(.81,1.12)) for _ in range(8)]
    sweep(rings,grain,'cut',.91)


def rod(row):
    # Hazel split lengthwise has one flat pale face and one rounded outer
    # face. Alternate both the weave direction and the thin growing ends.
    z0=.236+row*.062
    phase=rand(0,tau)
    bias=rand(-.009,.009)
    sign=1 if row%2==0 else -1
    thick=rand(.027,.032)
    colour=pick(['beam','oak','oak','beam','bark'])
    grain=[(colour,.72),(colour,.8),(colour,1.02),(colour,1.11),('oak',.86)]
    sections=[]

    def section(x,y,z):
        h=thick*(1+.074*sign*x+.052*sin(x*4+phase))
        d=.0185*(1+.067*cos(x*5-phase))
        # The flat face sits closer to the centre than the outer bark.
        profile=[(1,-.56),(1,.56),(.16,1),(-1,.67),(-1,-.64)]
        sections.append([V((x,y+u*d*sign,z+v*h*sign)) for u,v in profile])

    for i,(x,r,lean) in enumerate(stakes):
        side=sign*(-1)**i
        z=z0+.014*sin(2.7*x+phase*.24)+.009*sin(5*x)+bias*x
        if not i:
            section(rand(-1.476,-1.453),side*(r+.013),z+.007)
        section(x+lean*z,side*(r+.016),z)
        if i==8:
            section(rand(1.455,1.476),side*(r+.014),z-.006)
            break
        nx,nr,nlean=stakes[i+1]
        for t in (1/3,2/3):
            u=x+(nx-x)*t
            height=z0+.014*sin(2.7*u+phase*.24)+.009*sin(5*u)+bias*u-.005
            offset=side*(r+(nr-r)*t+.016)*cos(pi*t)
            section(u+(lean+(nlean-lean)*t)*height,offset,height)
    sweep(sections,grain,'cut',rand(.84,1.035))


start=len(verts)
for course in range(14):
    rod(course)
lowest=min(v.z for v in verts[start:])
print('Lowest woven rod', lowest, 'clearance at +0.14 m', lowest-.14)
assert .165<lowest<.217


def binding(index,z):
    x,r,lean=stakes[index]
    # Two turns of willow around the outer sail and the course ends.
    p=V((x+lean*z,0,z))
    rings=[]
    for i in range(25):
        a=tau*i/12
        d=X*cos(a)+Y*sin(a)
        centre=p+X*.061*cos(a)+Y*.093*sin(a)+Z*(.00154*i-.018)
        rings.append([centre+(Z*cos(t*tau/5)+d*sin(t*tau/5))*.011 for t in range(5)])
    sweep(rings,[('earth',.85),('road',.91),('earth',1),('beam',.9),('earth',.88)],'oak',1)
    s=1 if index==0 else -1
    tube(p-Y*.091,p+X*s*.098-Y*.067-Z*.074,.012,.006,'road',6)


for end in (0,8):
    binding(end,.262)
    binding(end,1.017)

finish('WovenHurdle')
bounds=parts['WovenHurdle']
assert 2.90<bounds['size'][0]<2.97 and .15<bounds['size'][1]<.211
assert bounds['min'][2]<=-.38 and 1.2<bounds['max'][2]<1.3
assert 'lit' not in bpy.context.active_object.data.materials.keys()
(out/'Kit.json').write_text(json.dumps(parts,indent=2))
bpy.context.preferences.filepaths.file_preview_type = 'NONE'
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Wattle.blend'))
if '--verify' in sys.argv:
    bpy.ops.wm.open_mainfile(filepath=str(out/'Wattle.blend'))
    for name in parts:
        audit(bpy.data.objects['SM_'+name], name)
    for name in parts:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(out/('SM_'+name+'.fbx')))
        obj, = bpy.context.selected_objects
        audit(obj,name)
        print('Verified',name)
