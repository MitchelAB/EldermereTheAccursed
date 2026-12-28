"""Make a removable terrain-fitted variant of the existing crypt. Blender, CPU only."""
from pathlib import Path
prefix,marker,_=Path(__file__).with_name('Valemere.py').read_text(encoding='utf8').partition('# End of reusable mesh helpers')
assert marker
exec(prefix)
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ValeTerrain import on_fold,rot

base=json.loads((out/'Layout.json').read_text())
(_,x,y,z,yaw,scale,_),=[s for s in base['sites'] if s[0]=='Crypt']
assert scale==1 and palette==base['palette']
def grade(a,b):
    return on_fold(*rot(x,y,yaw,a,b))-z

# Keep the original door, ironwork, towers and carved arch. Identify the four
# stone steps by measured bounds, independent of their order in the library.
with bpy.data.libraries.load(str(out/'Valemere.blend'),link=False) as (source,dest):
    dest.objects=['SM_Crypt']
old=dest.objects[0].data
old.calc_loop_triangles()
assert len(old.loop_triangles)==base['parts']['Crypt']['tris']
removed=[0]*4
for face in old.polygons:
    pts=[V((v.x,-v.y,v.z)) for v in (old.vertices[i].co for i in face.vertices)]
    mat=old.materials[face.material_index].name.split('.')[0]
    for j in range(4):
        if mat=='stone' and all(abs(abs(p.x+1.72-j*.42)-.24)<.0001 and
            abs(abs(p.y)-1.45)<.0001 and abs(abs(p.z+.18-j*.105)-.17)<.0001 for p in pts):
            removed[j]+=1
            break
    else:
        paint=old.uv_layers['Paint'].data
        value=sum(paint[i].uv.y for i in face.loop_indices)*2/len(pts)
        poly(pts[::-1],mat,value)
assert removed==[6]*4,removed
out=out/'Threshold'
out.mkdir(exist_ok=True)
random.seed(8125)

def ashlar(a,b,width,span,top,bottom,tone):
    # Split corners and a narrow broken, slightly cupped lip. The foot of
    # each stone extends below the local grade, even at the outer ends.
    r=rand(.017,.04)
    corners=[(0,r),(r,0),(width-r,0),(width,r),(width,span-r),(width-r,span),(r,span),(0,span-r)]
    floor=[V((a+i,b+j,bottom)) for i,j in corners]
    upper=[V((p.x,p.y,top-.028)) for p in floor]
    centre=V((a+width*.5,b+span*.5,top))
    cap=[V((p.x+(centre.x-p.x)*.08,p.y+(centre.y-p.y)*.045,top+rand(-.006,.004))) for p in upper]
    ink=rand(.82,1.05)
    poly(floor[::-1],tone,ink*.65)
    for j in range(8):
        for lo,hi,s in [(floor,upper,.8),(upper,cap,1.08)]:
            poly([lo[j-1],lo[j],hi[j],hi[j-1]],tone,ink*s)
        poly([cap[j-1],cap[j],centre],tone,ink)

# The smooth walking plane follows the centre of each tread. Low kerbs
# and buried footings follow the same incline, independent of the door.
start=-2.56
run=.26
n=9
toe=grade(start,0)+.014
rise=(.099-toe)/n
assert .15<rise<.19 and math.degrees(math.atan(rise/run))<37
def slope(a):
    return toe+rise*(a-start)/run
for j in range(n):
    a=start+run*j
    top=slope(a+run*.5)
    seams=[-1.31]+[k*.655+(.13 if j%2 else -.13)+rand(-.065,.065) for k in [-1,0,1]]+[1.31]
    for b,c in zip(seams,seams[1:]):
        low=min(grade(i,t) for i in [a,a+run] for t in [b,c])-.12
        ashlar(a,b+.004,run+.003,c-b-.008,top,low,pick(['ash','stone','stone','cobble']))
    for sign in (-1,1):
        b=1.31 if sign==1 else -1.58
        low=min(grade(i,t) for i in [a,a+run] for t in [b,b+.27])-.13
        ashlar(a,b,run-.004,.27,top+rand(.08,.125),low,'slate')
        if j%2==0:
            lump((a+.1,sign*1.56,top+.08),.09,.068,.04,'moss',6)
# Extend the existing pillars and wall courses down through the hillside.
for sign in (-1,1):
    for j in range(6):
        b=sign*(1.8+j*.595)
        front=-.825 if j in (0,3) else -.27
        back=.81
        low=min(grade(i,b+t) for i in (front,back) for t in (-.32,0,.32))
        row=0
        while .045-row*.255>low-.08:
            h=.045-row*.255
            ashlar(front+rand(-.04,.02),b-.294,back-front,.588,h,h-.264,pick(['ash','slate','stone']))
            row+=1
        for k in range(5):
            u,v=front-rand(.04,.33),b+rand(-.27,.27)
            if abs(v)<1.7:continue
            lump((u,v,grade(u,v)-.018),rand(.1,.22),rand(.09,.2),rand(.11,.24),pick(['moss','slate','stone']))
key='HillsideCrypt'
lo=list(map(min,zip(*verts)))
hi=list(map(max,zip(*verts)))
save(key)
parts[key].update(min=lo,max=hi)
assert parts[key]['tris']<14500
(out/'Kit.json').write_text(json.dumps(parts,indent=2))
(out/'Steps.json').write_text(json.dumps(dict(start=start,run=run,rise=rise,count=n,toe=toe,width=2.62),indent=2))
bpy.context.preferences.filepaths.file_preview_type='NONE'
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Threshold.blend'))
bpy.ops.wm.open_mainfile(filepath=str(out/'Threshold.blend'))
obj=bpy.data.objects['SM_'+key]
obj.data.calc_loop_triangles()
assert len(obj.data.loop_triangles)==parts[key]['tris'] and len(obj.data.uv_layers)==2
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(out/('SM_'+key+'.fbx')))
obj,=bpy.context.selected_objects
assert len(obj.data.uv_layers)==2 and len(obj.data.polygons)==parts[key]['tris']
assert max(abs(a-b) for a,b in zip(obj.dimensions,parts[key]['size']))<.004
print('THRESHOLD PASS',parts[key]['tris'],'triangles, rise',rise,'m')
