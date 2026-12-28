"""Render the Blender actions from their side, then validate a silent H.264 loop review."""
from pathlib import Path
import bpy as b
from mathutils import Vector
p=Path(__file__).resolve().parent
root=p.parents[1]/'Saved'
dest=root/'Artifacts'/'CreatureGaits.mp4'
frames=root/'GaitFrames'
frames.mkdir(exist_ok=True)
def resolution(sc):
    sc.render.resolution_x,sc.render.resolution_y=768,432
    sc.render.resolution_percentage=100
shots=[]
for key,period,step,count in [('RamTrot',36,2,6),('SpiderSkitter',56,4,8)]:
    b.ops.wm.open_mainfile(filepath=str(p/(key+'.blend')))
    scene=b.context.scene
    for obj in list(scene.objects):
        if obj.type in {'CAMERA','LIGHT'}: b.data.objects.remove(obj,do_unlink=True)
    scene.world=b.data.worlds.new('Studio')
    scene.world.color=(.086,.094,.125)
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=3
    scene.cycles.max_bounces=2
    scene.cycles.use_denoising=True
    scene.render.use_persistent_data=True
    resolution(scene)
    def place(data,xyz):
        o=b.data.objects.new(data.name,data)
        b.context.collection.objects.link(o)
        o.location=xyz
        o.rotation_euler=(Vector((0,0,.67))-o.location).to_track_quat('-Z','Y').to_euler()
        return o
    spider=key.startswith('Spider')
    scene.camera=place(b.data.cameras.new('Study'),(3.4,-6.1,3.1) if spider else (2.3,-5.2,1.74))
    scene.camera.data.lens=44 if spider else 66
    b.ops.mesh.primitive_plane_add(size=80,location=(0,0,-.002))
    floor=b.data.materials.new('Slate')
    floor.diffuse_color=(.056,.061,.074,1)
    b.context.object.data.materials.append(floor)
    for j,(pos,rgb,watts) in enumerate([((3,-3,4),(1,.78,.53),680),((-2,1,3),(.61,.76,1),940),((-2,-3,2),(.73,.75,.86),190)]):
        light=b.data.lights.new(str(j),'AREA')
        light.energy=watts
        light.color=rgb
        light.size=2.6
        place(light,pos)
    take=[]
    for i in range(1,period+1,step):
        scene.frame_set(i)
        path=frames/f'{key}{i:03}.png'
        scene.render.image_settings.file_format='PNG'
        scene.render.filepath=str(path)
        b.ops.render.render(write_still=True)
        take.append(path)
    shots+=take*count
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
resolution(s)
s.render.fps=30
s.frame_start,s.frame_end=1,len(shots)
s.view_settings.view_transform='Standard'
editor=s.sequence_editor_create()
clip=editor.strips.new_image('Gaits',str(shots[0]),1,1)
for frame in shots[1:]:
    clip.elements.append(frame.name)
clip.frame_final_duration=len(shots)
s.render.image_settings.media_type='VIDEO'
s.render.image_settings.file_format='FFMPEG'
s.render.ffmpeg.format='MPEG4'
s.render.ffmpeg.codec='H264'
s.render.ffmpeg.constant_rate_factor='HIGH'
s.render.ffmpeg.audio_codec='NONE'
s.render.filepath=str(dest)
b.ops.render.render(animation=True)
s.sequence_editor_clear()
movie=s.sequence_editor_create().strips.new_movie('Verify',str(dest),1,1)
assert movie.frame_duration==len(shots) and abs(movie.fps-30)<.01
print('Verified',dest,movie.frame_duration,movie.fps)
