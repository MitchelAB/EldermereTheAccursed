"""Provisional Mistwood silhouette. Blender 5.3 -b -t 2 -P spider_study.py"""
import sys
from pathlib import Path
from math import sin, cos, pi, tau
from random import Random
import bpy
from mathutils import Vector

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bosses as kit

NAME='SM_SpiderStudy'
SIZE=(2.770601,3.178524,1.380685)
hide,horn,black,eye=range(4)
sw=kit.sweep
rand=Random(7104).uniform
V=Vector


def burr(p,d,r,slot=black,s=1):
    sw([(*p,r),(*(p+d*.54),r*.54),(*(p+d),.0006)],slot,s,5)


def body():
    # Soft pear-shaped abdomen, narrow pedicel and broad, low prosoma.
    sw([(-1.122,0,.774,.046,.071),(-1.072,0,.822,.201,.222),
        (-.966,0,.858,.349,.341),(-.812,0,.873,.45,.421),
        (-.634,0,.865,.496,.455),(-.427,0,.826,.47,.425),
        (-.266,0,.766,.373,.336),(-.144,0,.72,.279,.276),
        (-.041,0,.658,.177,.181)],hide,n=36)
    sw([(-.251,0,.635,.18),(-.057,0,.607,.195),(.111,0,.545,.159)],black,n=20)
    sw([(-.153,0,.636,.161,.148),(-.094,0,.632,.273,.199),
        (.061,0,.622,.386,.223),(.23,0,.639,.412,.245),
        (.394,0,.665,.36,.249),(.519,0,.672,.292,.236),
        (.632,0,.643,.233,.195),(.713,0,.59,.154,.129)],black,n=32)
    for s in (-1,1):
        # The central dorsal depression separates radiating muscle ridges.
        for i in range(5):
            x=-.122+.133*i
            sw([(.148,.014,.851,.012),(.11+.044*i,.148,.852+.008*i,.035,.019),
                (x+.04,.28,.76+.01*i,.051,.024),(x,.36,.64,.016)],hide,s)
        sw([(.197,.032,.867,.028),(.358,.082,.887,.057,.033),
            (.512,.116,.865,.065,.044),(.61,.144,.789,.031)],black,s)
        # Follow the abdomen curvature with broken, caudally swept markings.
        for i in range(5):
            x=-.322-.114*i
            h=1.313-1.16*(x+.635)**2
            sw([(x,.024,h-.023,.037),(x-.031,.13,h-.024,.054,.021),
                (x-.092,.245,h-.063,.031,.014),(x-.124,.315,h-.126,.003)],black,s)
        for i in range(191):
            a=rand(-1.23,1.15)
            b=rand(-.91,1.55)
            normal=V((sin(a),cos(a)*cos(b),cos(a)*sin(b)))
            p=V((-.62+.49*normal.x,.482*normal.y,.853+.437*normal.z-.067*normal.x))
            burr(p,normal*rand(.056,.10)+V((-.075,0,-.012)),rand(.007,.017),
                 hide if i%3 else black,s)
        for i in range(5):
            x=-.79+.113*i
            sw([(x,.18,1.212-.81*(x+.65)**2,.016),
                (x-.063,.318,1.189-.86*(x+.59)**2,.024),
                (x-.112,.422,1.068-.89*(x+.56)**2,.013),
                (x-.136,.436,.916,.002)],black,s,9)
        for k in range(2):
            sw([(-.954,.082+k*.063,.625,.065),(-1.039,.104+k*.069,.574,.053),
                (-1.108,.116+k*.052,.512+.055*k,.025)],black,s)


def face(s):
    # Four pairs of inset lenses, including the larger forward-facing pair.
    for x,y,z,r in ((.720,.064,.784,.044),(.682,.173,.747,.028),
                    (.767,.043,.696,.019),(.727,.117,.688,.019)):
        sw([(x-.101,y,z-.058,r*.92),(x-.044,y,z-.018,r*1.48),(x,y,z,r*1.12),
            (x+.012,y,z,r*.77)],black,s,16)
        sw([(x+.007,y,z,r*.62),(x+.018,y,z,r*.47),(x+.023,y,z,r*.24),
            (x+.024,y,z,r*.05)],eye,s,14)
    sw([(.562,.087,.852,.037),(.638,.105,.823,.03),
        (.679,.15,.798,.018),(.688,.221,.745,.002)],hide,s)
    # Chelicerae end in short hinged hooks. Pedipalps tuck beside the mouth.
    sw([(.576,.103,.622,.091),(.685,.108,.576,.108),
        (.746,.116,.483,.096),(.743,.119,.417,.068),
        (.712,.116,.383,.043)],hide,s,18)
    sw([(.755,.124,.456,.041),(.794,.128,.389,.036),
        (.798,.106,.339,.027),(.776,.077,.309,.018),(.726,.039,.298,.002)],horn,s,12)
    for i in range(17):
        a=rand(-.9,1.3)
        p=V((.74+.072*cos(a),.11+.081*sin(a),rand(.447,.563)))
        burr(p,V((.034,.036*sin(a),rand(-.108,-.047))),.008,black,s)
    sw([(.49,.157,.572,.079),(.589,.266,.553,.069),(.718,.33,.602,.057),
        (.775,.334,.581,.053),(.848,.324,.478,.044)],black,s,14)
    sw([(.827,.327,.512,.051),(.896,.291,.436,.046),
        (.922,.237,.397,.038),(.905,.183,.375,.012)],hide,s)


def segment(a,b,width,slot,s,bristles):
    axis=(b-a).normalized()
    u=axis.cross(V((0,0,1))).normalized()
    v=axis.cross(u)
    profile=((0,.69),(.07,.95),(.18,1.),(.37,.947),(.79,.68),(.94,.74),(1,.55))
    sw([(*a.lerp(b,t),width*r,width*r*.93) for t,r in profile],slot,s,14)
    for i in range(bristles):
        t=rand(.08,.9)
        angle=rand(0,tau)
        normal=cos(angle)*u+sin(angle)*v
        p=a.lerp(b,t)+normal*width*(.78-.27*t)
        d=(normal*.75+axis*.78)*rand(.59,1.24)*width
        burr(p,d,width*.105,black,s)


def leg(i,s,x,y,z):
    # Seven articles from coxa to paired terminal claws. Offsets break mirror
    # symmetry while keeping the individual tarsi on the common sole plane.
    anchor=.496-.162*i
    x+=s*(.044-.021*i)
    y+=s*.019*cos(i)
    z+=s*.029*sin(i+1)
    coxa=V((anchor,.16,.547))
    trochanter=V((anchor+.061*(1.6-i),.387,.516))
    femur=V((anchor+.098*(1.6-i),.474,.586))
    patella=V((.748*x+.103,.638*y,z))
    tibia=patella+V((.066*x,.072*y,-.121))
    metatarsus=V((x*.984,y*.916,.513+.049*cos(i)))
    tarsus=V((x,y,.137))
    tip=V((x*.938,y*.941,.026))
    segment(coxa,trochanter,.109,hide,s,4)
    segment(trochanter,femur,.089,black,s,3)
    segment(femur,patella,.089,hide,s,28)
    ridge=(patella-femur).normalized().cross(V((0,0,1))).normalized()
    for k in (-1,1):
        sw([(*(femur.lerp(patella,t)+ridge*k*r),w) for t,r,w in (
            (.02,.056,.013),(.21,.082,.021),(.39,.078,.017),
            (.71,.069,.008),(.95,.061,.004))],black,s,8)
    segment(patella,tibia,.079,black,s,6)
    segment(tibia,metatarsus,.066,black,s,22)
    segment(metatarsus,tarsus,.036,hide,s,13)
    segment(tarsus,tip,.029,black,s,6)
    for node,r in ((femur,.079),(patella,.078),(metatarsus,.048)):
        sw([(*(node+V((0,0,r*t))),r*scale) for t,scale in
            ((-.96,.34),(-.64,.84),(-.17,1),(.41,.93),(.83,.61),(.98,.16))],black,s,12)
    for k in (-1,1):
        burr(tip+V((k*.009,0,0)),V((-.017*x,-.015*y,-.026)),.01,black,s)
    # Narrow tubercles at the outer hinge and paired tibial combs.
    for j in range(3):
        p=patella+V(((j-1)*.032,.017,.031))
        burr(p,V((.056*(j-1),.076,.086-.02*j)),.024,black,s)
    for j in range(5):
        p=tibia.lerp(metatarsus,.13+.152*j)
        burr(p+V((.012,.039,0)),V((.015,.079,-.088)),.013,black,s)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.render.threads_mode='FIXED'
    scene.render.threads=2
    kit.materials=[]
    for label,c in kit.PALETTE:
        m=bpy.data.materials.new(label)
        m.diffuse_color=(*c,1)
        if not m.node_tree:
            m.use_nodes=True
        bs=m.node_tree.nodes.get('Principled BSDF')
        bs.inputs['Base Color'].default_value=(*c,1)
        bs.inputs['Roughness'].default_value=.44 if label=='IntroShadow' else .72
        if label=='IntroEyes':
            bs.inputs['Emission Color'].default_value=(*c,1)
            bs.inputs['Emission Strength'].default_value=1.8
        kit.materials.append(m)
    body()
    for s in (-1,1):
        face(s)
        for i,goal in enumerate(((1.35,.927,1.228),(.717,1.459,1.256),
                                 (-.484,1.552,1.19),(-1.353,1.056,1.115))):
            leg(i,s,*goal)
    for axis,wanted in enumerate(SIZE):
        lo=min(v[axis] for v in kit.verts)
        hi=max(v[axis] for v in kit.verts)
        for p in kit.verts:
            p[axis]=(p[axis]-lo)*wanted/(hi-lo)-(wanted*.5 if axis<2 else 0)
    obj=kit.finish(NAME)
    obj['status']='Provisional Mistwood wetland spider study'
    scene.world=bpy.data.worlds.new('Overcast')
    scene.world.color=(.176,.201,.231)
    def point(data,loc):
        o=bpy.data.objects.new(data.name,data)
        bpy.context.collection.objects.link(o)
        o.location=loc
        o.rotation_euler=(V((0,0,.641))-o.location).to_track_quat('-Z','Y').to_euler()
        return o
    for loc,c,w in (((3,-3,4),(1,.79,.61),450),((-2,2,3),(.66,.84,1),720),
                    ((1,-3,1),(.65,.76,1),121)):
        source=bpy.data.lights.new('Softbox','AREA')
        source.energy=w
        source.color=c
        source.size=2.4
        point(source,loc)
    scene.camera=point(bpy.data.cameras.new('Study'),(5.31,-2.9,2.155))
    scene.camera.data.lens=52
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=5
    scene.render.resolution_x=928
    scene.render.resolution_y=576
    scene.render.resolution_percentage=100
    scene.render.filepath=str(kit.ROOT/'SpiderStudy.png')
    bpy.ops.wm.save_as_mainfile(filepath=str(kit.ROOT/'SpiderStudy.blend'),compress=True)
    bpy.ops.render.render(write_still=True)
    kit.verify(NAME)
    obj,=bpy.context.scene.objects
    assert all(abs(u-v)<.0001 for u,v in zip(obj.dimensions,SIZE))
    assert all(abs(min(v.co[i] for v in obj.data.vertices)+max(v.co[i] for v in obj.data.vertices))<.001
               for i in (0,1))


if __name__=='__main__':
    build()
