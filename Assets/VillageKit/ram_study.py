"""Stonebrook temporary ram study. Blender 5.3 -b -t 2 -P ram_study.py"""
import sys, random
from math import pi, sin, cos
from pathlib import Path
import bpy as b
from mathutils import Vector
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import bosses as kit

b.ops.wm.read_factory_settings(use_empty=True)
b.context.preferences.filepaths.save_version=0
b.context.preferences.filepaths.file_preview_type='NONE'
scene=b.context.scene
scene.unit_settings.system='METRIC'
scene.render.threads_mode='FIXED'
scene.render.threads=2
kit.materials=[]
for label,c in kit.PALETTE:
    mat=b.data.materials.new(label)
    mat.diffuse_color=(*c,1)
    mat.roughness=.81
    mat.use_nodes=True
    bs=mat.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=(*c,1)
    bs.inputs['Roughness'].default_value=.79
    if label=='IntroEyes':
        bs.inputs['Emission Color'].default_value=(*c,1)
        bs.inputs['Emission Strength'].default_value=2.1
    kit.materials.append(mat)
R=random.Random(2388)
rand=R.uniform
sw=kit.sweep
ov=kit.oval
hide,horn,black,eye=range(4)
sides=(-1,1)


from mathutils import noise
noise.seed_set(2388)
# Compact line of the back with a brindled mountain coat, raised forequarters
# and distinct weight-bearing wrist, heel, pastern and coronet.
sw([(-.838,0,.815,.079,.123),(-.785,0,.809,.197,.245),
    (-.653,0,.8,.236,.299),(-.489,0,.807,.243,.279),
    (-.308,0,.778,.245,.276),(-.09,0,.761,.283,.317),
    (.104,0,.76,.324,.351),(.304,0,.788,.309,.389),
    (.445,0,.817,.253,.331),(.586,0,.843,.145,.227)],n=26)
sw([(.29,0,.869,.261,.303),(.419,0,.924,.276,.304),
    (.541,0,.988,.247,.27),(.68,0,1.033,.195,.217)],n=22)
sw([(-.76,0,1.011,.064),(-.85,0,.979,.081),(-.9,0,.854,.044),
    (-.933,0,.772,.013)])
for s in sides:
    f=.088*s
    sw([(.253,.13,1.06,.124,.137),(.334,.17,.871,.147,.18),
        (.292,.18,.672,.116,.143),(.291+.27*f,.196,.578,.078,.113),
        (.371+.55*f,.207,.446,.058,.067),(.403+.8*f,.213,.351,.054,.059),
        (.406+.81*f,.214,.313,.043,.051),(.384+f,.214,.211,.036,.04),
        (.38+f,.214,.159,.048,.051),(.436+f,.214,.087,.048,.051)],hide,s,18)
    sw([(-.623,.116,1.061,.09,.107),(-.623,.149,.878,.137,.194),
        (-.599,.161,.731,.154,.209),(-.498-.22*f,.194,.573,.107,.154),
        (-.487-.42*f,.207,.505,.089,.097),(-.602-.75*f,.227,.416,.066,.069),
        (-.691-f,.228,.34,.05,.056),(-.684-f,.228,.292,.041,.052),
        (-.628-f,.228,.172,.048,.049),(-.575-f,.228,.081,.051,.044)],hide,s,18)
    sw([(-.675,.239,.874,.048),(-.679,.244,.711,.069),
        (-.567-.56*f,.224,.453,.055)],hide,s)
    sw([(.319,.222,1.042,.072),(.407,.232,.876,.078),
        (.341,.238,.564,.054)],hide,s)
# Roman nose, tapered lower jaw and the deep masseter behind each cheek.
sw([(.58,0,1.114,.124,.127),(.707,0,1.101,.178,.195),
    (.79,0,1.076,.167,.181),(.861,0,1.04,.13,.146),
    (.925,0,.958,.102,.119),(.966,0,.886,.08,.093),
    (.983,0,.827,.074,.063)],black,1,22)
sw([(.706,0,.995,.096,.125),(.809,0,.908,.099,.094),
    (.879,0,.827,.067,.074),(.941,0,.771,.069,.039)],black)
for s in sides:
    ov(.746,.111,1.004,.092,.066,.101,black,s)
    sw([(.766,.132,1.138,.039),(.849,.135,1.117,.031),
        (.897,.098,1.077,.027)],black,s)

mesh=b.data.meshes.new('Musculature')
mesh.from_pydata(kit.verts,[],kit.faces)
body=b.data.objects.new('Musculature',mesh)
b.context.collection.objects.link(body)
b.context.view_layer.objects.active=body
body.select_set(True)
mesh.remesh_voxel_size=.011
b.ops.object.voxel_remesh()
for mod in ('SMOOTH','DECIMATE'):
    modifier=body.modifiers.new(mod,mod)
    if mod=='SMOOTH':
        modifier.factor=.65
        modifier.iterations=4
    else:
        # Multi-scale matted fleece on the trunk. Keep face and cannon bones clean.
        mesh=body.data
        points=[]
        for v in mesh.vertices:
            co=v.co.copy()
            x,y,z=co
            falloff=min(1,max(0,(z-.395)*8),max(0,(.68-x)*12))
            q=Vector((x*11,y*10,z*7))
            d=noise.voronoi(q)[0]
            depth=.035*min(.43,d[1]-d[0])+.014*noise.noise(q*2.)+.006*noise.noise(q*5.)
            points.append(co+v.normal*falloff*depth)
        for v,p in zip(mesh.vertices,points):
            v.co=p
        mesh.update()
        modifier.ratio=min(1,15800/len(body.data.polygons))
    b.ops.object.modifier_apply(modifier=mod)
kit.verts[:]=[v.co.copy() for v in body.data.vertices]
kit.faces[:]=[tuple(p.vertices) for p in body.data.polygons]
kit.slots[:]=[black if p.center.x>.673+.03*sin(p.center.z*24.) else hide for p in body.data.polygons]
# Place locks on the surface itself, following gravity and the lay of the hair.
patches=[(p.center.copy(),p.normal.copy()) for p in body.data.polygons
         if .496<p.center.z and p.center.x<.59 and p.normal.z<.67]
b.data.objects.remove(body,do_unlink=True)

# Cloven toes with splayed tips, coronet, dewclaws and a tendon behind the cannon.
def foot(x,y,s):
    for k in sides:
        sw([(x-.031,y+k*.02,.108,.021,.028),(x-.023,y+k*.025,.082,.024,.047),
            (x+.007,y+k*.031,.029,.029,.071),(x+.014,y+k*.032,.009,.028,.078),
            (x+.015,y+k*.032,0,.026,.072)],black,s,12)
        sw([(x-.093,y+k*.025,.173,.018),(x-.105,y+k*.029,.149,.014),
            (x-.118,y+k*.033,.128,.003)],black,s,7)
    sw([(x-.047,y,.179,.033),(x-.022,y,.116,.049,.052),
        (x-.016,y,.079,.054,.048)],hide,s)

def tuft(a,bend,end,width,mat,s):
    sw([(*a,width,width*.62),(*bend,width*.72,width*.34),(*end,.001)],mat,s,6)


for point,normal in R.sample(patches,min(368,len(patches))):
    length=rand(.067,.146)
    drift=Vector((rand(-.058,.008),rand(-.015,.015),-length))
    if point.x>.324:
        drift.x+=.047
    w=rand(.018,.046)
    tuft(point-normal*.017,point+normal*.016+drift*.4,
         point+normal*.029+drift,w,black if point.x>.41 and R.random()<.62 else hide,1)
# Paired open spirals turn back over the poll, flare below the ears,
# then sweep forward. Annuli and longitudinal keels break the taper.
def curl(s):
    rows=[]
    for i in range(113):
        t=i/112
        angle=1.17+(5.07+.083*s)*t
        radius=.309-.137*t**1.43
        x=.627+radius*cos(angle)+.011*sin(5*t)
        z=1.039+radius*sin(angle)-.129*(1.-min(1.,t*6.))**2
        y=.104+.359*t**.69+.027*sin(t*pi*2)
        phase=t*26.7+.17*sin(18*t)+.15*s
        bulge=.053*sin(phase*2*pi)+.024*cos(phase*4*pi)
        width=(.119-.105*t**1.36)*(1+bulge+rand(-.009,.009))
        if t>.979:
            width*=.56 if s==1 else 1.19
        rows.append((x,y,z,width,width*(.91+.09*t)))
    n=18
    start=len(kit.verts)
    sw(rows,horn,s,n)
    for i,(x,y,z,_,_) in enumerate(rows):
        mid=Vector((x,y*s,z))
        for j in range(n):
            theta=j*2*pi/n+.006*i
            v=kit.verts[start+i*n+j]
            v+=(v-mid)*(.11*cos(3*theta)+.029*sin(6*theta)+rand(-.009,.009))
    sw([(.727,.09,1.164,.108),(.724,.133,1.213,.125),
        (.715,.156,1.255,.121)],black,s,16)
    # A raised burr around the pedicle covers the horn/hide intersection.
    sw([(.726,.136,1.211,.119),(.718,.15,1.24,.137),
        (.713,.164,1.263,.134),(.707,.173,1.283,.118)],horn,s,20)

ov(.991,0,.838,.065,.087,.054,black)
sw([(1.044,0,.832,.007),(1.022,0,.805,.007),(.991,0,.78,.005)],hide)
for s in sides:
    curl(s)
    f=.088*s
    foot(.459+f,.214,s)
    foot(-.552-f,.228,s)
    sw([(.331+f,.214,.166,.018),(.349+f,.214,.269,.017),
        (.352+.79*f,.211,.368,.021)],hide,s)
    sw([(-.658-f,.228,.158,.018),(-.71-f,.225,.277,.018),
        (-.714-f,.228,.351,.019)],hide,s)
    # Tucked pinnae, narrow lacrimal groove, split lip and nostril surround.
    sw([(.662,.119,1.121,.049),(.671,.217,1.094,.039,.067),
        (.69,.301,1.073,.019,.037),(.711,.355,1.061,.002)],hide,s,13)
    sw([(.69,.191,1.099,.023),(.698,.243,1.088,.024,.044),
        (.716,.332,1.065,.004)],black,s)
    ov(.845,.134,1.077,.043,.025,.027,black,s)
    ov(.86,.153,1.082,.018,.009,.008,eye,s)
    sw([(.798,.148,1.111,.017),(.849,.144,1.109,.014),
        (.913,.099,1.077,.002)],hide,s)
    sw([(.871,.137,1.056,.007),(.907,.116,1.024,.005),
        (.927,.103,.982,.002)],hide,s)
    sw([(.816,.101,.894,.008),(.885,.077,.83,.009),
        (.961,.068,.791,.007),(1.011,.024,.784,.003)],black,s)
    sw([(.986,.069,.869,.009),(1.022,.067,.851,.009),
        (1.038,.052,.837,.005)],hide,s)
    # Corrupted ridgeline overtaking the withers, dark guard hair on the dewlap.
    for j in range(6):
        x=.298-j*.109
        z=1.169-.022*j
        w=rand(.034,.052)
        length=rand(.089,.157)
        sw([(x,.074,z-.061,w),(x-.043,.091,z+.019,w*.66),
            (x-.093,.108,z+length*.71,w*.33),(x-.153,.119,z+length,.002)],black,s,8)
    for j in range(51):
        x=rand(.474,.623)
        y=rand(.021,.185)
        z=rand(.74,.913)
        tuft((x-.049,y,z),(x+.014,y*1.1,z-.08),
             (x+rand(.006,.117),y,z-rand(.15,.296)),rand(.027,.056),black,s)
    for j in range(18):
        x=rand(.751,.877)
        y=rand(.008,.058)
        z=1.45-.72*x
        tuft((x,y,z),(x+.014,y,z-.079),
             (x-.038,y,z-rand(.087,.185)),rand(.018,.028),black,s)

for point in kit.verts:
    if point.z<.008:
        point.z=0.
name='SM_RamStudy'
obj=kit.finish(name)
obj['status']='Provisional Stonebrook ram study'
scene.world=b.data.worlds.new('Overcast')
scene.world.color=(.185,.201,.241)
def target(data,loc):
    o=b.data.objects.new(data.name,data)
    b.context.collection.objects.link(o)
    o.location=loc
    o.rotation_euler=(Vector((.06,0,.73))-o.location).to_track_quat('-Z','Y').to_euler()
    return o

for j,(loc,c,w) in enumerate([((3,-3,5),(1,.81,.65),510),((-2,2,4),(.72,.84,1),890),
                              ((-1,-3,1),(.65,.76,1),135)]):
    light=b.data.lights.new('Softbox'+str(j),'AREA')
    light.energy=w
    light.color=c
    light.size=3.
    target(light,loc)
scene.camera=target(b.data.cameras.new('Profile'),(3.47,-3.95,1.388))
scene.camera.data.lens=70
scene.render.engine='CYCLES'
scene.cycles.samples=5
scene.render.resolution_x=864
scene.render.resolution_y=716
scene.render.resolution_percentage=100
scene.render.filepath=str(kit.ROOT/'RamStudy.png')
b.ops.wm.save_as_mainfile(filepath=str(kit.ROOT/'RamStudy.blend'),compress=True)
b.ops.render.render(write_still=True)
kit.verify(name)

