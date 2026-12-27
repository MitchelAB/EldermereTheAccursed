"""Original articulated gloves. Blender 5.3 background script, dimensions in cm.
X runs down the fingers, Z is the back of the glove. The digit pivots are
on the knuckle axes. Each forearm extends behind its wrist pivot.
"""
from math import cos, sin, pi, tau
from pathlib import Path
import bpy
from mathutils import Vector


OUT = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
materials = {}
for key, color in {
    "Leather": (.067,.036,.024), "Wool": (.028,.033,.043),
    "Binding": (.027,.014,.01), "Thread": (.21,.137,.073),
    "Iron": (.094,.099,.105), "Bronze": (.27,.15,.053)
}.items():
    mat = bpy.data.materials.new("Tarn"+key)
    mat.diffuse_color = (*color,1)
    mat.roughness = .58 if key in ("Iron","Bronze") else .81
    materials[key] = mat

vertices, faces, slots = [], [], []


def tube(key, points, width, depth=None, count=12, fold=0., power=1.):
    start = len(vertices)
    guide = Vector((0,1,0))
    points = [Vector(p) for p in points]
    def shape(f):
        return (-1 if f<0 else 1)*abs(f)**power
    for i, pos in enumerate(points):
        along = (points[min(i+1,len(points)-1)]-points[max(0,i-1)]).normalized()
        if abs(along.dot(guide))>.98:
            guide = along.orthogonal().normalized()
        cross = along.cross(guide).normalized()
        guide = cross.cross(along).normalized()
        for j in range(count):
            a = tau*j/count
            crinkle = fold*(.52*cos(8*a+.41*i)+.32*sin(13*a-.31*i)+.16*sin(19*a+i*.39))
            point = pos+guide*shape(cos(a))*(width[i]+crinkle)+cross*shape(sin(a))*((depth or width)[i]+crinkle)
            vertices.append(point*.01)
            if i:
                k = start+(i-1)*count
                p,q = k+j,k+(j+1)%count
                faces.append((p,q,q+count,p+count))
                slots.append(key)
    end = len(vertices)-count
    faces.extend([tuple(reversed(range(start,start+count))),tuple(range(end,end+count))])
    slots.extend([key,key])


def profile(key, rows, count=22, fold=0., power=.88):
    tube(key,[(x,0,z) for x,w,h,z in rows],[w for x,w,h,z in rows],
         [h for x,w,h,z in rows],count,fold,power)


def trim(key, x, w, h, r=.068):
    tube(key,[(x,w*cos(a*tau/44),h*sin(a*tau/44)) for a in range(45)],[r]*45,count=6)


def save(part):
    name = "SM_Tarn"+part
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices,[],faces)
    mesh.update()
    used = sorted(set(slots))
    for key in used:
        mesh.materials.append(materials[key])
    uv = mesh.uv_layers.new(name='UV0')
    for p,key in zip(mesh.polygons,slots,strict=True):
        p.use_smooth = len(p.vertices)==4
        p.material_index = used.index(key)
        k = max(range(3),key=lambda i:abs(p.normal[i]))
        for j in p.loop_indices:
            v = mesh.vertices[mesh.loops[j].vertex_index].co
            uv.data[j].uv = v[(k+1)%3]/.128,v[(k+2)%3]/.128
    assert not mesh.validate()
    obj = bpy.data.objects.new(name,mesh)
    bpy.context.scene.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,object_types={'MESH'},
        apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',
        mesh_smooth_type='FACE',bake_anim=False)
    print(name,len(mesh.loop_triangles),[round(d*100,2) for d in obj.dimensions],used)
    vertices.clear()
    faces.clear()
    slots.clear()
    return obj


# Wool sleeve, gathered into a double-stitched leather vambrace.
profile('Wool',[(x, 4.35-x*.101+.29*cos(2*x), 4.1-x*.098+.41*sin(1.64*x),0)
                for x in range(-41,-11)],48,.46)
profile('Leather',[(-16,6.37,5.94,0),(-15.7,6.48,6.05,0),(-15,6.33,5.91,0),
    (-12,5.45,5.19,0),(-7,4.41,4.05,0),(-3,3.91,3.48,0),(-.9,3.65,3.08,0),(.22,3.75,3.18,0)],36,.079,1.)
for x,w,h in [(-15,6.46,6.06),(-5,4.38,3.95),(-1.42,4.05,3.56)]:
    profile('Binding',[(x+d,w-.15*d+v,h-.15*d+v,0) for d,v in
        [(-.69,-.21),(-.63,0),(-.5,.055),(.51,.05),(.63,0),(.68,-.21)]],36,.015,1.)
    trim('Bronze',x-.39,w+.13,h+.13)
    trim('Leather',x+.41,w,h,.083)
for s in (-1,1):
    for j in range(14):
        x=-14+.56*j
        tube('Thread',[(u,s*(3.5-.13*u),2.11-.084*u) for u in (x,x+.34)],[.052,.052],count=5)
# Tapered steel panel with an inlaid diamond, deliberately unlit by magic.
profile('Iron',[(-14.3,.16,.12,5.9),(-12.4,2.31,.37,5.33),(-10.8,2.49,.45,4.89),
    (-7.3,1.71,.35,4.16),(-5.3,.16,.14,3.89)],16,.015,.62)
for s in (-1,1):
    tube('Bronze',[(-13.55,0,5.97),(-10.86,s*1.72,5.28),(-6.5,0,4.27)],[.08,.112,.07],count=7)
    tube('Binding',[(-12.8,0,5.83),(-10.86,s*.99,5.39),(-7.7,0,4.64)],[.07,.12,.06],count=7)
save('Cuff')

profile('Leather',[(-2.65,2.81,2.31,0),(-1.61,3.04,2.51,0),(-.42,3.19,2.48,0),
    (.26,3.04,2.33,0),(1.8,3.41,2.27,-.07),(4.5,4.11,2.01,-.23),
    (7.3,4.19,1.68,-.12),(8.63,4.01,1.35,-.03),(9.23,3.67,1.15,-.08),
    (9.68,2.34,.95,-.05),(9.92,.82,.76,0)],36,.045,.79)
for y in (-3.04,-1.,1.,3.04):
    k = abs(y)/3.
    tube('Binding',[(.4,y*.55,2.18-.21*k),(3.9,y*.78,1.84-.41*k),
         (7.8,y,1.59-.47*k),(9.1-.73*k,y,.81)],[.031,.082,.12,.04],count=7)
    tube('Leather',[(7.4,y,.48),(8.5,y,.49),(9.37-.58*k,y,.37)],
         [.75,.97,.8],[.69,.99-.31*k,.67],count=14)
save('Palm')

profile('Leather',[(-.91,.54,.49,0),(-.58,.94,.92,0),(.12,1.03,1.06,0),
    (.74,1.01,.99,0),(2.49,.89,.94,0),(2.91,.91,.9,0),(3.17,.88,.87,0),
    (3.55,.96,.95,0),(3.93,.88,.83,0),(4.47,.56,.59,0)],16,.025)
for s in (-1,1):
    tube('Binding',[(x,s*w,.19) for x,w in ((0,1.01),(.86,1.0),(2.7,.9),(3.65,.93))],[.04]*4,count=6)
save('Digit')
profile('Leather',[(-.69,.61,.63,0),(-.26,.9,.94,0),(.37,.88,.87,0),(1.67,.79,.79,-.054),
    (2.18,.84,.85,-.13),(2.39,.8,.76,-.2),(3.22,.78,.78,-.41),(4.01,.72,.64,-.61),
    (4.45,.51,.48,-.72),(4.59,.23,.25,-.8)],16,.023)
for s in (-1,1):
    tube('Binding',[(.14,s*.89,.1),(1.91,s*.82,-.11),(3.71,s*.74,-.44),(4.34,s*.58,-.67)],
         [.043,.045,.045,.024],count=6)
save('Tip')
profile('Leather',[(-1.7,.81,.89,0),(-.47,1.48,1.61,0),(.64,1.57,1.64,0),(2.21,1.31,1.29,0),
    (3.35,1.13,1.17,.04),(3.88,1.19,1.2,.14),(4.22,1.11,1.01,.16),
    (5.6,1.03,.96,.18),(6.43,.84,.87,.21),(6.91,.37,.42,.21)],18,.029)
trim('Binding',3.75,1.15,1.19,.056)
save('Thumb')
for j, obj in enumerate(bpy.context.scene.objects):
    obj.location.y = .16*j
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'TarnHands.blend'),compress=True)
