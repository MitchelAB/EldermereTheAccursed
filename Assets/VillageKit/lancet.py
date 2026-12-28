"""Original recessed lancet and wall lantern studies. Metres, -Y out, Z0 sill.
Run with Blender 5.3 in background mode. Pass -- preview for a review render.
"""
from pathlib import Path
from random import Random
from math import pi, sin, cos, acos, tau
import sys
import bpy
import bmesh
from mathutils import Vector

ROOT=Path(__file__).resolve().parent
rand=Random(2904).uniform
STONE,TRIM,IRON,SHADE,GLASS=range(5)
COLORS=[('ReliefStone',(.136,.125,.108)),('ReliefTrim',(.229,.214,.186)),
        ('ReliefIron',(.037,.032,.029)),('ReliefShade',(.028,.026,.023)),
        ('ReliefGlass',(1.,.34,.052))]
verts,faces,slots=[],[],[]


def loft(rings,slot):
    n=len(rings[0])
    b=len(verts)
    faces.append(tuple(range(b,b+n))[::-1])
    for i,ring in enumerate(rings):
        verts.extend(ring)
        if i:
            for k in range(n):
                a=b+(i-1)*n
                p,q=a+k,a+(k+1)%n
                faces.append((p,q,q+n,p+n))
    faces.append(tuple(range(len(verts)-n,len(verts))))
    slots.extend([slot]*(len(faces)-len(slots)))


def stone(poly,back,front,slot=STONE,wear=.008):
    # Two uneven chamfers with different setbacks for each arris.
    pts=[Vector(p) for p in poly]
    rings=[]
    for depth,amount in ((back,.2),(front-1.6*wear,0),(front-.38*wear,.52),(front,1.28)):
        ring=[]
        for i,p in enumerate(pts):
            u=(pts[i-1]-p).normalized()
            v=(pts[(i+1)%len(pts)]-p).normalized()
            inset=amount*wear*rand(.71,1.22)
            a=p+inset*(u+v)
            for edge in (u,v):
                x,z=a+edge*wear*rand(.39,1.07)
                ring.append((x,-depth,z))
        rings.append(ring)
    loft(rings,slot)


def slab(x,z,w,h,back,front,slot=STONE,wear=.008):
    stone([(x+i*w/2,z+j*h/2) for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))],
          back,front,slot,wear)


def bar(points,r,slot=IRON,n=8):
    points=list(map(Vector,points))
    rings=[]
    ref=Vector((0,1,0))
    for i,p in enumerate(points):
        axis=(points[min(i+1,len(points)-1)]-points[max(i-1,0)]).normalized()
        if abs(ref.dot(axis))>.98:
            ref=Vector((1,0,0))
        u=(ref-axis*ref.dot(axis)).normalized()
        v=axis.cross(u)
        rings.append([p+r*(cos(k*tau/n)*u+sin(k*tau/n)*v) for k in range(n)])
    loft(rings,slot)


def hoop(x,d,z,r,w,slot=IRON):
    bar([(x+r*cos(tau*i/32),-d,z+r*sin(tau*i/32)) for i in range(33)],w,slot)


def arch(x,z,r,width,depth,count):
    for s in (-1,1):
        def at(t,a):
            angle=acos(r/(2*r+a))*t
            return x+s*((2*r+a)*cos(angle)-r),z+(2*r+a)*sin(angle)
        for i in range(count):
            left=(i+.008)/count
            right=(i+.992)/count
            stone([at(left,0),at(left,width),at(right,width),at(right,0)],
                  .019,depth+rand(-.007,.007),STONE if count>8 else TRIM,width*.055)
        for offset,size,slot in ((.13,.104,TRIM),(.33,.044,SHADE),(.55,.106,TRIM),
                                 (.74,.03,SHADE),(.91,.053,TRIM)):
            radius=size*width
            path=[]
            for i in range(count*4+1):
                px,pz=at(i/(count*4),width*offset)
                path.append((px,-depth-radius*.45,pz))
            bar(path,radius,slot)
            bar([(path[0][0],path[0][1],.22),path[0]],radius,slot)


def relief():
    # The masonry surrounds a shadowed recess. Cut the backing to its arch.
    outline=[(-.94,.10),(.94,.10)]
    for i in range(41):
        x=.94*(1-i/20)
        outline.append((x,1.24+(1.8**2-(abs(x)+.86)**2)**.5))
    loft([[(x,y,z) for x,z in outline] for y in (0,-.046)],SHADE)
    for z,w,h,d,slot in ((.074,2.3,.148,.236,STONE),(.161,2.23,.049,.209,TRIM),
                         (.211,2.289,.062,.239,TRIM)):
        slab(0,z,w,h,0,d,slot,.006)
    for s in (-1,1):
        for i in range(5):
            slab(s*.995,.331+.20*i,.268,.197,0,rand(.17,.186))
        for z,w,h,d in ((.271,.302,.083,.23),(1.159,.298,.061,.226),
                        (1.219,.323,.069,.233),(1.273,.31,.045,.211)):
            slab(.988*s,z,w,h,.018,d,TRIM,.006)
        # Paired recessed lights with hand-forged spear bars and volutes.
        centre=.43*s
        arch(centre,1.184,.371,.06,.119,7)
        for k in range(-2,3):
            x=centre+k*.12
            top=1.184+(.742**2-(.371+abs(k)*.12)**2)**.5-.06
            bar([(x,-.078,.213),(x,-.078,top)],.012)
            loft([[(x+a*w,-.078+b*w,z) for a,b in ((0,1),(1,0),(0,-1),(-1,0))]
                  for z,w in ((top-.08,.011),(top-.032,.032),(top+.036,.002))],IRON)
        for z in (.465,1.059):
            slab(centre,z,.795,.036,.057,.096,IRON,.003)
            for k in (-2,0,2):
                bar([(centre+k*.12,-.09,z),(centre+k*.12,-.109,z)],.019,TRIM)
        for k in (-1,1):
            for l in (-1,1):
                curl=[]
                for i in range(31):
                    u=i/30
                    a=u*2.45*pi
                    r=.186-.154*u
                    curl.append((centre+k*(.186-r*cos(a)),-.097,.756+l*r*sin(a)))
                bar(curl,.011)
    arch(0,1.24,.86,.278,.186,13)
    for i in range(4):
        slab(0,.346+.24*i,.121,.238,.038,.127,TRIM,.005)
    for z in (.294,1.157):
        slab(0,z,.184,.102,.031,.157,TRIM,.006)
    # Open six-lobed wheel and a small boss under the keystone.
    for rad,size,depth,slot in ((.421,.047,.101,TRIM),(.369,.014,.131,STONE),
                                (.447,.014,.139,TRIM),(.087,.025,.118,TRIM)):
        hoop(0,depth,2.131,rad,size,slot)
    for i in range(6):
        a=i*pi/3+pi/6
        hoop(.227*cos(a),.105,2.131+.227*sin(a),.125,.018,TRIM)
        bar([(.089*cos(a),-.094,2.131+.089*sin(a)),
             (.379*cos(a),-.094,2.131+.379*sin(a))],.012)
    stone([(-.071,2.647),(.071,2.647),(.123,2.973),(0,3.093),(-.123,2.973)],.019,.228,TRIM)
    slab(0,2.885,.073,.139,.194,.239,STONE,.004)


def lantern():
    # Octagonal cage, flared weather hood, scrolled wall bracket and chain eye.
    def lathe(rows,slot):
        loft([[(r*cos(tau*j/8+pi/8),-.232+r*sin(tau*j/8+pi/8),z)
               for j in range(8)] for z,r in rows],slot)
    slab(0,.32,.096,.452,0,.022,IRON,.004)
    for z in (.105,.528):
        slab(0,z,.129,.042,.013,.039,IRON,.003)
        bar([(0,-.024,z),(0,-.047,z)],.015,TRIM)
    for s in (-1,1):
        bar([(0,-.023,.255),(s*.09,-.052,.396),(s*.095,-.089,.531),
             (s*.069,-.151,.601),(0,-.232,.621)],.011)
    bar([(0,-.018,.458),(0,-.055,.564),(0,-.105,.61),(0,-.222,.635),
         (0,-.267,.614),(0,-.272,.577),(0,-.249,.552)],.012)
    hoop(0,.232,.548,.051,.009)
    lathe([(0,.009),(.031,.027),(.053,.021),(.087,.114),(.107,.116),(.117,.094)],IRON)
    lathe([(.102,.084),(.128,.093),(.324,.108),(.372,.099)],GLASS)
    lathe([(.356,.124),(.373,.149),(.387,.152),(.399,.127),(.455,.067),(.49,.034),
           (.509,.034),(.521,.016)],IRON)
    for z,r in ((.111,.117),(.166,.105),(.32,.119),(.367,.149),(.476,.052)):
        lathe([(z-.005,r),(z+.005,r)],TRIM)
    for k in range(8):
        a=tau*k/8+pi/8
        def point(r,z,t=a):
            return (r*cos(t),-.232+r*sin(t),z)
        bar([point(.108,.092),point(.115,.35),point(.143,.38),point(.036,.487)],.007)
        for s in (-1,1):
            bar([point(.105,.166),point(.104,.247,a+s*pi/8),point(.115,.32)],.004)


def finish(name,order):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    for slot in order:
        mesh.materials.append(materials[slot])
    mesh.polygons.foreach_set('material_index',[order.index(i) for i in slots])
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
        axis=max(range(3),key=lambda i:abs(f.normal[i]))
        for loop in f.loops:
            x,y,z=loop.vert.co
            u,v=((y,z),(-x,z),(x,y))[axis]
            loop[uv].uv=((u if f.normal[axis]>0 else -u)/2.4,v/2.4)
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


def verify(name,order):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(ROOT/(name+'.fbx')))
    obj,=bpy.context.scene.objects
    pts=[obj.matrix_world@v.co for v in obj.data.vertices]
    print(name,obj.dimensions[:],len(obj.data.loop_triangles),'triangles',max(p.y for p in pts),min(p.z for p in pts))
    assert abs(max(p.y for p in pts))<.0001 and abs(min(p.z for p in pts))<.0001
    assert abs(max(p.x for p in pts)+min(p.x for p in pts))<.001
    assert obj.location.length<.0001 and len(obj.data.uv_layers)==1
    assert [m.name for m in obj.data.materials]==[COLORS[i][0] for i in order]


def preview():
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'LancetStudy.blend'))
    scene=bpy.context.scene
    for name,color in COLORS:
        material=bpy.data.materials[name]
        material.use_nodes=True
        shader=material.node_tree.nodes.get('Principled BSDF')
        shader.inputs['Base Color'].default_value=(*color,1)
        shader.inputs['Roughness'].default_value=.84 if name!='ReliefIron' else .45
        if name=='ReliefGlass':
            shader.inputs['Emission Color'].default_value=(*color,1)
            shader.inputs['Emission Strength'].default_value=3.8
        if name=='ReliefIron':
            shader.inputs['Metallic'].default_value=.65
    scene.render.engine='CYCLES'
    scene.cycles.samples=5
    scene.cycles.max_bounces=2
    scene.render.resolution_x=820
    scene.render.resolution_y=820
    scene.render.resolution_percentage=100
    scene.world=bpy.data.worlds.new('Grey')
    scene.world.color=(.138,.143,.155)
    bpy.ops.object.light_add(type='AREA',location=(-2,-2,3.9))
    lamp=bpy.context.object
    lamp.data.energy=595
    lamp.data.size=1.3
    lamp.rotation_euler=(Vector((0,0,1.5))-lamp.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(2,-8,2.31))
    cam=scene.camera=bpy.context.object
    cam.rotation_euler=(Vector((.256,-.14,1.53))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=83
    scene.render.filepath=str(ROOT/'LancetReview.png')
    bpy.ops.render.render(write_still=True)


if __name__=='__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.context.scene.unit_settings.system='METRIC'
    materials=[]
    for name,color in COLORS:
        m=bpy.data.materials.new(name)
        m.diffuse_color=(*color,1)
        m.roughness=.76
        materials.append(m)
    orders={'SM_LancetRelief':[STONE,TRIM,IRON,SHADE],'SM_IronLantern':[IRON,GLASS,TRIM]}
    relief()
    finish('SM_LancetRelief',orders['SM_LancetRelief'])
    lantern()
    finish('SM_IronLantern',orders['SM_IronLantern']).location=(1.472,0,1.193)
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'LancetStudy.blend'),compress=True)
    for name,order in orders.items():
        verify(name,order)
    if 'preview' in sys.argv:
        preview()
