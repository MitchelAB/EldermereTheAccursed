"""Briarhaven temporary stag study. Blender 5.3 -b -t 2 -P stag_study.py"""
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
R=random.Random(9256)
rand=R.uniform
sw=kit.sweep
ov=kit.oval
hide,horn,black,eye=range(4)
sides=(-1,1)

# Work up a continuous hide over the ribcage, scapulae, haunches and long neck.
sw([(-.848,0,1.138,.072,.112),(-.76,0,1.117,.207,.239),
    (-.649,0,1.119,.232,.282),(-.49,0,1.12,.218,.252),
    (-.33,0,1.108,.21,.24),(-.133,0,1.074,.249,.297),
    (.032,0,1.071,.277,.334),(.225,0,1.074,.26,.373),
    (.4,0,1.119,.226,.333),(.545,0,1.133,.148,.233)],n=28)
sw([(.24,0,1.211,.188,.256),(.409,0,1.303,.229,.262),
    (.521,0,1.414,.19,.246),(.61,0,1.526,.162,.192),
    (.696,0,1.653,.119,.146),(.723,0,1.72,.105,.121)],n=20)
sw([(.621,0,1.735,.061,.084),(.692,0,1.724,.119,.133),
    (.78,0,1.697,.135,.158),(.856,0,1.685,.114,.129),
    (.944,0,1.641,.084,.086),(1.053,0,1.583,.065,.069),
    (1.131,0,1.531,.072,.062)],n=20)
sw([(.751,0,1.602,.087,.085),(.866,0,1.552,.084,.061),
    (1.029,0,1.484,.054,.042),(1.125,0,1.461,.051,.025)])
for s in sides:
    f=.108*s
    sw([(.206,.102,1.394,.071,.059),(.324,.15,1.247,.114,.135),
        (.39,.16,1.051,.123,.164),(.309,.167,.847,.102,.138),
        (.326+.18*f,.171,.736,.081,.094),(.38+.55*f,.18,.584,.05,.076),
        (.41+.76*f,.183,.487,.045,.053),(.409+.82*f,.185,.445,.05,.055),
        (.402+.86*f,.185,.394,.035,.039),(.4+f,.186,.231,.03,.033),
        (.39+f,.186,.171,.044,.049),(.434+f,.186,.084,.048,.044)],hide,s,18)
    sw([(-.635,.143,1.332,.077,.099),(-.63,.159,1.19,.121,.175),
        (-.595,.158,1.038,.139,.229),(-.548,.167,.879,.123,.194),
        (-.454-.38*f,.178,.753,.085,.119),(-.528-.52*f,.188,.661,.08,.098),
        (-.661-.72*f,.199,.55,.046,.067),(-.737-f,.2,.46,.049,.063),
        (-.713-f,.2,.395,.038,.046),(-.66-f,.2,.209,.032,.033),
        (-.66-f,.2,.163,.043,.048),(-.606-f,.2,.084,.048,.04)],hide,s,18)
    sw([(-.687,.242,1.189,.04),(-.692,.239,1.05,.063),
        (-.602,.217,.817,.047),(-.586-.52*f,.196,.655,.033)],hide,s)
    sw([(.382,.233,1.07,.055),(.399,.196,.898,.055),
        (.383+.45*f,.192,.63,.038)],hide,s)
    sw([(.288,.164,1.132,.069),(.487,.18,1.335,.052),
        (.679,.109,1.659,.054)],hide,s)
    ov(.791,.096,1.625,.079,.048,.084,hide,s)
    sw([(.747,.09,1.767,.035),(.834,.122,1.754,.029),(.922,.101,1.708,.024)],hide,s)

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
        modifier.ratio=min(1,11800/len(body.data.polygons))
    b.ops.object.modifier_apply(modifier=mod)
kit.verts[:]=[v.co.copy() for v in body.data.vertices]
kit.faces[:]=[tuple(p.vertices) for p in body.data.polygons]
kit.slots[:]=[hide]*len(kit.faces)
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

sw([(-.768,0,1.304,.049),(-.867,0,1.227,.069),(-.926,0,1.093,.024)],black)
ov(1.136,0,1.547,.047,.07,.044,black)
for s in sides:
    f=.108*s
    foot(.459+f,.186,s)
    foot(-.578-f,.2,s)
    sw([(.371+.81*f,.186,.47,.021),(.375+.9*f,.186,.34,.017),
        (.355+f,.186,.17,.018)],hide,s)
    sw([(-.732-f,.20,.49,.024),(-.728-f,.2,.36,.016),(-.684-f,.2,.166,.018)],hide,s)
    # Long mobile pinnae, recessed eyes, socket margins and lips.
    sw([(.703,.086,1.727,.032),(.659,.181,1.77,.044,.065),
        (.608,.257,1.817,.033,.051),(.554,.337,1.867,.003)],hide,s,14)
    sw([(.689,.155,1.761,.016),(.678,.221,1.791,.03,.041),
        (.585,.309,1.854,.004)],black,s,10)
    ov(.863,.111,1.711,.056,.026,.034,black,s)
    ov(.872,.131,1.714,.019,.008,.008,eye,s)
    sw([(.805,.118,1.728,.013),(.863,.127,1.741,.015),(.937,.082,1.699,.007)],horn,s)
    sw([(.83,.128,1.686,.008),(.897,.118,1.681,.011),(.963,.081,1.639,.002)],black,s)
    sw([(.937,.064,1.538,.005),(1.039,.058,1.492,.008),
        (1.119,.058,1.478,.006),(1.161,.021,1.493,.004)],black,s)
    ov(1.157,.052,1.551,.018,.016,.011,hide,s)
    for j in range(7):
        u=j/6
        tuft((.71+.15*u,.094,1.633-.053*u),(.698+.147*u,.111,1.586-.056*u),
             (.652+.16*u,.102,1.526-.045*u),.027,black if not j%3 else hide,s)
    # Broken mantle of dark hair. Long locks under throat, shorter hackles above.
    for j in range(145):
        t=R.random()
        a=R.random()
        x=.49+.31*t-.104*a*a
        z=1.021+.495*t
        y=(.202-.074*t)*a
        d=rand(.071,.243)*(1.-.34*t)
        tuft((x-.037,y,z+.032),(x+.048,y*1.18,z-.046),
             (x+rand(-.04,.095),y*1.22,z-d),rand(.023,.063),black if j%5 else hide,s)
    for j in range(83):
        t=R.random()
        x=-.29+.96*t
        z=1.344+.146*t+.244*t**5
        y=rand(.004,.083)
        tuft((x,y,z-.099),(x-.049,y,z-.009),
             (x-rand(.08,.18),y*1.2,z+rand(.025,.1)),rand(.032,.057),black,s)
    for j in range(27):
        x=rand(-.24,.25)
        z=.748-.159*x
        y=rand(.015,.13)
        tuft((x,y,z+.081),(x-.024,y,z+.007),(x-.079,y,z-rand(.015,.077)),.029,hide,s)
    # Slivers of exposed ossification along the shoulder blades.
    for j in range(4):
        x=.387-j*.083
        z=1.341-j*.019
        sw([(x,.187,z-.119,.031),(x-.033,.231,z-.024,.026),
            (x-.096,.242,z+.059,.014),(x-.17,.251,z+.124-.017*j,.002)],black,s,8)
        sw([(x,.18,z-.091,.019),(x-.039,.239,z-.011,.015),
            (x-.062,.249,z+.017,.003)],horn,s,7)

    # Ridged coronet with pearling and weathered, forked crown.
    sw([(.742,.083,1.769,.058),(.722,.124,1.876,.061),
        (.71,.141,1.897,.074),(.708,.148,1.91,.046)],black,s,14)
    for i in range(13):
        a=2*pi*i/13
        ov(.71+.061*sin(a),.141+.058*cos(a),1.897,.013,.013,.016,horn,s)
    def branch(nodes):
        rows=[]
        for a,c in zip(nodes,nodes[1:]):
            for k in range(4):
                x,y,z,r=[u+(v-u)*k*.25 for u,v in zip(a,c)]
                rows.append((x+rand(-.004,.004),y+rand(-.004,.004),
                             z+rand(-.003,.003),r*rand(.94,1.07)))
        sw(rows+[nodes[-1]],horn,s,10)
    branch([(.735,.115,1.851,.055),(.691,.165,1.969,.049),
            (.608,.256,2.034,.042),(.462,.371,2.07,.041),
            (.302,.449,2.133,.036),(.218,.476,2.218,.029),
            (.169,.481,2.326,.019),(.184+.026*s,.447,2.461,.002)])
    branch([(.706,.161,1.938,.035),(.81,.182,1.988,.025),
            (.931,.165,2.059,.017),(.986,.126,2.17+.035*s,.002)])
    branch([(.633,.231,2.017,.031),(.691,.29,2.075,.024),
            (.787,.298,2.142,.018),(.827,.272,2.247+.022*s,.002)])
    branch([(.451,.373,2.072,.037),(.501,.37,2.182,.029),
            (.594,.345,2.307,.019),(.622,.284,2.418+.031*s,.002)])
    branch([(.292,.451,2.14,.032),(.315,.465,2.27,.024),
            (.379,.418,2.391,.016),(.383,.349,2.485-.021*s,.002)])
    branch([(.224,.475,2.209,.025),(.099,.449,2.268,.016),
            (.023,.382,2.375+.046*s,.002)])
    if s==1:
        branch([(.594,.343,2.301,.017),(.546,.352,2.368,.013),(.55,.335,2.44,.002)])
    else:
        branch([(.309,.456,2.251,.018),(.283,.408,2.34,.012),(.284,.339,2.391,.002)])

for point in kit.verts:
    if point.z<.008:
        point.z=0.
name='SM_StagStudy'
obj=kit.finish(name)
obj['status']='Provisional Briarhaven stag study'
scene.world=b.data.worlds.new('Overcast')
scene.world.color=(.185,.201,.241)
def target(data,loc):
    o=b.data.objects.new(data.name,data)
    b.context.collection.objects.link(o)
    o.location=loc
    o.rotation_euler=(Vector((.12,0,1.255))-o.location).to_track_quat('-Z','Y').to_euler()
    return o

for j,(loc,c,w) in enumerate([((3,-3,5),(1,.81,.65),510),((-2,2,4),(.72,.84,1),890),
                              ((-1,-3,1),(.65,.76,1),135)]):
    light=b.data.lights.new('Softbox'+str(j),'AREA')
    light.energy=w
    light.color=c
    light.size=3.
    target(light,loc)
scene.camera=target(b.data.cameras.new('Profile'),(3.32,-5.47,1.64))
scene.camera.data.lens=70
scene.render.engine='CYCLES'
scene.cycles.samples=5
scene.render.resolution_x=736
scene.render.resolution_y=801
scene.render.resolution_percentage=100
scene.render.filepath=str(kit.ROOT/'StagStudy.png')
b.ops.wm.save_as_mainfile(filepath=str(kit.ROOT/'StagStudy.blend'),compress=True)
b.ops.render.render(write_still=True)
kit.verify(name)
