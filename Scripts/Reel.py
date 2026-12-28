"""Encode a sequence of real fixed-step game captures via the local Blender VSE."""
import bpy
import sys
from pathlib import Path
folder=Path(sys.argv[-1]).resolve()
images=sorted(folder.glob("clip*.png"))
assert len(images)>20
scene=bpy.context.scene
scene.render.resolution_x=1280
scene.render.resolution_y=536
scene.render.resolution_percentage=100
scene.render.fps=15
scene.render.fps_base=1
scene.view_settings.view_transform="Standard"
scene.frame_start=1
scene.frame_end=len(images)
seq=scene.sequence_editor_create()
strip=seq.strips.new_image("Range",str(images[0]),1,1)
for im in images[1:]:
    strip.elements.append(im.name)
strip.frame_final_duration=len(images)
settings=scene.render.image_settings
if hasattr(settings,"media_type"):
    settings.media_type="VIDEO"
settings.file_format="FFMPEG"
scene.render.ffmpeg.format="MPEG4"
scene.render.ffmpeg.codec="H264"
scene.render.ffmpeg.constant_rate_factor="HIGH"
scene.render.filepath=str(folder.parent/("Motion.mp4" if folder.name.startswith("Reel-Motion") else "Range.mp4"))
print("FRAMES",len(images))
bpy.ops.render.render(animation=True)
print("REEL COMPLETE")
