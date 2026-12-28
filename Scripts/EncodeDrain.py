"""Blender 5.3, background mode. Encode the 20 Hz packaged boss review, no audio."""
from pathlib import Path
import bpy
import sys

root = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
frames = [root / f"Flow{i:03}.png" for i in range(100)]
assert all(p.is_file() for p in frames)
output = root / "SanguineDrain.mp4"
assert not output.exists()
scene = bpy.context.scene
scene.view_settings.view_transform = "Standard"
scene.render.resolution_x, scene.render.resolution_y = 3440, 1440
scene.render.resolution_percentage = 100
scene.render.fps, scene.render.fps_base = 20, 1
scene.render.use_sequencer = True
strip = scene.sequence_editor_create().strips.new_image("Sanguine Drain", str(frames[0]), 1, 1)
for p in frames[1:]:
    strip.elements.append(p.name)
strip.frame_final_duration = len(frames)
scene.frame_start, scene.frame_end = 1, len(frames)
settings = scene.render.image_settings
settings.media_type = 'VIDEO'
settings.file_format = 'FFMPEG'
codec = scene.render.ffmpeg
codec.format, codec.codec = 'MPEG4', 'H264'
codec.constant_rate_factor = 'HIGH'
codec.audio_codec = 'NONE'
scene.render.filepath = str(output)
bpy.ops.render.render(animation=True)
scene.sequence_editor_clear()
video = scene.sequence_editor_create().strips.new_movie("Verify", str(output), 1, 1)
assert video.frame_duration == len(frames) and video.fps == 20
print("Verified", output, video.frame_duration, video.fps)
