"""Project actual Blender faces into static SVG sheets without using a renderer."""
import bpy
from pathlib import Path
from mathutils import Vector
import json
from html import escape

root=Path(__file__).resolve().parents[1]
source=root/'Assets'/'Valemere'

def project(name,view):
    obj=bpy.data.objects['SM_'+name]
    z=Vector(view).normalized()
    x=Vector((0,0,1)).cross(z).normalized()
    y=x.cross(z)
    light=Vector((-.55,-.2,1)).normalized()
    pts=[(p.dot(x),p.dot(y),p.dot(z)) for p in (v.co for v in obj.data.vertices)]
    left,top,_=map(min,zip(*pts))
    right,bottom,_=map(max,zip(*pts))
    scale=min(470/(right-left),338/(bottom-top))
    def screen(i):
        u,v,_=pts[i]
        return f'{275+(u-(left+right)/2)*scale:.1f},{200+(v-(top+bottom)/2)*scale:.1f}'
    def depth(face):
        return sum(pts[i][2] for i in face.vertices)/len(face.vertices)
    s=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 550 426">',
       '<rect width="550" height="426" fill="#1c2424"/>',
       '<path stroke="#967e59" opacity=".6" d="M18 34V18H34 M516 18H532V34 M18 392V408H34 M516 408H532V392" fill="none"/>']
    for face in sorted(obj.data.polygons,key=depth):
        n=face.normal
        if n.dot(z)<0:n=-n
        brightness=.74+max(0,n.dot(light))*.6
        mat=obj.data.materials[face.material_index]
        color='#'+''.join(f'{min(255,round(255*brightness*c**.45+7)):02x}' for c in mat.diffuse_color[:3])
        points=' '.join(map(screen,face.vertices))
        s.append(f'<polygon fill="{color}" stroke="{color}" stroke-width=".45" points="{points}"/>')
    size=' × '.join(f'{v:.2f}' for v in clay[name]['size'])
    s.append(f'<text x="275" y="400" fill="#dfc49a" font-family="Georgia" font-size="17" text-anchor="middle">{escape(size)} m</text></svg>')
    (dest/(name+'.svg')).write_text('\n'.join(s),encoding='utf8')
    print('PLATE',name,len(obj.data.polygons))
views={'Handcart':(-.61,-1,.55),'HillsideCrypt':(-1,-.43,.55),
       'ChoppingBlock':(.46,-1,.61),'RainTub':(.39,-1,.78),'Woodpile':(-.57,-1,.39)}
views.update(WindlassWell=(-1,.58,.6),CrookedLantern=(.22,-1,.29),WovenHurdle=(-.45,-1,.36),
             WellFlags=(0,-.58,1),ByreWalk=(-.13,-.53,1))
for kit,group in [('Roadside','Roadside'),('Workyard','Approach'),('Threshold','Approach'),
                  ('Wellhouse','Green'),('Wattle','Green'),('Green','Green')]:
    dest=root/'Saved'/'Review'/group
    dest.mkdir(exist_ok=True,parents=True)
    clay=json.loads((source/kit/'Kit.json').read_text())
    bpy.ops.wm.open_mainfile(filepath=str(source/kit/(kit+'.blend')))
    for name in clay:project(name,views.get(name,(.4,-1,.24)))
