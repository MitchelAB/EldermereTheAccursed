"""Temporary route silhouettes only. No Stage 7 creature definitions.
Blender 5.3 in background mode. +X forward, sole plane Z0, metres.
"""
from pathlib import Path
from math import sin, cos, pi
import bpy
import bmesh
from mathutils import Vector

ROOT=Path(__file__).resolve().parent
HIDE,HORN,DARK,EYE=range(4)
PALETTE=[('IntroHide',(.092,.054,.038)),('IntroKeratin',(.324,.241,.158)),
         ('IntroShadow',(.014,.012,.015)),('IntroEyes',(.75,.056,.012))]
verts,faces,slots=[],[],[]


def sweep(rows,slot=HIDE,s=1,n=12):
    # Transport the section frame along curved horns and bent limbs.
    centres=[Vector((x,s*y,z)) for x,y,z,*_ in rows]
    ref=Vector((0,1,0))
    base=len(verts)
    faces.append(tuple(range(base,base+n))[::-1])
    for i,(p,row) in enumerate(zip(centres,rows)):
        axis=(centres[min(i+1,len(rows)-1)]-centres[max(0,i-1)]).normalized()
        if abs(ref.dot(axis))>.98:
            ref=Vector((1,0,0)) if abs(axis.x)<.9 else Vector((0,0,1))
        ref=(ref-axis*axis.dot(ref)).normalized()
        other=axis.cross(ref)
        for j in range(n):
            t=j*2*pi/n
            verts.append(p+ref*row[3]*cos(t)+other*row[-1]*sin(t))
            if i:
                a=base+n*(i-1)
                u,v=a+j,a+(j+1)%n
                faces.append((u,v,v+n,u+n))
    faces.append(tuple(range(len(verts)-n,len(verts))))
    slots.extend([slot]*(len(faces)-len(slots)))


def oval(x,y,z,l,w,h,slot=HIDE,s=1):
    rows=[]
    for j in range(13):
        t=(j/12-.5)*pi*.97
        rows.append((x+l*sin(t),y,z,w*cos(t),h*cos(t)))
    sweep(rows,slot,s,18)


def digit(x,y,s):
    for k in (-1,1):
        yy=y+k*.033
        sweep([(x,yy,.113,.032,.05),(x,yy,.078,.034,.062),
               (x,yy,.014,.035,.081),(x,yy,0,.032,.074)],DARK,s,9)


def ungulate(stag):
    h=1.09 if stag else .78
    bulk=1 if stag else 1.14
    sweep([(-.86,0,h+.019,.124,.139),(-.728,0,h+.033,.262,.282),
           (-.495,0,h,.278,.306),(-.265,0,h+.027,.228*bulk,.24*bulk),
           (.051,0,h,.282*bulk,.315*bulk),(.349,0,h,.288*bulk,.364*bulk),
           (.502,0,h+.052,.238*bulk,.32*bulk),(.583,0,h+.058,.159,.18)],HIDE,1,24)
    sweep([(-.756,0,h+.213,.057),(-.882,0,h+.132,.066),
           (-.929,0,h-.036,.024 if stag else .042)],DARK)
    for s in (-1,1):
        # Shoulder, rearward elbow, carpus, fetlock and paired cloven toes.
        f=.091*s
        sweep([(.398,.132,h+.23,.137,.181),(.369,.178,h,.151,.19),
               (.293,.204,h*.776,.102,.126),(.353+f*.4,.208,h*.595,.071,.089),
               (.432+f,.211,h*.412,.056,.066),(.419+f,.213,.209,.038,.041),
               (.41+f,.213,.164,.046,.054),(.466+f,.213,.082,.052,.042)],HIDE,s)
        digit(.491+f,.213,s)
        # Hindquarters fold forwards at stifle and back at the raised hock.
        sweep([(-.626,.142,h+.211,.129,.159),(-.608,.167,h,.15,.209),
               (-.551,.195,h*.808,.132,.178),(-.437-f*.34,.206,h*.659,.105,.114),
               (-.616-f*.73,.217,h*.524,.087,.091),(-.728-f,.223,h*.385,.057,.072),
               (-.677-f,.228,.207,.041,.049),(-.651-f,.228,.154,.051,.053),
               (-.594-f,.228,.083,.054,.043)],HIDE,s)
        digit(-.582-f,.228,s)
    if stag:
        sweep([(.313,0,1.226,.229,.243),(.49,0,1.359,.219,.239),
               (.628,0,1.515,.166,.186),(.726,0,1.693,.13,.136)],HIDE,1,18)
        sweep([(.656,0,1.708,.113,.115),(.783,0,1.725,.145,.146),
               (.914,0,1.673,.116,.101),(1.056,0,1.579,.075,.078),
               (1.147,0,1.545,.063,.055)],HIDE,1,18)
        oval(1.137,0,1.563,.051,.069,.048,DARK)
        sweep([(.782,0,1.628,.096,.078),(.939,0,1.537,.077,.053),
               (1.112,0,1.498,.053,.023)],DARK)
        for s in (-1,1):
            oval(.867,.124,1.724,.043,.022,.026,DARK,s)
            oval(.878,.141,1.729,.022,.011,.011,EYE,s)
            sweep([(.719,.094,1.756,.033),(.658,.217,1.824,.043,.062),
                   (.575,.314,1.884,.006)],HIDE,s)
            sweep([(.758,.081,1.809,.049),(.716,.171,1.966,.042),
                   (.569,.296,2.106,.038),(.394,.429,2.177,.032),
                   (.298,.482,2.294,.024),(.29,.466,2.474,.003)],HORN,s)
            for i,(x,y,z,reach) in enumerate(((.719,.159,1.947,.207),(.625,.254,2.048,.225),
                                              (.489,.356,2.14,.173),(.358,.452,2.216,.156))):
                rise=.277+.03*sin(i*2+s)
                sweep([(x,y,z,.032),(x+reach*.61,y+.015,z+rise*.36,.021),
                       (x+reach,y+.05,z+rise,.003)],HORN,s,8)
    else:
        sweep([(.261,0,.861,.242,.263),(.473,0,.931,.251,.24),
               (.639,0,1.062,.214,.221),(.715,0,1.079,.179,.165)],HIDE,1,20)
        sweep([(.617,0,1.125,.143,.121),(.746,0,1.113,.175,.196),
               (.857,0,1.048,.143,.156),(.929,0,.895,.11,.109),
               (.967,0,.825,.088,.075)],DARK,1,19)
        oval(.987,0,.829,.061,.092,.052,DARK)
        for s in (-1,1):
            oval(.861,.126,1.093,.033,.019,.015,EYE,s)
            sweep([(.713,.125,1.119,.061),(.683,.261,1.051,.049),
                   (.638,.381,1.039,.005)],HIDE,s)
            # Spiral horns widen laterally to clear the eye sockets.
            rows=[]
            for j in range(39):
                u=j/38
                theta=1.027+u*5.415
                radius=.307-.147*u
                width=(.114-.104*u)*(.95+.067*cos(j*pi))
                rows.append((.63+radius*cos(theta),.147+.296*u,
                             1.047+radius*sin(theta),width,width*.92))
            sweep(rows,HORN,s,14)
            for i in range(7):
                x=-.54+i*.142
                sweep([(x,.204,.98,.08), (x-.031,.267,.791,.073),
                       (x-.091,.258,.578+.031*cos(i),.011)],HIDE,s,9)


def spider():
    oval(-.501,0,.718,.608,.484,.445,HIDE)
    oval(.287,0,.597,.465,.397,.289,DARK)
    for s in (-1,1):
        # Four limb pairs radiate from the cephalothorax. Femora peak above
        # the abdomen before the narrowing tibiae and tarsi meet the ground.
        for i,(x,reach,height) in enumerate(((1.363,.93,1.159),(.783,1.467,1.242),
                                            (-.572,1.558,1.274),(-1.343,1.069,1.151))):
            start=.539-.17*i
            knee=x*.775+.095
            mid=reach*.604
            sweep([(start,.183,.556,.117),(start,.397,.562,.108),
                   (knee*.5+start*.5,.19+mid*.5,.5*(height+.52),.094),
                   (knee,mid,height,.065)],HIDE,s)
            oval(knee,mid,height,.092,.084,.091,DARK,s)
            sweep([(knee,mid,height,.079),(knee+.075*x,mid+.126,height-.119,.072),
                   (x*.981,reach*.902,.48,.051),(x,reach,.133,.033),
                   (x*.973,reach*.979,.048,.027),(x*.941,reach*.952,.014,.013)],DARK,s)
            for j in range(2):
                sweep([(knee,mid,height-.044,.029),
                       (knee-.056+.108*j,mid+.053,height+.109-.04*j,.002)],DARK,s,6)
        for j in range(4):
            oval(.717-.036*j,.048+.068*j,.664+.035*j,.035,.029,.031,EYE,s)
        sweep([(.608,.093,.541,.104),(.775,.092,.493,.085),
               (.831,.092,.391,.041),(.778,.052,.292,.003)],HORN,s)
        sweep([(.561,.232,.531,.072),(.764,.344,.509,.058),
               (.896,.294,.308,.046),(.983,.231,.27,.012)],DARK,s)
        sweep([(-.922,.127,.66,.089),(-1.125,.153,.575,.033)],DARK,s)
    lowest=min(p.z for p in verts)
    for p in verts:
        p.z-=lowest


def finish(name):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    for mat in materials:
        mesh.materials.append(mat)
    mesh.polygons.foreach_set('material_index',slots)
    verts.clear()
    faces.clear()
    slots.clear()
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.normal_update()
    uv=bm.loops.layers.uv.new('UV0')
    for f in bm.faces:
        f.smooth=True
        axis=max(range(3),key=lambda k:abs(f.normal[k]))
        for loop in f.loops:
            p=loop.vert.co
            loop[uv].uv=(p[(axis+1)%3]/2.4,p[(axis+2)%3]/2.4)
    bm.to_mesh(mesh)
    bm.free()
    obj=bpy.data.objects.new(name,mesh)
    obj['status']='Temporary routing silhouette. Stage 7 deferred.'
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(ROOT/(name+'.fbx')),use_selection=True,
                             apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
                             axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
    return obj


def verify(name):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(name+'.fbx')))
    obj,=bpy.context.scene.objects
    assert obj.location.length<.0001 and len(obj.data.uv_layers)==1
    assert [m.name for m in obj.data.materials]==[k for k,c in PALETTE]
    assert {f.material_index for f in obj.data.polygons}==set(range(4))
    points=[obj.matrix_world@v.co for v in obj.data.vertices]
    assert abs(min(p.z for p in points))<.0001
    assert all(points[i].x>0 for f in obj.data.polygons if f.material_index==EYE for i in f.vertices)
    print('Verified',name,obj.dimensions[:],len(obj.data.loop_triangles),'triangles')


if __name__=='__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.context.scene.unit_settings.system='METRIC'
    materials=[]
    for label,colour in PALETTE:
        mat=bpy.data.materials.new(label)
        mat.diffuse_color=(*colour,1)
        mat.roughness=.81
        materials.append(mat)
    ungulate(True)
    finish('SM_IntroStag').location.y=-2.
    ungulate(False)
    finish('SM_IntroRam')
    spider()
    finish('SM_IntroSpider').location.y=3.
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'IntroBossBlockouts.blend'),compress=True)
    for name in ('SM_IntroStag','SM_IntroRam','SM_IntroSpider'):
        verify(name)
