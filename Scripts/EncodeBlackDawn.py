"""Encode the opening. Use Blender 5.3 -b -P Scripts/EncodeBlackDawn.py -- Review01
for a subtitled MRQ take. No arguments preserves the legacy automation input.
"""
from pathlib import Path
import os
import re
import struct
import sys
import bpy

saved = Path(__file__).resolve().parents[1] / 'Saved'
args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
take = args[0] if args else ''
if take and not re.fullmatch(r'[A-Za-z0-9_]{1,40}', take):
    raise ValueError("Use an MRQ take name, for example Review01")
frames = saved / 'BlackDawnMRQ' / take if take else saved / 'CinemaFrames'
files = [frames / f'Dawn{i:04d}.png' for i in range(504)]
for path in files:
    with path.open('rb') as image:
        header = image.read(24)
        image.seek(-12, 2)
        if (header[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack('>II', header[16:24]) != (1920, 1080)
                or image.read(12) != b'\x00\x00\x00\x00IEND\xaeB\x60\x82'):
            raise RuntimeError(f"Bad dimensions or incomplete PNG in {path}")
output = saved / 'Artifacts' / (f'BlackDawn_{take}.mp4' if take else 'BlackDawn.mp4')
if take and output.exists():
    raise FileExistsError(f"Preserving previous review {output}")
output.parent.mkdir(exist_ok=True)
scene = bpy.context.scene
scene.view_settings.view_transform = 'Standard'
scene.render.resolution_x, scene.render.resolution_y = 1920, 1080
scene.render.resolution_percentage = 100
scene.render.fps = 24
scene.render.fps_base = 1
scene.render.use_sequencer = True
scene.frame_start, scene.frame_end = 1, len(files)
editor = scene.sequence_editor_create()
clip = editor.strips.new_image('The Black Dawn', str(files[0]), 1, 1)
for image in files[1:]:
    clip.elements.append(image.name)
clip.frame_final_duration = len(files)
if take:
    def to_frame(timecode):
        h, m, s, ms = map(int, re.split('[:,]', timecode))
        return 1 + round((3600*h + 60*m + s + ms/1000) * 24)

    font = bpy.data.fonts.load(str(Path(os.environ['WINDIR']) / 'Fonts/georgia.ttf'))
    subtitles = (frames / 'BlackDawn.srt').read_text(encoding='utf-8-sig').strip()
    for cue in re.split(r'\n\s*\n', subtitles):
        number, times, lines = cue.split('\n', 2)
        start, end = map(to_frame, times.split(' --> '))
        if not 1 <= start < end <= len(files) + 1:
            raise ValueError(f"Subtitle {number} is outside the clip")
        text = editor.strips.new_effect(f'Caption {number}', 'TEXT', 2, start, length=end-start)
        text.font, text.font_size = font, 46
        text.text = lines
        text.location = (.5, .14)
        text.color = (1., .94, .82, 1.)
        text.use_outline, text.outline_width = True, .045
        text.outline_color = (.012, .008, .006, .95)
        text.use_shadow = True
        text.shadow_color = (.004, .003, .003, .96)
        text.shadow_offset, text.shadow_blur = .075, .12
        # Short fades keep successive subtitles distinct at cuts.
        fade = min(10, (end-start)//3)
        if fade:
            for frame, alpha in ((start, 0.), (start+fade, 1.), (end-1-fade, 1.), (end-1, 0.)):
                text.blend_alpha = alpha
                text.keyframe_insert(data_path='blend_alpha', frame=frame)
settings = scene.render.image_settings
if hasattr(settings, 'media_type'):
    settings.media_type = 'VIDEO'
settings.file_format = 'FFMPEG'
scene.render.ffmpeg.format = 'MPEG4'
scene.render.ffmpeg.codec = 'H264'
scene.render.ffmpeg.constant_rate_factor = 'HIGH'
scene.render.ffmpeg.audio_codec = 'NONE'
scene.render.filepath = str(output)
bpy.ops.render.render(animation=True)
if take:
    # Check the encoded stream itself and leave one decoded still per camera cut.
    scene.sequence_editor_clear()
    editor = scene.sequence_editor_create()
    movie = editor.strips.new_movie('Decoded review', str(output), 1, 1)
    if movie.frame_duration != 504 or abs(movie.fps - 24) > .001:
        raise RuntimeError(f'Unexpected duration {movie.frame_duration} at {movie.fps} fps')
    print(f'Validated {output}: {movie.frame_duration} frames, {movie.fps} fps, 21 seconds')
    settings.media_type = 'IMAGE'
    settings.file_format = 'PNG'
    for frame in (84, 252, 420):
        scene.frame_set(frame)
        scene.render.filepath = str(output.with_name(f'{output.stem}_{frame}.png'))
        bpy.ops.render.render(write_still=True)
