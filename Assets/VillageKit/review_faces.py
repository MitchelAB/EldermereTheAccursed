import bpy as b
from pathlib import Path
from mathutils import Vector
folder=Path(__file__).resolve().parent
b.ops.wm.open_mainfile(filepath=str(folder/'VillagePerformers.blend'))
s=b.context.scene
s.cycles.device='CPU'
s.cycles.samples=4
s.render.resolution_x=760
s.render.resolution_y=410
s.render.resolution_percentage=100
for i,ob in enumerate(sorted([o for o in s.objects if not o.hide_render],key=lambda x:x.name)):
    ob.location=(0,.19*(2*i-1),0)
    ob.rotation_euler.z=.26*(1-2*i)
def place(data,xyz):
    o=b.data.objects.new(data.name,data)
    b.context.collection.objects.link(o)
    o.location=xyz
    o.rotation_euler=(Vector((0,0,.15))-o.location).to_track_quat('-Z','Y').to_euler()
    return o
s.camera=place(b.data.cameras.new('Faces'),(1.35,0,.155))
s.camera.data.lens=65
for i,(xyz,watts) in enumerate([((.68,-.52,.58),12),((.52,.38,.14),4),((-.33,0,.7),24)]):
    data=b.data.lights.new(str(i),'AREA')
    data.energy=watts
    data.size=.34
    place(data,xyz)
s.render.filepath=str(folder/'FaceStudy.png')
b.ops.render.render(write_still=True)
