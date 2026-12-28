"""Blender 5.3 -b -t 8 -P beast.py [-- draft]. Metre scale, Z up."""
import bpy as b, random, os, sys
from math import *
from mathutils import Vector
b.ops.wm.read_factory_settings(use_empty=True)
R=random.Random(56)
draft='draft' in sys.argv
root=os.path.dirname(os.path.realpath(__file__))
scene=b.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=6 if draft else 14
scene.cycles.use_denoising=True
scene.cycles.max_bounces=4
prefs=b.context.preferences.addons['cycles'].preferences
try:
    prefs.compute_device_type='OPTIX'
    prefs.refresh_devices()
    for d in prefs.devices:
        d.use=d.type=='OPTIX'
        if d.use: scene.cycles.device='GPU'
except TypeError: pass
scene.view_settings.look='AgX - Medium High Contrast'
scene.world=b.data.worlds.new('Dusk')
scene.world.color=(.035,.052,.075)

def material(name,c,metal=0):
    m=b.data.materials.new('Grave'+name)
    m.diffuse_color=(*c,1)
    m.use_nodes=True
    node=m.node_tree.nodes.get('Principled BSDF')
    node.inputs['Base Color'].default_value=(*c,1)
    node.inputs['Metallic'].default_value=metal
    node.inputs['Roughness'].default_value=.83
    if name=='Eyes':
        node.inputs['Emission Color'].default_value=(1,.02,.004,1)
        node.inputs['Emission Strength'].default_value=4
    return m
hide=material('Hide',(.068,.041,.032))
bone=material('Bone',(.361,.252,.147))
black=material('Shadow',(.014,.012,.013))
eyes=material('Eyes',(.8,.008,.004))
def obj(name,data,m=None):
    o=b.data.objects.new(name,data)
    scene.collection.objects.link(o)
    if m:data.materials.append(m)
    return o
def mesh(m,v,f,smooth=True,bevel=0):
    d=b.data.meshes.new(m.name)
    d.from_pydata(v,[],f)
    o=obj(m.name,d,m)
    if smooth:
        for p in d.polygons:p.use_smooth=True
    if bevel:
        mod=o.modifiers.new('Wear','BEVEL')
        mod.width=bevel
        mod.segments=3
    return o

def sweep(m,rows,n=12,s=1,rough=.035,smooth=True):
    pts=[Vector((x,s*y,z)) for x,y,z,*_ in rows]
    axis=(pts[-1]-pts[0]).normalized()
    ref=Vector((0,1,0)) if abs(axis.y)<.88 else Vector((1,0,0))
    vs=[]
    for i,(p,row) in enumerate(zip(pts,rows)):
        a=(pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)]).normalized()
        u=(ref-a.dot(ref)*a).normalized()
        v=a.cross(u)
        for j in range(n):
            t=j*tau/n
            k=1+rough*(sin(5*t+i*.54)+.52*sin(7*t-i*.29))
            vs.append(tuple(p+k*(u*cos(t)*row[3]+v*sin(t)*row[-1])))
    last=len(vs)-n
    f=[tuple(reversed(range(n))),tuple(range(last,last+n))]+[(i+j,i+(j+1)%n,i+(j+1)%n+n,i+j+n) for i in range(0,last,n) for j in range(n)]
    mesh(m,vs,f,smooth)
def fang(m,p,q,r,w,s=1,n=7):
    sweep(m,[(*p,w),(*q,w*.62),(*r,.001)],n,s,.045)
# Raised withers and concave flank
sweep(hide,[(-.222,0,.577,.116,.11),(-.193,0,.712,.188,.166),(-.175,0,.814,.156,.14),(-.14,0,.972,.15,.144),(-.087,0,1.074,.227,.205),(-.055,0,1.226,.31,.25),(-.036,0,1.368,.316,.269),(-.045,0,1.495,.238,.209),(.04,0,1.548,.16,.14)],26,rough=.065)
sweep(black,[(-.198,0,1.337,.17,.18),(-.062,0,1.442,.29,.226),(.135,0,1.502,.242,.219),(.282,0,1.496,.173,.164),(.4,0,1.428,.149,.143)],22,rough=.095)
# Bladelike vertebral spines
for j in range(8):
    t=j/7
    x=.234-.56*t
    z=1.548-.38*t**3
    fang(bone,(x,0,z),(x-.104,0,z+.179),(x-.246-.112*t,0,z+.198+.129*sin(pi*t)),.072)
for s in [-1,1]:
    def muscle(rows,m=hide,n=13):
        sweep(m,rows,n,s,.063)
    def spike(p,q,r,w,m=black):
        fang(m,p,q,r,w,s)
    # Digitigrade stride, Achilles tendons, splayed hooked talons
    f=.105*s
    muscle([(-.24,.127,.772,.107,.149),(-.147,.158,.717,.143,.194),(-.052+f,.198,.608,.118,.146),(.006+f,.229,.513,.082,.092),(-.147+f,.245,.399,.076,.096),(-.308+f,.249,.297,.055,.061),(-.295+f,.254,.239,.046,.058),(-.19+f,.266,.094,.056,.064),(-.16+f,.267,.067,.067,.061)])
    muscle([(-.263,.207,.745,.072),(-.146,.292,.664,.061),(.028+f,.282,.517,.027)])
    spike((-.11+f,.287,.482),(-.277+f,.303,.338),(-.365+f,.27,.267),.03,hide)
    muscle([(-.24+f,.263,.061,.041),(-.16+f,.264,.084,.094,.075),(-.07+f,.268,.063,.098,.055),(.002+f,.27,.044,.07,.036)],black)
    for i in range(4):
        y=.268+.05*(i-1.5)
        x=.022+f-.015*abs(i-1.5)
        muscle([(x-.136,y,.073,.031),(x-.05,y,.064,.034,.05),(x,y,.041,.029,.037),(x+.017,y,.028,.023)],hide,8)
        spike((x,y,.046),(x+.047,y,.037),(x+.078,y,.002),.021,bone)
    # Long reaching arms, visible triceps and supinator
    u=.087*s
    muscle([(-.093,.189,1.42,.103,.103),(-.012,.308,1.349,.145,.175),(-.007,.38,1.237,.122,.119),(-.064,.425,1.097,.079,.096),(-.109,.463,1.013,.078,.087),(-.029,.496,.92,.091,.112),(.083+u,.519,.803,.066,.074),(.18+u,.538,.722,.046,.053),(.226+u,.535,.661,.049,.066)],n=17)
    muscle([(.002,.333,1.308,.061),(.051,.421,1.185,.069),(-.035,.473,1.026,.034)])
    muscle([(-.09,.495,1.027,.047),(-.019,.566,.921,.045),(.193+u,.569,.71,.018)])
    muscle([(.16+u,.541,.742,.04),(.23+u,.544,.66,.063,.077),(.251+u,.534,.593,.048,.082)],black)
    for i in range(5):
        x=.194+u+i*.04
        y=.547+.014*sin(i)
        z=.593-.018*sin(i)
        if i==4:
            muscle([(.215+u,.506,.689,.035),(.313+u,.452,.644,.03),(.338+u,.442,.578,.017)],hide,9)
            spike((.337+u,.442,.589),(.337+u,.431,.542),(.297+u,.43,.516),.018,bone)
        else:
            muscle([(.19+u,.549,.696,.02),(x,y,z,.024),(x+.03,y+.007,z-.082,.021),(x+.023,y-.023,z-.122,.016)],hide,9)
            spike((x+.021,y-.021,z-.108),(x+.018,y-.037,z-.165),(x-.017,y-.085,z-.18),.016,bone)
    for i in range(5):
        z=1.338-i*.063
        x=.202-i*.009
        muscle([(-.113,.258-.019*i,z,.034),(.04,.294-.019*i,z-.026,.025),(x-.047,.166-.015*i,z-.079,.019),(x-.063,.024,z-.091,.007)],hide,8)
    # Swept locks and bony shoulder scutes
    for i in range(7):
        a=i/6
        x=.16-.37*a
        y=.154+.203*sin(a*2.1)
        z=1.558-.18*a
        spike((x,y,z),(x-.129,y+.061,z+.092),(x-.361,y+.135,z+.19-.212*a),.079,bone if i%3==1 else black)
    for i in range(67):
        a=R.random()
        x=.358-.619*a
        y=.132+.241*a+R.uniform(-.033,.035)
        z=1.514-.219*a+R.uniform(-.107,.13)
        h=R.uniform(.109,.228)
        spike((x,y,z),(x-h*.36,y+.072,z-.054),(x-h,y+.088,z-h),R.uniform(.026,.056),black if i%4 else hide)
    for i in range(16):
        t=R.random()
        x=-.069+.219*t
        z=1.038-.308*t
        spike((x,.503,z),(x-.035,.576,z+.013),(x-.154,.617,z+.059),.037,bone if i%6==0 else black)
    for j in range(45):
        t=R.random()
        x=-.125+.127*t
        z=.742-.19*t
        spike((x,.239,z),(x-.074,.305,z-.063),(x-.123-R.random()*.078,.289,z-.136),R.uniform(.018,.037),hide if j%3 else black)
    for j in range(24):
        t=R.random()
        x=-.058+.051*t
        z=1.417-.157*t
        spike((x,.362,z),(x-.076,.458,z-.052),(x-.191-R.random()*.083,.493,z-.104),R.uniform(.024,.058),black if j%2 else hide)
    for j in range(4):
        z=1.315-j*.059
        x=.22-.012*j
        muscle([(-.045,.293-j*.014,z,.03),(.089,.245-j*.016,z-.024,.034),(x,.129-j*.009,z-.079,.016),(x-.024,.003,z-.107,.007)],hide,9)
    spike((-.24+f,.267,.319),(-.315+f,.304,.325),(-.41+f,.315,.334),.03,bone)
# Exposed cranial vault and snapped upper snout
sweep(hide,[(.221,0,1.47,.129,.155),(.344,0,1.465,.185,.187),(.47,0,1.459,.161,.154),(.541,0,1.44,.125,.099)],18)
sweep(bone,[(.328,0,1.515,.153,.13),(.452,0,1.509,.159,.135),(.545,0,1.466,.112,.084),(.616,0,1.418,.087,.071),(.741,0,1.367,.09,.066),(.805,0,1.342,.063,.042)],14,rough=.056)
sweep(black,[(.745,0,1.382,.079,.04),(.784,0,1.37,.083,.051),(.837,0,1.342,.055,.036)],10)
sweep(black,[(.421,0,1.319,.095,.103),(.543,0,1.281,.081,.058),(.658,0,1.199,.065,.031),(.757,0,1.146,.046,.018)],12)
for s in [-1,1]:
    muscle([(.371,.124,1.423,.044),(.484,.112,1.287,.052),(.61,.071,1.179,.029),(.746,.041,1.126,.027),(.775,.008,1.143,.024)],bone)
    muscle([(.39,.111,1.416,.045),(.484,.162,1.406,.034),(.564,.092,1.373,.026),(.724,.073,1.312,.021),(.801,.038,1.299,.018)],bone)
    muscle([(.41,.115,1.488,.062),(.48,.14,1.501,.055),(.548,.101,1.482,.038)],black)
    muscle([(.465,.181,1.509,.017),(.509,.165,1.492,.022),(.545,.138,1.486,.009)],eyes,9)
    spike((.564,.087,1.488),(.475,.156,1.558),(.286,.211,1.655),.041,bone)
    spike((.345,.115,1.564),(.267,.19,1.675),(.132,.243,1.755),.066,black)
    spike((.436,.143,1.545),(.305,.205,1.714),(.068,.235,1.837),.047,bone)
    for i in range(8):
        x=.549+i*.033
        z=1.391-(x-.55)*.444
        h=.112 if i==6 else .029+R.random()*.021
        spike((x,.071,z),(x+.009,.073,z-h*.59),(x-.012,.069,z-h),.02 if i==6 else .012,bone)
        z=1.301-(x-.55)*.68
        h=.073 if i==5 else .033
        if i<7:spike((x,.06,z-.024),(x+.012,.058,z+h*.31),(x+.026,.055,z+h*.85),.015,bone)
b.ops.object.select_all(action='SELECT')
b.context.view_layer.objects.active=list(scene.objects)[0]
b.ops.object.convert(target='MESH')
b.ops.object.join()
o=b.context.object
o.name=o.data.name='SM_BeastRevision'
for j,lo,hi in [(0,-.6871,.83665),(1,-.661,.661),(2,0,1.8577)]:
    p=min(v.co[j] for v in o.data.vertices)
    q=max(v.co[j] for v in o.data.vertices)
    for v in o.data.vertices:v.co[j]=lo+(hi-lo)*(v.co[j]-p)/(q-p)
b.ops.object.mode_set(mode='EDIT')
b.ops.mesh.select_all(action='SELECT')
b.ops.mesh.normals_make_consistent(inside=False)
b.ops.mesh.quads_convert_to_tris()
b.ops.object.mode_set(mode='OBJECT')
uv=o.data.uv_layers.new()
for p in o.data.polygons:
    k=max(range(3),key=lambda i:abs(p.normal[i]))
    for index in p.loop_indices:
        v=o.data.vertices[o.data.loops[index].vertex_index].co
        uv.data[index].uv=(v[(k+1)%3]/2.4,v[(k+2)%3]/2.4)
o.data.calc_loop_triangles()
count=len(o.data.loop_triangles)
print(count, list(o.dimensions), [m.name for m in o.data.materials])
if not draft:
    assert count<50000
    b.ops.export_scene.fbx(filepath=os.path.join(root,o.name+'.fbx'), use_selection=True, object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
def aim(o,pos,target):
    o.location=pos
    o.rotation_euler=(Vector(target)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
def light(pos,color,power,size,target=(0,0,1.22)):
    l=b.data.lights.new('Area','AREA')
    l.energy=power
    l.color=color
    l.shape='DISK'
    l.size=size
    aim(obj('Area',l),pos,target)
light((-1,.295,2.18),(1,.395,.123),185,.52)
light((1.4,-1.1,2.12),(.65,.78,1),135,.88)
light((.7,.58,1.45),(.37,.55,1),64,.52)
light((-.76,-.37,.39),(1,.35,.11),8,.42)
c=b.data.cameras.new('Camera')
scene.camera=obj('Camera',c)
aim(scene.camera,(4.67,-3.16,2.19),(0,0,.94))
c.lens=86
c.dof.use_dof=False
c.dof.focus_distance=5.15
c.dof.aperture_fstop=4.8
scene.render.resolution_x=1152
scene.render.resolution_y=1344
scene.render.resolution_percentage=55 if draft else 76
scene.render.filepath=os.path.join(root,'draft.png' if draft else 'BeastRevision.png')
if not draft:b.ops.wm.save_as_mainfile(filepath=os.path.join(root,'BeastRevision.blend'),compress=True)
b.ops.render.render(write_still=True)
