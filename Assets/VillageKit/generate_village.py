"""Original provisional Briarhaven exterior studies. Blender 5.3, metres, Z up."""
from pathlib import Path
from math import pi, sin, cos
from random import Random
import bpy
import bmesh
from mathutils import Vector

ROOT=Path(__file__).resolve().parent
OAK,REED,LIME,STONE,IRON=range(5)
PALETTE=[('VillageOak',(.108,.059,.031)),('VillageReed',(.286,.187,.081)),
         ('VillageLime',(.435,.372,.266)),('VillageStone',(.159,.161,.144)),
         ('VillageShadow',(.014,.012,.011))]
verts,faces,slots=[],[],[]
rand=Random(817).uniform


def loft(rings,slot):
    start=len(verts)
    n=len(rings[0])
    faces.append(tuple(range(start,start+n))[::-1])
    for k,ring in enumerate(rings):
        verts.extend(ring)
        if k:
            index=start+(k-1)*n
            for j in range(n):
                a,b=index+j,index+(j+1)%n
                faces.append((a,b,b+n,a+n))
    faces.append(tuple(range(len(verts)-n,len(verts))))
    slots.extend([slot]*(len(faces)-len(slots)))


def post(path,radii,slot=OAK,n=0,depth=None,wear=0):
    path=list(map(Vector,path))
    axis=(path[-1]-path[0]).normalized()
    ref=Vector((0,1,0)) if abs(axis.y)<.96 else Vector((1,0,0))
    b=(ref-axis*axis.dot(ref)).normalized()
    a=b.cross(axis)
    profile=[(cos(2*pi*j/n),sin(2*pi*j/n)) for j in range(n)] if n else [
        (-1,-.89),(-.89,-1),(.89,-1),(1,-.89),(1,.89),(.89,1),(-.89,1),(-1,.89)]
    loft([[p+a*(u*r+rand(-wear,wear))+b*(v*(depth or r)+rand(-wear,wear))
           for u,v in profile] for p,r in zip(path,radii)],slot)


def beam(a,b,w,d=None,slot=OAK):
    post([a,b],[w*.5]*2,slot,depth=(d or w)*.5)


def box(x,y,z,w,d,h,slot=OAK,wear=0):
    post([(x,y,z-h*.5),(x,y,z+h*.5)],[w*.5]*2,slot,depth=d*.5,wear=wear)


def foundation():
    box(0,0,.28,7.14,5.13,.55,STONE)
    for s in (-1,1):
        for k in range(3):
            for side,span in ((True,2.63),(False,3.62)):
                pos=-span
                while pos<span-.04:
                    length=min(span-pos,rand(.27,.73))
                    if span-pos-length<.19:
                        length=span-pos
                    u=pos+length*.5
                    if side:
                        x,y,w,d=s*3.54,u,.23,length-.007
                    else:
                        x,y,w,d=u,s*2.55,length-.007,.23
                    box(x,y,.0935+k*.187,w,d,.184,STONE,.014)
                    pos+=length
    for i in range(3):
        box(0,-2.96+i*.153,.043+i*.086,1.75-i*.08,.38,.086,STONE,.014)


def opening(x,s):
    # Dark inset with oak mullions, iron diamonds and outward folded shutters.
    y=s*2.613
    box(x,y,1.66,1.03,.077,1.05,IRON)
    for k in (-1,1):
        box(x+k*.523,y+s*.063,1.66,.09,.12,1.16)
        box(x,y+s*.067,1.66+k*.53,1.205,.197,.106)
        for j in range(3):
            box(x+k*(.686+.136*j),y+s*.044,1.66,.132,.073,1.03,wear=.002)
        for z in (1.32,2.01):
            box(x+k*.823,y+s*.099,z,.441,.061,.081)
    for k in (-1,1):
        for i in range(-3,4):
            offset=i*.26
            lo=max(-.47,-.47-offset)
            hi=min(.47,.47-offset)
            beam((x+lo,y+s*.04,1.66+k*(lo+offset)),
                 (x+hi,y+s*.04,1.66+k*(hi+offset)),.018,.022,IRON)
    box(x,y+s*.057,1.66,.085,.08,.995)
    box(x,y+s*.06,1.89,1.02,.09,.061)


def walls():
    box(0,0,1.68,7.04,5.18,2.26,LIME)
    for s in (-1,1):
        for z in (.63,2.7):
            box(0,s*2.589,z,7.31,.174,.169)
            box(s*3.541,0,z,.182,5.27,.17)
        for x in (-3.52,-.745,.745,3.52):
            box(x,s*2.58,1.66,.191,.198,2.24,wear=.009)
        for k in (-1,1):
            opening(k*2.105,s)
            beam((k*3.47,s*2.608,1.73),(k*2.535,s*2.608,2.69),.133,.117)
            beam((k*.78,s*2.611,1.928),(k*1.44,s*2.611,2.67),.114,.12)
        if s>0:
            beam((-.7,2.614,.66),(.7,2.614,2.65),.137,.12)
        # Gable plaster, crossed struts, a recessed shuttered loft opening.
        loft([[(x,-2.6,2.77),(x,2.6,2.77),(x,0,5.55)]
              for x in (s*3.41,s*3.538)],LIME)
        for y in (-1.45,0,1.45):
            box(s*3.535,y,1.658,.187,.161,2.205)
        for k in (-1,1):
            beam((s*3.59,k*2.55,2.73),(s*3.59,0,5.56),.16,.145)
            beam((s*3.56,k*2.53,.67),(s*3.56,k*1.48,2.63),.135,.13)
            beam((s*3.575,k*1.89,2.75),(s*3.575,k*.45,4.26),.116,.112)
            box(s*3.58,k*.447,3.61,.13,.128,1.83)
        box(s*3.59,0,4.263,.161,2.41,.152)
        box(s*3.59,0,4.89,.17,.148,1.19)
        box(s*3.57,0,3.61,.088,.8,1.076,IRON)
        box(s*3.63,0,3.05,.21,1.07,.118)
        for j in range(5):
            box(s*3.62,(j-2)*.153,3.615,.081,.138,1.035)
        box(s*3.67,0,3.61,.074,.79,.124)
        for k in (-1,1):
            beam((s*3.58,0,1.53),(s*3.58,k*1.12,2.67),.129,.122)


def entrance():
    box(0,-2.686,1.42,1.35,.099,2.4,IRON)
    for j in range(9):
        x=(j-4)*.134
        top=2.538-.49*abs(x)-.16*x*x
        box(x,-2.739,(top+.24)*.5,.131,.073,top-.24,wear=.001)
    for k in (-1,1):
        box(k*.657,-2.733,1.23,.131,.187,2.0)
        beam((k*.657,-2.731,2.188),(k*.316,-2.731,2.456),.144,.18)
        beam((k*.324,-2.731,2.451),(0,-2.731,2.611),.136,.18)
        box(k*.649,-2.746,.398,.174,.218,.297,STONE)
        beam((k*.7,-2.62,2.035),(k*.7,-3.098,2.637),.094,.1)
    for z in (.64,1.884):
        box(-.226,-2.798,z,.86,.045,.066,IRON)
        for i in range(4):
            post([(-.51+.186*i,-2.812,z),(-.51+.186*i,-2.84,z)],[.019,.013],IRON,8)
    box(.393,-2.802,1.227,.142,.053,.211,IRON)
    post([(.394,-2.818,1.234),(.394,-2.911,1.234)],[.026,.044],IRON,9)


def roof():
    # Uneven reed courses over a continuous pitched core. The lowest course
    # carries split sheaves for a ragged drip line at first-person eye height.
    for s in (-1,1):
        loft([[(x,0,5.524),(x,3.106*s,2.372),(x,3.17*s,2.59),(x,0,5.849)]
              for x in (-3.955,3.955)],REED)
        for j in range(11):
            x=(j-5)*.757
            beam((x,s*3.117,2.31),(x,0,5.46),.143,.134)
        for k in range(7):
            n=42
            for j in range(n):
                x=(j-(n-1)*.5)*7.91/n
                y=3.17-k*.451+rand(-.064,.054)
                if k==0 and s<0 and abs(x)<.98:
                    y-=.19*(1-abs(x))
                droop=.041*sin(1.97*x)+.022*sin(x*3.7)+rand(-.019,.019)
                z=5.928-y*1.023+droop
                rise=.66 if k<6 else .49
                loft([[(x+a*w,s*(y-b+h),z+b*1.023+h) for a,h in
                      ((-1,-.106),(-1,.006),(-.45,.032),(.55,.036),(1,.007),(1,-.106))]
                      for b,w in ((0,.114),(rise,.124))],REED)
                if k==0:
                    for u in range(5):
                        xx=x+rand(-.1,.1)
                        post([(xx,s*(y+.032),z-rand(.061,.164)),
                              (xx+.022,s*(y-.24),z+.277)],[.014,.027],REED,5)
        for x in (-3.901,3.901):
            beam((x,s*3.21,2.33),(x,0,5.655),.162,.174)
        beam((-3.925,2.928*s,2.433),(3.925,2.928*s,2.433),.146)
    post([(-4.022,0,5.81),(0,0,5.84),(4.022,0,5.811)],[.232,.243,.222],REED,12)
    for i in range(15):
        x=(i-7)*.542
        for s in (-1,1):
            beam((x-.157,s*.394,5.564),(x+.157,0,6.089),.042)
            beam((x+.157,s*.394,5.564),(x-.157,0,6.089),.039)
    # Offset stone chimney with an open rim and irregular cap courses.
    for j in range(10):
        for k in (-1,1):
            a,b=(k*.187,0) if j%2 else (0,k*.187)
            box(2.36+a,.753+b,4.68+j*.196,.37 if a else .749,.37 if b else .749,
                .193,STONE,.02)
    box(2.36,.753,6.51,.799,.803,.17,IRON)
    for s in (-1,1):
        box(2.36+s*.347,.753,6.617,.191,.899,.189,STONE,.009)
        box(2.36,.753+s*.347,6.617,.503,.191,.189,STONE,.009)


def fence():
    for j in range(11):
        x=(j-5)*.382
        h=rand(1.01,1.16)
        r=.074 if j%5==0 else .041
        post([(x,0,0),(x,0,.91),(x+rand(-.01,.01),.014,h-.056),
              (x+.006,.018,h)],[r,r*.85,r*.78,r*.17],OAK,8,wear=.002)
    for vertex in verts:
        if vertex.z<.01:
            vertex.z=0.
    for j in range(15):
        z=.129+.055*j
        path=[]
        radii=[]
        for k in range(21):
            x=(k-10)*.191
            y=cos(k*pi*.5+j*pi)*(.09 if k%10==0 else .066)
            path.append((x,y,z+rand(-.016,.016)))
            radii.append(rand(.021,.032))
        path.insert(0,(-2.,path[0][1]*.6,z))
        path.append((2.,path[-1][1]*.6,z))
        post(path,[.017]+radii+[.016],OAK,6)


def finish(name,count):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    for mat in mats[:count]:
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
    for face in bm.faces:
        axis=max(range(3),key=lambda i:abs(face.normal[i]))
        for loop in face.loops:
            x,y,z=loop.vert.co
            u,v=((y,z),(-x,z),(x,y))[axis]
            loop[uv].uv=((u if face.normal[axis]>0 else -u)/2.4,v/2.4)
    bm.to_mesh(mesh)
    bm.free()
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(ROOT/(name+'.fbx')),use_selection=True,
                             apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
                             axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
    return obj


def verify(name,count):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(name+'.fbx')))
    obj,=bpy.context.scene.objects
    bounds=[(min(p[i] for p in obj.bound_box),max(p[i] for p in obj.bound_box)) for i in range(3)]
    print(name,bounds,obj.dimensions[:],len(obj.data.loop_triangles),'triangles')
    assert [m.name for m in obj.data.materials]==[k for k,c in PALETTE[:count]]
    assert {p.material_index for p in obj.data.polygons}==set(range(count))
    assert obj.location.length<.001 and abs(bounds[2][0])<.001
    assert len(obj.data.uv_layers)==1
    assert abs(obj.dimensions.x-(8 if count==5 else 4))<.09


if __name__=='__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.context.scene.unit_settings.system='METRIC'
    mats=[]
    for label,colour in PALETTE:
        mat=bpy.data.materials.new(label)
        mat.diffuse_color=(*colour,1)
        mat.roughness=.83
        mats.append(mat)
    foundation()
    walls()
    entrance()
    roof()
    finish('SM_WatchCottage',5)
    fence()
    finish('SM_WattleFence',1).location.y=-5
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'VillageKit.blend'),compress=True)
    verify('SM_WatchCottage',5)
    verify('SM_WattleFence',1)
