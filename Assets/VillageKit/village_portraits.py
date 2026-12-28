"""Two isolated portrait studies. Reuse neck joint and lid landmarks from face_detail."""
from pathlib import Path
from math import exp, sin, cos
import random
import bpy as b
folder=Path(__file__).resolve().parent
exec((folder/'face_detail.py').read_text().split('heads=[]')[0])
from math import exp, sin, cos
import random
# Lower the pointed seam and draw the guide's linen coif in around the temples.
cap=hood.replace('def hood','def oldhood').replace('cowl=drape','''
def hood(a,u):
    x,y,z=oldhood(a,u)
    crown=max(0,-cos(a))
    if rogue: return x*1.04,y-.014*crown,z-.014*crown**35
    return x*.866,y+.046*crown*(1-u)**2,z-.029*crown**34-.012*crown+.005*sin(a*3)
cowl=drape''').replace('hood,46,13','hood,94,26')
cap+="""
for j in (1,2):
    cord(boot,[hood(i*tau/116,.017*j) for i in range(116)],.00083,True)
"""
detail=detail.replace('return f+h*blend','''chin=g(q,z,0,87,23,14)
    h+=(-5 if not rogue else 2)*chin
    h-=3*g(q,z,42,151,18,14)
    h-=3.4*g(q,z,0,141,10,9)
    h+=1.2*g(x,z,-19,147,15,12)
    return f+h*blend''').replace('1.36+1.95','1.18+1.22').replace('(.035+.965','(.035+.965')
detail=detail.replace('range(105)','range(162)').replace('drop=(11 if rogue else 25)','drop=(2 if rogue else 18)').replace('1.28,4.28','.58,2.85').replace('range(520)','range(980)').replace('82,99','81,105').replace('4.2,15.6','6.8,19.6').replace('range(83)','range(128)').replace('5+.17*x','8+.23*x')
detail=detail.replace('range(49)','range(74)').replace('121,168','168,198').replace('.75,4.25','.62,2.74')
# Keep the socket region fixed for blink geometry.
def paint(ob,rogue):
    mesh=ob.data
    rng=random.Random(95+rogue)
    ids={v.index:p.material_index for p in mesh.polygons for v in [mesh.vertices[i] for i in p.vertices]}
    colors=mesh.color_attributes.new(name='Pigment',type='BYTE_COLOR',domain='POINT')
    def bell(x,y,w,h):return exp(-(x/w)**2-(y/h)**2)
    for v in mesh.vertices:
        depth,x,z=v.co*1000
        q=abs(x)
        slot=mesh.materials[ids[v.index]].name[5:]
        noise=rng.uniform(-1,1)
        hue=1
        if slot=='Skin':
            flush=bell(q-39,z-146,20,13)+.78*bell(q,z-139,14,10)
            socket=bell(q-31,z-170,21,10)
            fold=bell(q-17-.42*(138-z),z-121,3,17)
            lip=bell(q,z-112,30,7)
            hue=(1-.62*socket-.21*fold-.28*lip-.36*bell(q,z-133,16,3))
            hue*=max(.24,1-.000113*q*q-.00045*max(0,z-184)**2-.00046*max(0,106-z)**2)
            hue*=1+.043*noise+.024*sin(.71*x+.34*z)-.33*(noise>.85)*flush
            if rogue: hue*=1-.54*min(1,max(0,(106+.58*q-z)/10))
            rgb=(.29+.035*flush,.137-.039*flush,.081-.024*flush) if rogue else (.32+.035*flush,.163-.048*flush,.108-.029*flush)
        elif slot=='Hair':
            hue=.83+.27*noise+.22*sin(x*1.4+z*.21)
            rgb=(.022,.014,.009) if rogue else (.061,.027,.012)
        elif slot=='Cloth':
            hue=(.89+.12*noise+.08*sin(x*.08+z*.14))*(.42 if depth<90 else 1)
            rgb=(.028,.023,.019) if rogue else ((.172,.128,.084) if z>90 else (.033,.055,.049))
        elif slot=='Lip':
            hue=.81+.12*noise
            rgb=(.215,.071,.052)
        elif slot=='Sclera':rgb=(.185,.151,.122)
        elif slot=='Iris':rgb=(.034,.024,.011) if rogue else (.026,.057,.053)
        else:rgb=mesh.materials[ids[v.index]].diffuse_color[:3]
        colors.data[v.index].color=(*(k*hue for k in rgb),1)
    for m in mesh.materials:
        tree=m.node_tree
        shader=tree.nodes.get('Principled BSDF')
        vc=tree.nodes.new('ShaderNodeVertexColor')
        vc.layer_name='Pigment'
        tree.links.new(vc.outputs[0],shader.inputs['Base Color'])
        shader.inputs['Roughness'].default_value=.81 if m.name!='GraveSkin' else .62
for rogue,name in ((False,'Guide'),(True,'Outlaw')):
    env['rogue']=rogue
    make(name+'Portrait',cap+base+detail,(0,0,1.498))
    ob=b.context.object
    ob.location=(0,0,0)
    paint(ob,rogue)
    b.ops.export_scene.fbx(filepath=str(folder/(ob.name+'.fbx')),use_selection=True,
        object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',bake_anim=False,colors_type='SRGB')
    ob.location=(0,.176*(2*rogue-1),0)
    ob.rotation_euler.z=.35*(1-2*rogue)
s=scene
preview=(folder/'review_faces.py').read_text()
exec(preview[preview.index('def place'):preview.index('s.render.filepath')])
s.render.resolution_x=1040
s.render.resolution_y=580
s.render.resolution_percentage=100
s.cycles.samples=8
s.render.filepath=str(folder/'VillagePortraits.png')
b.ops.wm.save_as_mainfile(filepath=str(folder/'VillagePortraits.blend'),compress=True)
b.ops.render.render(write_still=True)
