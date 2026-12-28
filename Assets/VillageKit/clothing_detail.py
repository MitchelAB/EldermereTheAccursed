"""Separate articulated torso study for the village performers.
Blender 5.3 -b -t 2 --python-exit-code 1 -P clothing_detail.py
"""
from math import sin,cos,pi,tau,sqrt
from pathlib import Path
import bpy
import bmesh
from mathutils import Vector as V

DIR=Path(__file__).resolve().parent
NAME='SM_TravellerCoatDetail'
PIVOT=.923
BRASS,CLOTH,THREAD,HIDE=range(4)
SLOTS=['GraveBrass','GraveCloth','GraveSash','GraveLeather']
verts,faces,slots=[],[],[]


def lens(rows,slot,caps=True):
    n=len(rows[0])
    start=len(verts)
    if caps:
        faces.append(tuple(range(start,start+n))[::-1])
    for i,row in enumerate(rows):
        verts.extend(row)
        if i:
            for j in range(n):
                a=start+(i-1)*n
                b,c=a+j,a+(j+1)%n
                faces.append((b,c,c+n,b+n))
    if caps:
        faces.append(tuple(range(len(verts)-n,len(verts))))
    slots.extend([slot]*(len(faces)-len(slots)))


def cord(path,r,slot,n=7):
    points=list(map(V,path))
    rings=[]
    ref=V((1,0,0))
    for i,p in enumerate(points):
        tangent=(points[min(i+1,len(points)-1)]-points[max(0,i-1)]).normalized()
        if abs(ref.dot(tangent))>.97:
            ref=V((0,1,0))
        ref=(ref-tangent*ref.dot(tangent)).normalized()
        perpendicular=tangent.cross(ref)
        rings.append([p+r*(ref*cos(tau*j/n)+perpendicular*sin(tau*j/n)) for j in range(n)])
    lens(rings,slot)


def button(x,y,z,r):
    lens([[(x+h*r,y+r*w*cos(a*tau/12),z+r*w*sin(a*tau/12)) for a in range(12)]
          for h,w in ((-.4,.89),(.07,1),(.37,.72),(.45,.27))],BRASS)


def sizes(z):
    rows=[(.651,.185,.225),(.79,.168,.207),(.937,.138,.176),(1.04,.127,.161),
          (1.116,.125,.155),(1.18,.129,.159),(1.294,.138,.176),
          (1.381,.146,.206),(1.426,.128,.212),(1.483,.094,.164)]
    for (a,d,w),(b,e,v) in zip(rows,rows[1:]):
        if z<=b:
            u=max(0,(z-a)/(b-a))
            return d+u*(e-d),w+u*(v-w)
    return rows[-1][1:]


def tunic(a,t):
    hem=.654+.119*max(cos(a+.109),0)**18+.018*cos(5*a)+.009*sin(9*a)
    z=.651+.832*t+(hem-.651)*(1-t)**3
    d,w=sizes(z)
    fold=.54*sin(12*a+2.7*t)+.29*sin(21*a-4*t+.56*cos(6*a))+.17*cos(34*a+3*t)
    bunch=sin(73*z+3.8*sin(2*a)-2*a)*max(0,1-abs(z-1.087)*4.7)
    offset=(.005+.021*(1-t)**3)*fold+.007*bunch
    return ((d+offset)*cos(a),(w+offset)*sin(a),z)


def garment():
    grid=[[tunic(j*tau/96,i/47) for j in range(96)] for i in range(48)]
    lens(grid,CLOTH,False)
    cord(grid[0]+grid[0][:1],.0039,HIDE)
    # Narrow lap seam follows the pleats from the cutaway hem to the belt.
    for k in (-1,1):
        cord([tunic(-.10+k*.022+.059*t/50,t/100) for t in range(51)],.0019,HIDE)
    for i in range(24):
        a=-.047+i*.001
        cord([tunic(a,(i+.27)*.02),tunic(a,(i+.71)*.02)],.00085,THREAD,5)


def scarf(a,u):
    # Raised saddle over the shoulder roots. The ends of the wrap tuck
    # under the hood. A single continuous exterior replaces stacked caps.
    c=cos(a)
    s=sin(a)
    front=max(0,c)
    low=1.433-.098*front**5-.017*cos(a-.53)
    high=1.506+.011*sin(2*a+.3)-.017*front**4
    z=low+u*(high-low)
    wave=sin(6.2*pi*u+1.48*sin(a+1.1)+1.22*s+2.05*s*u)
    fold=.0081*wave+.0036*sin(10*pi*u+3*a)+.0023*sin(6*a+4*u)
    radius=.171-.034*u+fold+.016*sin(pi*u)
    depth=.172-.033*u+.027*front+.019*sin(pi*u)+fold
    return (.031*u+depth*c,radius*s,z)


def collar():
    grid=[[scarf(j*tau/104,i/27) for j in range(104)] for i in range(28)]
    # Roll the woven edge back against the tunic, with a dark bound hem.
    grid.insert(0,[(x*.75,y*.74,z+.017) for x,y,z in grid[0]])
    grid.append([(x*.63,y*.64,z-.009) for x,y,z in grid[-1]])
    lens(grid,CLOTH,False)
    cord(grid[1]+grid[1][:1],.0034,HIDE)
    for i in range(33):
        a=-1.03+i*.061
        cord([scarf(a,.032),scarf(a+.033,.032)],.0009,THREAD,5)
    # Oval pin seats on the lower front of the wrap, clear of the strap.
    x,y,z=scarf(-.09,.36)
    x+=.012
    cord([(x,y+.022*cos(i*tau/32),z+.025*sin(i*tau/32)) for i in range(33)],.0038,BRASS)
    cord([(x+.003,y-.026,z-.017),(x+.003,y+.022,z+.014)],.0021,BRASS)
    button(x+.004,y-.015,z-.013,.005)


def belt_point(a,u):
    return (.149*cos(a),.18*sin(a),1.056+.059*u+.019*sin(a-.28))


def harness():
    rows=[]
    for u,d in ((.043,-.011),(0,-.003),(.05,0),(.93,0),(1,-.003),(.95,-.011),(.043,-.011)):
        row=[]
        for i in range(72):
            a=tau*i/72
            x,y,z=belt_point(a,u)
            row.append((x+d*cos(a),y+d*sin(a),z))
        rows.append(row)
    lens(rows,HIDE,False)
    for u in (.096,.9):
        cord([belt_point(i*tau/72,u) for i in range(73)],.0016,HIDE)
    cord([(.157,y,1.081+z) for y,z in ((-.034,-.027),(.034,-.027),(.041,-.018),
          (.041,.018),(.034,.027),(-.034,.027),(-.041,.018),(-.041,-.018),(-.034,-.027))],.0048,BRASS)
    cord([(.162,-.044,1.081),(.162,.013,1.081)],.0027,BRASS)
    for i in range(4):
        button(*belt_point(.38+.165*i,.53),.0048)
    # Flat, edge-stitched diagonal baldric. It terminates under the mantle
    # instead of crossing the shoulder surface of the separate sleeve.
    def strap(t,k,pad=0):
        y=-.129+.212*t+.018*k
        z=1.049+.348*t-.012*k
        d,w=sizes(z)
        x=d*sqrt(max(.05,1-(y/w)**2))+.018+pad
        return (x,y,z)
    lens([[strap(i/42,k,p) for k,p in ((-1,-.006),(-1,0),(-.82,.002),(.82,.002),(1,0),(1,-.006))]
          for i in range(43)],HIDE)
    for side in (-1,1):
        for j in range(27):
            cord([strap((j+f)/31,side*.737,.0023) for f in (.05,.67)],.00085,THREAD,5)
    for t in (.442,.529):
        cord([strap(t,k,.006) for k in (-1.19,0,1.19)],.0034,BRASS)
    for k in (-1.11,1.11):
        cord([strap(t,k,.006) for t in (.44,.53)],.0034,BRASS)
    # Gusseted pouch and a separate curved flap over the narrow end.
    lens([[(x+d*cos(a*tau/32),-.122+w*sin(a*tau/32),z) for a in range(32)]
          for z,x,d,w in ((.916,.138,.021,.049),(.929,.139,.048,.068),
                          (.978,.141,.057,.069),(1.044,.133,.048,.068),
                          (1.068,.13,.031,.059),(1.082,.127,.009,.046))],HIDE)
    def flap(k,u):
        return (.146+.062*sin(u*1.8)-.018*k*k,-.122+.063*k,
                1.083-.118*u*u+.032*k*k*u)
    lens([[flap(k/12,i/18) for k in range(-12,13)] for i in range(19)],HIDE,False)
    # Raised welt and two stitched hanger tabs hug the rolled upper edge.
    cord([flap(k/16,0) for k in range(-16,17)],.0033,HIDE)
    for k in (-.52,.52):
        y=-.122+.063*k
        x=.151*sqrt(1-(y/.181)**2)
        lens([[(xx,yy,zz) for xx,yy in ((a-.005,y-.01),(a,y-.01),(a,y+.01),(a-.005,y+.01))]
              for a,zz in ((x-.013,1.084),(x+.001,1.107),(x+.016,1.105),
                            (.147,1.092),(.159,1.079),(.174,1.073),(.183,1.066))],HIDE)
        button(.182,y,1.068,.004)
    cord([flap(k/16,1) for k in range(-16,17)],.0028,HIDE)
    for k in range(-9,9):
        cord([flap((k+t)/10,.954) for t in (.15,.81)],.00095,THREAD,5)
    button(.205,-.122,.987,.009)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.render.threads_mode='FIXED'
    scene.render.threads=2
    garment()
    harness()
    collar()
    mesh=bpy.data.meshes.new(NAME)
    mesh.from_pydata([(x,y,z-PIVOT) for x,y,z in verts],[],faces)
    for name,color in zip(SLOTS,[(.34,.162,.037),(.058,.067,.081),(.5,.417,.24),(.115,.052,.028)]):
        m=bpy.data.materials.new(name)
        m.diffuse_color=(*color,1)
        if not m.node_tree:
            m.use_nodes=True
        shader=m.node_tree.nodes.get('Principled BSDF')
        shader.inputs['Base Color'].default_value=(*color,1)
        shader.inputs['Roughness'].default_value=.76
        if name=='GraveBrass':
            shader.inputs['Metallic'].default_value=.71
            shader.inputs['Roughness'].default_value=.42
        mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index',slots)
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.normal_update()
    uv=bm.loops.layers.uv.new('UV0')
    for face in bm.faces:
        face.smooth=True
        axis=max(range(3),key=lambda i:abs(face.normal[i]))
        for loop in face.loops:
            p=loop.vert.co
            loop[uv].uv=(p[(axis+1)%3]/2.4,p[(axis+2)%3]/2.4)
    bm.to_mesh(mesh)
    bm.free()
    obj=bpy.data.objects.new(NAME,mesh)
    scene.collection.objects.link(obj)
    bpy.context.view_layer.objects.active=obj
    obj.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(DIR/(NAME+'.fbx')),use_selection=True,
        object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',bake_anim=False)
    bpy.ops.wm.save_as_mainfile(filepath=str(DIR/'CoatDetail.blend'),compress=True)


def import_part(name):
    before=set(bpy.context.scene.objects)
    bpy.ops.import_scene.fbx(filepath=str(DIR/('SM_'+name+'.fbx')))
    obj,=set(bpy.context.scene.objects)-before
    return obj


def review():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    coat=import_part('TravellerCoatDetail')
    base=import_part('TravellerCoat')
    assert [m.name for m in coat.data.materials]==SLOTS
    assert [m.name.split('.')[0] for m in base.data.materials]==SLOTS
    assert (coat.location-base.location).length<.0001 and len(coat.data.uv_layers)==1
    print('Verified',NAME,coat.dimensions[:],len(coat.data.loop_triangles),'triangles',SLOTS)
    base.hide_render=True
    coat.location.z=PIVOT
    head=import_part('GuideHead')
    head.location.z=PIVOT+.575
    head.rotation_euler.y=.087
    for key,s in (('A',-1),('B',1)):
        sleeve=import_part('TravellerSleeve'+key)
        sleeve.location=(0,.194*s,PIVOT+.494)
        sleeve.rotation_euler=(s*.052,.122,0)
        glove=import_part('TravellerGlove'+key)
        glove.location=sleeve.location+sleeve.rotation_euler.to_matrix()@V((0,s*.049,-.251))
        glove.rotation_euler=(s*.052,-.19,0)
    scene.world=bpy.data.worlds.new('Slate')
    scene.world.color=(.162,.181,.203)
    def aim(data,p):
        obj=bpy.data.objects.new(data.name,data)
        scene.collection.objects.link(obj)
        obj.location=p
        obj.rotation_euler=(V((.036,0,1.233))-obj.location).to_track_quat('-Z','Y').to_euler()
        return obj
    scene.camera=aim(bpy.data.cameras.new('Portrait'),(2.29,-.696,1.506))
    scene.camera.data.lens=64
    for p,energy,color in (((1.17,-.95,2.14),58,(1,.83,.64)),
                           ((.65,.87,1.49),19,(.65,.83,1)),((-.53,.42,2.1),39,(1,.9,.8))):
        source=bpy.data.lights.new('Softbox','AREA')
        source.size=.74
        source.energy=energy
        source.color=color
        aim(source,p)
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=5
    scene.render.threads_mode='FIXED'
    scene.render.threads=2
    scene.render.resolution_x=650
    scene.render.resolution_y=865
    scene.render.resolution_percentage=100
    scene.render.filepath=str(DIR/'CoatDetail.png')
    bpy.ops.render.render(write_still=True)


if __name__=='__main__':
    build()
    review()
