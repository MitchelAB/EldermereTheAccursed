"""Blender 5.3. Fractured slate benches and talus keyed to the TarnProfile metre grid."""
from pathlib import Path
import sys, math, random
import bpy
from mathutils import Vector
sys.path.insert(0,str(Path(__file__).resolve().parent))
from TarnProfile import surface, WATER
from math import sin,cos,pi
root=Path(__file__).resolve().parents[1]/"Assets"/"TarnCliffs"
root.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
mat=bpy.data.materials.new("HighlandSlate")
rng=random.Random(487)
rand=rng.uniform
verts=[]
faces=[]
count=0

def mass(x,y,z,h,w,d,yaw,tilt,buried):
    """Battered column with offset, tapering joint planes, embedded below its footprint."""
    global count
    count+=1
    a=cos(yaw)
    b=sin(yaw)
    outline=[(-.50,-.25),(-.32,-.48),(.18,-.49),(.47,-.30),(.48,.29),(.25,.49),(-.34,.46),(-.48,.26)]
    outline=[(u+rand(-.07,.07),v+rand(-.07,.07)) for u,v in outline]
    origin=len(verts)
    lean=rand(-.18,.18)
    across=rand(-.08,.08)
    rings=[(0.,1.13),(.38,1.05),(.72,.94),(.93,.92),(1.,.76)] if h>4 else [(0.,1.10),(.75,.98),(1.,.74)]
    for j,(t,scale) in enumerate(rings):
        for k,(u,v) in enumerate(outline):
            size=scale+rand(-.075,.075)
            px=w*(u*size+lean*t)
            py=d*(v*size+.16*t)
            xx=x+a*px-b*py
            yy=y+b*px+a*py
            zz=z+t*h+tilt*px+across*py+rand(-.035,.035)*h
            if j==0 and buried:
                zz=min(zz,surface(xx,yy)-.65)
            verts.append((xx,-yy,zz))
            if j:
                i=origin+(j-1)*8+k
                n=origin+(j-1)*8+(k+1)%8
                faces.extend([(i,i+8,n+8),(i,n+8,n)])
    faces.append(tuple(range(origin,origin+8)))
    last=len(verts)
    faces.append(tuple(reversed(range(last-8,last))))

def export(name):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    assert not mesh.validate(), name
    uv=mesh.uv_layers.new(name="UV0")
    for face in mesh.polygons:
        axis=max(range(3),key=lambda i:abs(face.normal[i]))
        for loop in face.loop_indices:
            x,y,z=verts[mesh.loops[loop].vertex_index]
            u,v=((y,z),(x,z),(x,y))[axis]
            uv.data[loop].uv=(u/2.4,v/2.4)
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(mat)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(root/(name+".fbx")),use_selection=True,axis_forward="-Y",axis_up="Z",
        mesh_smooth_type="FACE",object_types={"MESH"})
    print(name,len(verts),len(faces))
    verts.clear()
    faces.clear()

# Sample the actual shore from inside out. Each buttress is planted below the waterline,
# with a gradual shift from large bedding planes to fallen angular scree at the foot.
for arc in range(4):
    for i in range(14):
        t=.01+pi*(arc*14+i+.5)/56
        dx,dy=cos(t),sin(t)
        x0,y0=233+dx*45,68+dy*21
        for j in range(100):
            x,y=x0+dx*j,y0+dy*j*.65
            if surface(x,y)>WATER-1: break
        yaw=math.atan2(-dy*.65, -dx)-pi*.5+pi
        dip=.13*sin(t*7)-.05
        for layer in range(3):
            offset=layer*rand(6,11)+rand(-2,2)
            xx,yy=x+dx*offset,y+dy*offset
            z=surface(xx,yy)
            h=rand(9,21)+7*layer+6*sin(5*t)
            base=min(z-6,WATER-3+layer*8)
            top=max(z+rand(4,13),base+h)
            width=rand(7,17)
            mass(xx,yy,base,top-base,width,rand(9,19),yaw+rand(-.28,.28),dip,True)
            for _ in range(3):
                cx=xx+rand(-6,6)-dx*5
                cy=yy+rand(-5,5)-dy*5
                ground=surface(cx,cy)
                mass(cx,cy,min(ground-2,base),max(4,(top-min(ground-2,base))*rand(.35,.95)),
                     rand(2,6),rand(5,10),yaw+rand(-.35,.35),dip,True)
        for _ in range(9):
            xx=x-dx*rand(3,10)+rand(-4,4)
            yy=y-dy*rand(3,9)+rand(-4,4)
            z=surface(xx,yy)
            size=rand(1.5,6.5)
            if z+size>WATER-1:
                mass(xx,yy,z-1,size,size*1.3,size,rand(0,pi),rand(-.3,.3),True)
    export(f"SM_TarnScarp{arc}")
# Island apron and the far gate footing.
for i in range(56):
    t=i*2*pi/56
    r=rand(.52,1.03)
    x,y=244+cos(t)*r*16,67+sin(t)*r*12
    z=surface(x,y)
    mass(x,y,min(z-3,-9),max(z+rand(1,4),-5+rand(1,4))-min(z-3,-9),
         rand(3,7),rand(4,9),t-pi/2,rand(-.23,.14),True)
export("SM_TarnIsland")
print("Embedded masses",count)
bpy.ops.wm.save_as_mainfile(filepath=str(root/"TarnCliffs.blend"))
