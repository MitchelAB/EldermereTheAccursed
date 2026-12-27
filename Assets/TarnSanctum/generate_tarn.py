"""Original, non-canon terrain walk props. Blender 5.3, metres, +Z up."""
from pathlib import Path
from math import pi, sin, cos, acos, sqrt
from random import Random
import bpy
import bmesh
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
rng = Random(71127)
rand = rng.uniform
verts, faces, slots = [], [], []


def loft(rings, slot):
    start = len(verts)
    count = len(rings[0])
    faces.append(tuple(range(start, start+count))[::-1])
    for n, ring in enumerate(rings):
        verts.extend(ring)
        if n:
            base = start+(n-1)*count
            for i in range(count):
                a, b = base+i, base+(i+1)%count
                faces.append((a,b,b+count,a+count))
    faces.append(tuple(range(len(verts)-count,len(verts))))
    slots.extend([slot]*(len(faces)-len(slots)))


def masonry(x, y, side=False):
    # Local u follows the wall, v measures the recess from the central plane.
    def point(u, v, z):
        return (x+u,y+v,z) if side else (x+v,y+u,z)

    def slab(u, z, width, depth, height, slot=0, v=0, wear=.014):
        loft([[point(u+i*width/2+rand(-wear,wear),v+j*depth/2+rand(-wear,wear),h)
               for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))] for h in (z,z+height)], slot)

    def rib(u, z, opening, width, depth, steps, v=0, broken=(1.,1.), outset=0.):
        for index, sign in enumerate((-1,1)):
            for i in range(round(steps*broken[index])):
                ends = []
                for k in (i,i+1):
                    ring = []
                    for r,d in ((0,-1),(width,-1),(width,1),(0,1)):
                        radius = 2*opening+r+outset
                        angle = acos(opening/radius)*k/steps
                        ring.append(point(u+sign*(radius*cos(angle)-opening),v+d*depth/2,z+radius*sin(angle)))
                    ends.append(ring)
                loft(ends,1)

    def wheel(u, z, radius, width, depth):
        rings = []
        for i in range(25):
            a = i*pi/12
            rings.append([point(u+(radius+r)*cos(a),s*depth/2,z+(radius+r)*sin(a))
                          for r,s in ((0,-1),(width,-1),(width,1),(0,1))])
        loft(rings,1)

    def window(u, z, r, sill, broken=(1.,1.)):
        rib(u,z,r,.24,.62,10,broken=broken)
        rib(u,z,r,.09,.76,10,broken=broken,outset=.12)
        slab(u,sill-.16,2*r+.57,.88,.19,1)
        if min(broken) < .9:
            slab(u,sill,.15,.35,.47,1)
            return
        # Paired lancets meet at a narrow mullion below an open oculus.
        slab(u,sill,.14*r,.39,z-sill,1)
        for s in (-1,1):
            rib(u+s*.5*r,z,.435*r,.075*r,.38,7)
        # Seat the oculus against both lancets below and both outer ribs above.
        wheel(u,z+1.07*r,.452*r,.106*r,.36)
        for s in (-1,1):
            slab(u+s*(r+.12),sill,.25,.63,z-sill,1)
            slab(u+s*(r+.12),z-.13,.36,.81,.13,1)

    def pier(u, top, facing):
        h = 0
        while h < top-.08:
            height = min(top-h,rand(.34,.59))
            extent = 1.-.47*h/top
            slab(u,h,.67+.32*extent,.56+extent,height-.006,0,facing*extent*.5)
            h += height
        for z,width in ((.12,1.2),(top*.48,1.04),(top-.14,.87)):
            extent = 1.-.47*z/top
            slab(u,z,width,.71+extent,.15,1,facing*extent*.5)

    def bond(lo, hi, height, depth=.79):
        h = 0.
        while h < height-.035:
            rise = min(rand(.265,.47),height-h)
            u = lo
            while u < hi-.05:
                w = min(hi-u,rand(.5,1.27))
                if hi-u-w < .33:
                    w = hi-u
                slab(u+w*.5,h,w-.005,depth+rand(-.055,.055),rise-.005)
                u += w
            h += rise
    return slab, rib, window, pier, bond


def ruin():
    slab,rib,window,pier,bond = masonry(-5.5,0)
    # West portal. Successive archivolts project over the entry.
    for s in (-1,1):
        bond(*sorted((s*1.79,s*2.73)),3.92,1.17)
        bond(*sorted((s*2.69,s*3.29)),5.2 if s<0 else 4.22)
        bond(*sorted((s*3.23,s*4.38)),6.72 if s<0 else 5.12)
        pier(s*3.81,7.11 if s<0 else 5.78,-1)
        for n in range(3):
            u = s*(1.872+n*.217)
            for i in range(8):
                slab(u,i*.45,.226,1.34+.24*n,.448,1,wear=.006)
            slab(u,0,.275,1.5+.24*n,.32,1)
            slab(u,3.36,.28,1.5+.24*n,.24,1)
    for offset,width,depth in ((0,.24,1.35),(.23,.19,1.57),(.41,.32,1.79),(.72,.114,1.93)):
        rib(0,3.6,1.74,width,depth,15,outset=offset)
    # East elevation has a tall tracery opening and one surviving finial.
    slab,rib,window,pier,bond = masonry(5.5,0)
    bond(-2.35,2.35,1.22)
    window(0,5.13,2.06,1.2)
    for s in (-1,1):
        bond(*sorted((s*2.27,s*3.29)),5.65)
        bond(*sorted((s*3.26,s*4.39)),7.1 if s>0 else 5.96)
        pier(s*3.76,8.22 if s>0 else 6.7,1)
        if s>0:
            for i in range(6):
                slab(s*3.76,8.22+i*.19,.77-.121*i,.86-.13*i,.19,1,.26)
    for s in (-1,1):
        slab,rib,window,pier,bond = masonry(0,4*s,True)
        for j in range(3):
            u = (j-1)*3.67
            broken = ((s<0 and j==1) or (s>0 and j==0))
            bond(u-1.85,u+1.85,1.16 if not broken else .94)
            window(u,4.17,1.19,.94 if broken else 1.16,(.26,.57) if broken else (1.,1.))
        for i in range(4):
            u = -5.5+i*11/3
            bond(u-.44,u+.44,rand(4.45,5.56))
            if i in (1,2):
                pier(u,rand(4.93,6.71),s)
    return finish('SM_TarnSanctum',[('TarnAshlar',(.138,.14,.133)),('TarnCutStone',(.205,.195,.168))],True)


def fir():
    def trunk(z):
        return Vector((.087*sin(.66*z),.043*sin(1.4*z),z))
    def radial(a):
        return Vector((cos(a),sin(a),0))
    up = Vector((0,0,1))
    loft([[trunk(z)+radial(i*pi/6)*r*rand(.92,1.06) for i in range(12)]
          for z,r in ((0,.412),(.56,.255),(3,.188),(6,.135),(9,.086),(12,.037),(13,.007))],0)
    # Alternating whorls of drooping limbs. Individual sprays curl up at the ends.
    for i in range(103):
        z = 1.62+i*.108+rand(-.09,.09)
        a = 2.39996*i+rand(-.29,.29)
        d,b = radial(a),radial(a+pi/2)
        extent = (13-z)**.78*.36*rand(.73,1.16)
        root = trunk(z)
        lift = (z/13)**3
        def branch(t):
            return root+extent*(d*t+up*((lift-.61)*t+.39*t*t))
        loft([[branch(t)+extent*r*(b*cos(j*pi/2)+up*sin(j*pi/2)) for j in range(4)]
              for t,r in ((0,.026),(.55,.015),(.91,.003))],0)
        for k in range(9):
            t = .08+k*.095
            origin = branch(t)
            sign = 1 if k%2 else -1
            ray = (d*.26+b*sign*(1-t)*rand(.24,.47)+up*rand(-.28,.06))*extent
            cross = (d*(-sign)*(1-t)+b).normalized()*extent*(.125-.067*t)
            mid = origin+ray*.53-up*.055*extent
            # Closed, ridged spruce sprays avoid one-sided cutout cards.
            tip = origin+ray+up*.043*extent
            start = len(verts)
            verts.extend([origin,mid-cross,mid+up*extent*.077,mid+cross,mid-up*extent*.08,tip])
            for j in range(4):
                u,v = start+1+j,start+1+(j+1)%4
                faces.extend(((start,u,v),(start+5,v,u)))
                slots.extend([1,2 if j<2 and rng.random()<.54 else 1])
    return finish('SM_TarnFir',[('TarnBark',(.078,.046,.03)),('TarnNeedles',(.013,.039,.025)),
                                ('TarnTips',(.036,.078,.042))],False)


def finish(name,palette,stone):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    verts.clear()
    faces.clear()
    for label,colour in palette:
        mat = bpy.data.materials.new(label)
        mat.diffuse_color = (*colour,1)
        mat.roughness = .82
        mesh.materials.append(mat)
    mesh.polygons.foreach_set('material_index',slots)
    slots.clear()
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.normal_update()
    if stone:
        bmesh.ops.bevel(bm,geom=list(bm.edges),offset=.013,segments=1,clamp_overlap=True)
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.normal_update()
    uv = bm.loops.layers.uv.new('UV0')
    for f in bm.faces:
        axis = max(range(3),key=lambda i: abs(f.normal[i]))
        for loop in f.loops:
            x,y,z = loop.vert.co
            u,v = ((y,z),(-x,z),(x,y))[axis]
            loop[uv].uv = ((u if f.normal[axis]>0 else -u)/2.4,v/2.4)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(ROOT/(name+'.fbx')),use_selection=True,
                             apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
                             axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE')
    return obj


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = 'NONE'
    bpy.context.scene.unit_settings.system = 'METRIC'
    buildings = [ruin(),fir()]
    buildings[1].location.y = 10.
    names = [obj.name for obj in buildings]
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'TarnSanctum.blend'))
    for name in names:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(ROOT/(name+'.fbx')))
        obj, = bpy.context.scene.objects
        points = [obj.matrix_world @ v.co for v in obj.data.vertices]
        print(name,[(min(p[i] for p in points),max(p[i] for p in points)) for i in range(3)],
              len(obj.data.loop_triangles),'triangles',[m.name for m in obj.data.materials])
        assert len(obj.data.uv_layers)==1 and obj.location.length<.001
        assert abs(min(p.z for p in points))<.001
        if name=='SM_TarnSanctum':
            for j in range(-17,18):
                for k in range(1,36):
                    assert not obj.ray_cast((-8,j*.1,k*.1),(1,0,0),distance=12)[0]
            print('Clear 3.4 m x 3.5 m portal and axial route')


if __name__=='__main__':
    build()
