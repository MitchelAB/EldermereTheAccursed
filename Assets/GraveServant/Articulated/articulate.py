"""Build a rigid-jointed preview from the original servant's procedural geometry.

Run in Blender 5.3 background mode. No changes to the original study or its exports.
"""
from pathlib import Path
import bpy
from mathutils import Vector


folder = Path(__file__).resolve().parent
source = (folder.parent / 'servant.py').read_text()
setup, parts = source.split('# boots, breeches, sleeves and gloves')
legs, rest = parts.split('    # Bent elbows under segmented pauldrons')
arms, torso = rest.split('# Undercoat and cutaway surcoat')
env = {'__file__': str(folder.parent / 'servant.py')}
exec(setup, env)
bpy.context.preferences.filepaths.save_version = 0
scene = bpy.context.scene


def make(name, code, pivot, axis=None):
    before = set(scene.objects)
    exec(code, env)
    new = set(scene.objects)-before
    bpy.ops.object.select_all(action='DESELECT')
    for obj in new:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = min(new, key=lambda o: o.name)
    bpy.ops.object.convert(target='MESH')
    if len(new) > 1:
        bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = obj.data.name = 'SM_Walker'+name
    origin = Vector(pivot)
    correction = (Vector(axis)-origin).rotation_difference(Vector((0,0,-1))) if axis else None
    for v in obj.data.vertices:
        # Carry shoulders and skull forward over the breastplate.
        if name == 'Torso':
            v.co.y -= max(0.,v.co.z-1.15)*.155
            v.co.z -= max(0.,v.co.z-1.37)*.072
        p = v.co-origin
        if correction:
            p = correction @ p
        v.co = Vector((-p.y,p.x,p.z))
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.mesh.quads_convert_to_tris()
    bpy.ops.object.mode_set(mode='OBJECT')
    mesh = obj.data
    mesh.update()
    uv = mesh.uv_layers.new(name='UV0')
    for poly in mesh.polygons:
        k = max(range(3),key=lambda i:abs(poly.normal[i]))
        for j in poly.loop_indices:
            p = mesh.vertices[mesh.loops[j].vertex_index].co
            uv.data[j].uv = (p[(k+1)%3]/2.4,p[(k+2)%3]/2.4)
    assert not mesh.validate()
    assert all(m.name.startswith('Grave') for m in mesh.materials)
    print(obj.name, len(mesh.loop_triangles), tuple(round(d,3) for d in obj.dimensions))
    bpy.ops.export_scene.fbx(filepath=str(folder/(obj.name+'.fbx')), use_selection=True,
        object_types={'MESH'}, apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', bake_anim=False)
    obj.location = (-origin.y,origin.x,origin.z)
    if correction:
        obj.rotation_euler = correction.inverted().to_euler()


# Shorten the front cloth at the knee for the passing foot.
coat = torso.split("b.ops.object.select_all(action='SELECT')")[0]
coat = coat.replace('(.298,.015', '(.689,.015').replace('(.57,0,0,.212', '(.81,0,0,.212')
coat = coat.replace('(.173,0,0,.333,.222),(.53,0,0,.267,.192)',
                    '(.484,0,0,.333,.253),(.727,0,0,.267,.192)')
coat = coat.replace('.55*max(0,cos(a+.23))**12', '.24*max(0,cos(a))**4')
coat = coat.split('# Cowl')[0] + '''
# Deep, torn linen hood. The front lip overhangs the face and sags over one orbit.
def hood(a,u):
    z,x,y,r,s=interp([(1.646,0,-.302,.113,.155),(1.68,0,-.205,.131,.155),
                      (1.683,-.009,-.08,.141,.179),(1.658,-.014,.043,.144,.158),
                      (1.60,-.014,.105,.127,.135),(1.53,-.028,.165,.045,.081)],u)
    g=.005*folds(a,u)
    rim=(1.-u)**5
    split=.012*sin(7*a)+.005*cos(21*a)+.003*cos(43*a)
    sag=-(.083+.036*sin(a*2+.5))*max(0.,-cos(a))**2
    return (x+(r+g)*sin(a),y+rim*(.107*(1.+cos(a))+.031*sin(a+.5)+split),
            z-(s+g)*cos(a)+rim*(sag+split*.58))
cowl=drape(wool,hood,88,17)
cowl.data.flip_normals()
cowl.modifiers.new('Hood lining','SOLIDIFY').thickness=.006
cord(belt,[hood(tau*j/96,.039) for j in range(96)],.0027,True)
loft(black,[(1.463,0,-.026,.068,.112),(1.566,0,-.043,.097,.112),
            (1.724,0,-.045,.106,.106),(1.805,0,-.039,.08,.088)],N=32,H=10)

# Anatomical skull, recessed orbital bowls and a narrow, fractured maxilla.
def cranium(a,u):
    z,x,y,r,s=interp([(1.563,0,-.155,.031,.036),(1.596,0,-.154,.043,.043),
                      (1.616,0,-.121,.063,.069),(1.641,0,-.118,.072,.079),
                      (1.68,0,-.105,.075,.096),(1.73,0,-.096,.072,.084),
                      (1.773,0,-.091,.052,.062),(1.789,0,-.085,.015,.022)],u)
    x=r*sin(a)
    y-=s*cos(a)
    if cos(a)>0:
        orbit=((abs(x)-.031)/.026)**2+((z-1.646-.027*x)/.022)**2
        y+=.031*exp(-orbit*1.42)+.008*exp(-((z-1.607)/.012)**2)*abs(sin(a))
        y-=.003*sin(3*a+u*11)
    return (x,y,z+.002*sin(a*2))
skull=drape(bone,cranium,54,36,None,True)
skull.data.materials.append(black)
for face in skull.data.polygons:
    x,y,z=face.center
    if y<-.146 and (((abs(x)-.031)/.023)**2+((z-1.646-.027*x)/.019)**2<1
                    or (1.599<z<1.63 and abs(x)<.012*(1.-(z-1.599)/.036))):
        face.material_index=1
for side in (-1,1):
    tube(bone,[(.028*side,-.173,1.60),(.058*side,-.158,1.618),(.065*side,-.133,1.633)],
         [.009,.011,.007],9)
    tube(bone,[(.021*side,-.178,1.551),(.048*side,-.126,1.56),(.058*side,-.126,1.598)],
         [.011,.013,.008],9)
loft(black,[(1.532,0,-.158,.021,.016),(1.551,0,-.158,.038,.029),(1.581,0,-.155,.041,.036)],N=18,H=4)
loft(bone,[(1.526,.003,-.164,.013,.019),(1.543,0,-.162,.027,.033),(1.555,0,-.162,.028,.028)],N=17,H=4)
for i in (-3,-2,0,2):
    x=i*.0072+.002
    y=-.193+.00068*i*i
    tube(bone,[(x,y,1.569),(x-.001,y-.001,1.565),(x+.001,y,1.564-R.uniform(.002,.008))],
         [.0038,.0033,.0027],6)
'''
make('Torso', coat, (0,0,0))
arms = arms.replace('for j in range(3):','for j in range(2 if side<0 else 1):',1)
arms = arms.replace('1.291+j*.06','1.336+j*.051')
arms = arms.replace('loft(brass,[(z+v','loft(boot,[(z+v')
arms = arms.replace('-.043*sin(a*s)*(1-u)','-.036*sin(a*s)*(1-u)+.013*sin(a*5+s)*(1-u)')
for side, suffix in [(-1,'A'),(1,'B')]:
    env.update(side=side, x=side*.155, y=side*.072)
    hip = (.11*side,0,.923)
    knee = (.136*side,.072*side,.482)
    ankle = (.155*side,.072*side,.108)
    make('Arm'+suffix,'if True:\n'+arms,(.211*side,.01,1.421))
    env.update(x=side*.155, y=side*.072)
    boot, thigh = legs.split('    loft(wool,')
    make('Thigh'+suffix,'loft(wool,'+thigh,hip,knee)
    # Overlap the ankle cuff with the shoe to conceal the joint during toe-off.
    cuff = 'if True:\n    loft(boot,[(.077,x,y,.051,.071),(.113,x,y,.052,.069),' + boot[boot.index('(.156,x,y,'):]
    make('Shin'+suffix,cuff,knee,ankle)
    make('Foot'+suffix,'if True:\n    loft(boot,' + boot.split('    loft(boot,')[1].split('(.156,x,y,')[0]
         + '(.155,x,y,.046,.058)],.002,H=6)',ankle)

assert len(scene.objects)==9
bpy.ops.wm.save_as_mainfile(filepath=str(folder/'HighlandServant.blend'), compress=True)
