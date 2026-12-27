"""Encode the 21-second silent review copy from the standalone automation capture."""
from pathlib import Path
import bpy

saved = Path(__file__).resolve().parents[1] / 'Saved'
frames = saved / 'CinemaFrames'
files = [frames / f'Dawn{i:04d}.png' for i in range(504)]
if not all(f.is_file() for f in files):
    raise RuntimeError("Incomplete capture")
scene = bpy.context.scene
scene.view_settings.view_transform = 'Standard'
scene.render.resolution_x, scene.render.resolution_y = 1920, 1080
scene.render.resolution_percentage = 100
scene.render.fps = 24
scene.frame_start, scene.frame_end = 1, len(files)
editor = scene.sequence_editor_create()
clip = editor.strips.new_image('The Black Dawn', str(files[0]), 1, 1)
for image in files[1:]:
    clip.elements.append(image.name)
clip.frame_final_duration = len(files)
settings = scene.render.image_settings
if hasattr(settings, 'media_type'):
    settings.media_type = 'VIDEO'
settings.file_format = 'FFMPEG'
scene.render.ffmpeg.format = 'MPEG4'
scene.render.ffmpeg.codec = 'H264'
scene.render.ffmpeg.constant_rate_factor = 'HIGH'
scene.render.filepath = str(saved / 'Artifacts' / 'BlackDawn.mp4')
bpy.ops.render.render(animation=True)
