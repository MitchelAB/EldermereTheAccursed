"""Original dungeon target study. Run with Blender 5.3 -b -t 2 -P crypt_target.py.

Metre units. +X is the impact side. Place over the existing hidden fixture
with yaw 180 and no collision. The red boss is centred 1.12 m above grade.
"""
from pathlib import Path
from random import Random
from math import tau, pi, sin, cos, sqrt
import bpy
import bmesh
from mathutils import Vector

ROOT=Path(__file__).resolve().parent
NAME='SM_CryptTarget'
Z=1.12
OAK,IRON,CORD,RED,BRASS=range(5)
PALETTE=[('TargetOak',(.114,.055,.024)),('TargetIron',(.039,.033,.029)),
         ('TargetCord',(.321,.215,.112)),('TargetOxide',(.312,.026,.014)),
         ('TargetBrass',(.298,.159,.057))]
verts,faces,slots=[],[],[]
rand=Random(1413).uniform


def loft(rings,slot):
    base=len(verts)
    n=len(rings[0])
    faces.append(tuple(range(base,base+n))[::-1])
    for i,ring in enumerate(rings):
        verts.extend(ring)
        if i:
            a=base+n*(i-1)
            for j in range(n):
                p,q=a+j,a+(j+1)%n
                faces.append((p,q,q+n,p+n))
    faces.append(tuple(range(len(verts)-n,len(verts))))
    slots.extend([slot]*(len(faces)-len(slots)))


def beam(start,end,w,d,slot=OAK,wear=.001):
    a,b=map(Vector,(start,end))
    axis=(b-a).normalized()
    guide=Vector((0,1,0)) if abs(axis.y)<.98 else Vector((1,0,0))
    v=(guide-axis*guide.dot(axis)).normalized()
    u=v.cross(axis)
    chamfer=min(w,d)*.084
    corners=[(-w/2+chamfer,-d/2),(w/2-chamfer,-d/2),(w/2,-d/2+chamfer),
             (w/2,d/2-chamfer),(w/2-chamfer,d/2),(-w/2+chamfer,d/2),
             (-w/2,d/2-chamfer),(-w/2,-d/2+chamfer)]
    rings=[]
    for t,scale in ((0,.945),(.036,1),(.51,1),(.971,1),(1,.952)):
        ring=[]
        for x,y in corners:
            ring.append(a.lerp(b,t)+u*(scale*x+rand(-wear,wear))+v*(scale*y+rand(-wear,wear)))
        rings.append(ring)
    loft(rings,slot)


def roundbar(path,radius,slot=IRON,n=8):
    points=list(map(Vector,path))
    ref=Vector((1,0,0))
    rings=[]
    for i,p in enumerate(points):
        axis=(points[min(i+1,len(points)-1)]-points[max(0,i-1)]).normalized()
        if abs(ref.dot(axis))>.99:
            ref=Vector((0,1,0))
        ref=(ref-axis*axis.dot(ref)).normalized()
        oth=axis.cross(ref)
        rings.append([p+radius*(ref*cos(tau*k/n)+oth*sin(tau*k/n)) for k in range(n)])
    loft(rings,slot)


def disc(profile,slot,y=0,z=Z,n=64):
    loft([[(x,y+r*cos(tau*i/n),z+r*sin(tau*i/n)) for i in range(n)]
          for x,r in profile],slot)


def rivet(x,y,z,r=.011,slot=BRASS):
    disc([(x-.009,r*.94),(x+.002,r),(x+r*.68,r*.68),(x+r*.8,r*.33)],slot,y,z,8)


def band(radius,profile,slot,n=80):
    # Turn a moulded annulus around the striking axis.
    loft([[(x,(radius+off)*cos(tau*i/n),Z+(radius+off)*sin(tau*i/n))
           for x,off in profile] for i in range(n+1)],slot)


def trestle():
    # Trestle feet, mortised tie, iron shoes and a rear kick brace.
    for s in (-1,1):
        y=s*.263
        beam((-.434,y,.066),(.385,y,.066),.108,.136,OAK,.002)
        for x in (-.37,.323):
            beam((x-.042,y,.067),(x+.042,y,.067),.134,.15,IRON,0)
        beam((-.086,y,.102),(-.018,s*.12,.947),.093,.088)
        beam((-.357,y,.112),(-.038,s*.181,.599),.065,.063)
        beam((.266,y,.12),(-.067,s*.229,.385),.059,.061)
        for x in (-.371,.325):
            roundbar([(x,y,.128),(x,y,.145)],.014,BRASS,8)
    beam((-.075,-.344,.174),(-.075,.344,.174),.124,.144)
    beam((-.052,0,.183),(-.052,0,1.597),.155,.143,OAK,.002)
    for z in (.282,.558,.817,1.296,1.466):
        beam((-.052,0,z-.029),(-.052,0,z+.029),.169,.157,IRON,.0003)
        rivet(.036,0,z)
    for z in (.91,1.307):
        beam((.033,-.359,z),(.033,.359,z),.086,.082)
    for s in (-1,1):
        beam((-.052,s*.051,.421),(-.052,s*.336,.903),.073,.075)
        beam((-.004,s*.319,.832),(-.004,s*.301,1.337),.087,.083)
        for z in (.869,1.311):
            rivet(.081,s*.309,z,.014)
    # Iron collar over the brace with two curled returns.
    for s in (-1,1):
        path=[]
        for i in range(30):
            t=i/29
            a=pi*.44+t*2.18*pi
            r=.116-.098*t
            path.append((.049,s*(.134+r*cos(a)),.636+r*sin(a)))
        roundbar(path,.011)
        rivet(*path[-1],.014)


def target():
    # Split oak staves, each clipped against the round backing.
    disc([(.068,.359),(.078,.376),(.166,.376),(.188,.37)],OAK)
    disc([(.178,.387),(.189,.39),(.196,.386)],IRON)
    for i in range(13):
        a=-.379+i*.758/13+.0012
        b=a+.758/13-.0024
        depth=rand(.201,.205)
        rings=[]
        for y,x in ((a,depth-.004),(a+.003,depth),((a+b)/2,depth+.001),
                    (b-.003,depth),(b,depth-.004)):
            h=sqrt(.38**2-y*y)
            rings.append([(.184,y,Z-h),(x,y,Z-h),(x,y,Z+h),(.184,y,Z+h)])
        loft(rings,OAK)
    band(.385,[(.065,-.017),(.065,.001),(.075,.009),(.195,.009),
               (.215,.004),(.219,-.018),(.21,-.026),(.185,-.027)],IRON)
    for x in (.089,.165):
        band(.393,[(x-.01,-.005),(x-.007,.003),(x,.007),(x+.007,.003),(x+.01,-.005)],BRASS)
    # Nested winds of coarse rope. The binding wraps run across their faces.
    for r in (.311,.326,.341,.355,.173,.187,.201):
        path=[]
        for i in range(97):
            a=tau*i/96
            radius=r+.0013*sin(6*a+r*91)
            path.append((.21+.0016*cos(a*13),radius*cos(a),Z+radius*sin(a)))
        roundbar(path,.008,CORD)
    for i in range(24):
        a=tau*i/24
        rivet(.216,.377*cos(a),Z+.377*sin(a),.009)
        if i%2==0:
            for offset in (-.018,.018):
                path=[]
                for r,x in ((.298,.203),(.307,.221),(.359,.221),(.368,.211)):
                    angle=a+offset+(r-.33)*.24
                    path.append((x,r*cos(angle),Z+r*sin(angle)))
                roundbar(path,.0037,IRON,6)
    # Hammered iron lancets and a worn red ring converge on a domed boss.
    band(.247,[(.202,-.025),(.211,-.023),(.212,.021),(.2,.024)],RED)
    for r in (.219,.275,.111):
        band(r,[(.201,-.007),(.216,-.006),(.219,.002),(.213,.006),(.201,.007)],BRASS)
    for j in range(12):
        a=tau*j/12
        def p(rad,t,x):
            return (x,rad*cos(a+t),Z+rad*sin(a+t))
        for s in (-1,1):
            roundbar([p(.108,s*.178,.213),p(.136,s*.171,.217),
                      p(.154,s*.104,.219),p(.169,0,.216)],.005,IRON,6)
        rivet(*p(.246,0,.212),.008,IRON)
    disc([(.196,.102),(.218,.105),(.225,.095),(.227,.088)],IRON)
    disc([(.222,.086),(.232,.085),(.242,.064),(.248,.036),(.249,.012)],RED)
    for j in range(8):
        a=tau*j/8
        rivet(.223,.095*cos(a),Z+.095*sin(a),.005)


def crown():
    # Pierced iron crest on the rear yoke, with paired pointed arches.
    for s in (-1,1):
        for k in range(2):
            path=[]
            for i in range(26):
                t=i/25
                path.append((.047,s*((.457-.05*k)*(1-t**1.79)),
                             1.107+(.602-.046*k)*t))
            roundbar(path,.022 if k==0 else .011,IRON,8)
        beam((.047,s*.457,1.102),(.047,s*.305,.832),.037,.043,IRON)
        beam((.047,s*.428,1.141),(.047,s*.272,1.141),.047,.047,IRON)
        for i in range(6):
            t=(i+.44)/6
            rivet(.07,s*.457*(1-t**1.79),1.107+.602*t,.012)
        roundbar([(.059,s*.205,1.475),(.059,s*.135,1.503),
                  (.059,s*.095,1.588),(.059,0,1.664)],.013,BRASS)
    roundbar([(.063,.067*cos(tau*i/32),1.56+.067*sin(tau*i/32))
              for i in range(33)],.012,IRON)
    loft([[((.051+r*cos(i*tau/8)),r*sin(i*tau/8),z) for i in range(8)]
          for r,z in ((.031,1.668),(.038,1.701),(.023,1.726),(.003,1.8))],BRASS)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.context.scene.unit_settings.system='METRIC'
    trestle()
    target()
    crown()
    mesh=bpy.data.meshes.new(NAME)
    mesh.from_pydata(verts,[],faces)
    for name,color in PALETTE:
        mat=bpy.data.materials.new(name)
        mat.diffuse_color=(*color,1)
        mat.roughness=.74
        mat.metallic=.71 if name in ('TargetIron','TargetBrass') else 0.
        mesh.materials.append(mat)
    mesh.polygons.foreach_set('material_index',slots)
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.normal_update()
    uv=bm.loops.layers.uv.new('UV0')
    for f in bm.faces:
        axis=max(range(3),key=lambda i:abs(f.normal[i]))
        for loop in f.loops:
            x,y,z=loop.vert.co
            u,v=((y,z),(-x,z),(x,y))[axis]
            loop[uv].uv=((u if f.normal[axis]>0 else -u)/2.4,v/2.4)
    bm.to_mesh(mesh)
    bm.free()
    obj=bpy.data.objects.new(NAME,mesh)
    bpy.context.collection.objects.link(obj)
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')),use_selection=True,
                             apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
                             axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'CryptTarget.blend'),compress=True)


def verify():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(NAME+'.fbx')))
    obj,=bpy.context.scene.objects
    pts=[obj.matrix_world@v.co for v in obj.data.vertices]
    print('Bounds',[(min(p[i] for p in pts),max(p[i] for p in pts)) for i in range(3)])
    print('Dimensions',obj.dimensions[:],len(obj.data.loop_triangles),'triangles')
    assert abs(min(p.z for p in pts))<.0001 and abs(obj.dimensions.z-1.8)<.0001
    assert obj.location.length<.0001 and len(obj.data.uv_layers)==1
    assert [m.name for m in obj.data.materials]==[k for k,c in PALETTE]
    assert {p.material_index for p in obj.data.polygons}==set(range(5))
    hit,point,normal,index=obj.ray_cast((1,0,Z),(-1,0,0))
    assert hit and abs(point.x-.249)<.001 and obj.data.polygons[index].material_index==RED
    print('Verified front boss',point[:],normal[:])


if __name__=='__main__':
    build()
    verify()
