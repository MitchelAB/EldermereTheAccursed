"""Original non-canon terrain blockout. Run in a clean Blender background process."""
from pathlib import Path
from math import cos, sin, pi, exp
import random
import sys
import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from HighlandProfile import SEED, LIMIT, height, surface, route

dst=Path(__file__).resolve().parents[1]/"Assets"/"HighlandTerrain"
dst.mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
rng=random.Random(SEED)


def export(name,points,faces):
    mesh=bpy.data.meshes.new(name)
    # Reflection into Blender right-handed coordinates.
    mesh.from_pydata([(x,-y,z) for x,y,z in points],[],[f[::-1] for f in faces])
    mesh.update()
    uv=mesh.uv_layers.new(name="UVMap")
    for loop in mesh.loops:
        x,y,z=points[loop.vertex_index]
        uv.data[loop.index].uv=(x/4,y/4)
    for poly in mesh.polygons:
        poly.use_smooth=True
    mesh.materials.append(bpy.data.materials.new(name[3:]))
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(dst/(name+".fbx")),use_selection=True,axis_forward="-Y",
                             axis_up="Z",mesh_smooth_type="FACE",object_types={"MESH"})
    print(name,len(points),len(faces),"faces",tuple(obj.dimensions))


def grid(n,m):
    for i in range(n-1):
        for j in range(m-1):
            p=i*m+j
            yield (p,p+m,p+m+1,p+1)


coords=range(-LIMIT,LIMIT+1)
if "--shore" in sys.argv:
    from TarnShore import bank, shoreline, surface as strand
    from math import tau
    dst=dst.parent/"TarnShore"
    dst.mkdir(exist_ok=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    xs=range(-LIMIT,417)
    export("SM_TarnBanks",[(x,y,bank(x,y)) for x in xs for y in coords],list(grid(len(xs),len(coords))))
    # Scatter low, partially buried flakes around patches of exposed shore.
    ends=shoreline()[1]
    verts,faces=[],[]
    for _ in range(182):
        cx=rng.uniform(156,303)
        cy=ends[round(cx)]+rng.uniform(-3.8,6)
        for piece in range(rng.randint(4,12)):
            x=cx+rng.gauss(0,.76)
            y=cy+rng.gauss(0,.47)
            z=strand(x,y)
            if z<-6.13 or z>-3.2 or abs(x-242)<3: continue
            yaw=.36*sin(x*.17)+rng.uniform(-.65,.65)
            a=rng.uniform(.06,.36)
            b=a*rng.uniform(.42,.85)
            h=a*rng.uniform(.21,.47)
            n=len(verts)
            for j in range(6):
                angle=tau*(j+rng.uniform(-.16,.16))/6
                u,v=a*cos(angle),b*sin(angle)
                dx,dy=u*cos(yaw)-v*sin(yaw),v*cos(yaw)+u*sin(yaw)
                for scale,lift in ((1,-a),(.94,.21*h),(.7,h)):
                    verts.append((x+scale*dx,y+scale*dy,z+lift+.15*dx-.19*dy))
                i,k=n+j*3,n+(j+1)%6*3
                faces.extend([(i,k,k+1,i+1),(i+1,k+1,k+2,i+2)])
            faces.append(tuple(n+j*3+2 for j in range(6)))
    export("SM_TarnShingle",verts,faces)
    bpy.ops.wm.save_as_mainfile(filepath=str(dst/"TarnShore.blend"))
    sys.exit(0)

if "--cells" in sys.argv:
    for i in range(4):
        start = -LIMIT + 80*i
        xs = range(start, start+81)
        export(f"SM_HighlandCell{i}", [(x,y,height(x,y)) for x in xs for y in coords],
               list(grid(len(xs),len(coords))))
    bpy.ops.wm.save_as_mainfile(filepath=str(dst/"HighlandCells.blend"))
    sys.exit(0)

extended="--tarn" in sys.argv
if extended:
    from TarnProfile import height, surface
xs=range(-LIMIT,417) if extended else coords
export("SM_TarnBasin" if extended else "SM_HighlandBasin",[(x,y,height(x,y)) for x in xs for y in coords],list(grid(len(xs),len(coords))))

# Two offset ridgelines recede into haze. Backdrop only.
pts=[]
for j in range(57):
    u=j/56
    for k in range(641):
        a=2*pi*(k%640)/640
        r=176+630*u
        folds=abs(sin(7*a+1.4*u)+.52*cos(19*a+u*4)+.24*sin(37*a-u*8)+.115*cos(91*a+u*16))
        peaks=exp(-((u-.29)/.19)**2)+1.74*exp(-((u-.77)/.21)**2)
        z=-22+(59+87*folds)*peaks+min(1,u*8)*(5*sin(a*121+u*39)+rng.uniform(-2.2,2.2))
        pts.append((r*cos(a),r*sin(a),z))
if not extended:
    export("SM_HighlandSkyline",pts,list(grid(57,641)))

# Grass blades share one draw surface per strip. Cluster along the path's shoulder.
verts,polys=[],[]
for _ in range(12800 if extended else 6800):
    x=rng.uniform(-130,372 if extended else 135)
    y=route(x)+rng.choice((-1,1))*(2.2+10*rng.random()**2)
    z=surface(x,y)
    size=rng.uniform(.12,.58)
    for j in range(6):
        a=rng.random()*6.283
        dx,dy=sin(a),cos(a)
        h=size*rng.uniform(.56,1.2)
        w=rng.uniform(.008,.025)
        start=len(verts)
        for s,width in ((0,w),(.56,w*.68)):
            px=x+dx*h*(.23+.24*s)+.11*s*s
            py=y+dy*h*(.24+.32*s)
            verts.extend([(px+dy*width,py-dx*width,z-.082+h*s),
                          (px-dy*width,py+dx*width,z-.082+h*s)])
        verts.append((x+dx*h*.71+.13,y+dy*h*.8,z+h*.94))
        polys.extend([(start,start+1,start+3,start+2),(start+2,start+3,start+4)])
export("SM_TarnSedge" if extended else "SM_HighlandSedge",verts,polys)
bpy.ops.wm.save_as_mainfile(filepath=str(dst/("TarnTerrain.blend" if extended else "HighlandTerrain.blend")))
