"""Individual Blender geometry studies. Does not edit the source kit."""
import bpy,math
from pathlib import Path
from mathutils import Vector as V
base=Path(__file__).resolve().parents[1]
target=base/'Saved'/'Review'/'Kit'
target.mkdir(exist_ok=True,parents=True)
s=bpy.context.scene
s.render.engine='CYCLES'
s.cycles.samples=5
s.cycles.use_denoising=True
s.render.threads_mode='FIXED'
s.render.threads=5
s.render.resolution_x=760
s.render.resolution_y=650
s.render.resolution_percentage=100
s.render.image_settings.file_format='PNG'
s.world=bpy.data.worlds.new('Dusk')
s.world.color=(.23,.28,.36)
bpy.ops.object.camera_add()
cam=bpy.context.object
cam.data.type='ORTHO'
s.camera=cam
bpy.ops.object.light_add(type='SUN',location=(-8,2,14))
bpy.context.object.data.energy=2.6
bpy.context.object.data.angle=.18
bpy.context.object.rotation_euler=(.17,-.71,-.44)
for m in bpy.data.materials:
    m.use_nodes=True
    p=m.node_tree.nodes.get("Principled BSDF")
    p.inputs['Base Color'].default_value=m.diffuse_color
    p.inputs['Roughness'].default_value=.87
    if m.name=='lit':
        p.inputs['Emission Color'].default_value=(1,.4,.08,1)
        p.inputs['Emission Strength'].default_value=3
for o in s.objects:
    if o.type=='MESH':o.hide_render=True
bpy.ops.mesh.primitive_plane_add(size=300,location=(0,0,-.03))
plane=bpy.context.object
mat=bpy.data.materials.new('Backdrop')
mat.diffuse_color=(.078,.081,.094,1)
plane.data.materials.append(mat)
for key in ['Hall','Byre','Well','Thorn0','Fir','Crypt','Ruin','Hurdle','Beacon','Casks','Crag','Thorn1','Bramble','Sedge','Cartway','Fold']:
    o=bpy.data.objects['SM_'+key]
    o.hide_render=False
    o.location=(0,0,0)
    c=sum((V(v) for v in o.bound_box),V())/8
    cam.location=c+V((-15,11,10))
    cam.rotation_euler=(c-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=max(o.dimensions)*1.51
    plane.hide_render=key in ('Cartway','Fold')
    if plane.hide_render:
        cam.location=c+V((-22,20,56))
        cam.rotation_euler=(c-cam.location).to_track_quat('-Z','Y').to_euler()
    s.render.filepath=str(target/(key+'.png'))
    bpy.ops.render.render(write_still=True)
    o.hide_render=True
print('KIT PREVIEWS PASS')
