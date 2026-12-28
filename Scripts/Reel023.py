"""Encode packaged screenshots at 20 frames per game second. Audio is the game's procedural source mix."""
import bpy
import sys
import wave
from pathlib import Path

source=Path(sys.argv[-1]).resolve()
scene=bpy.context.scene
scene.render.resolution_x=1280
scene.render.resolution_y=720
scene.render.resolution_percentage=100
scene.render.fps=20
scene.render.fps_base=1
scene.view_settings.view_transform="Standard"
scene.frame_start=1
seq=scene.sequence_editor_create()
start=1
def audio(key,delay,gain):
    pcm=source/(key+'.pcm')
    if not pcm.exists():return
    path=pcm.with_suffix('.wav')
    with wave.open(str(path),'wb') as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(24000)
        out.writeframes(pcm.read_bytes())
    strip=seq.strips.new_sound(key,str(path),2,start+round(delay*20))
    strip.volume=gain

for stage in (5,7,8,13):
    frames=sorted(source.glob('Act%02d_*.png'%stage))
    if not frames:continue
    strip=seq.strips.new_image("Scene "+str(stage),str(frames[0]),1,start)
    for f in frames[1:]:strip.elements.append(f.name)
    strip.frame_final_duration=len(frames)
    if stage==5:
        audio("Cue1",2.59,.46)
        audio("Cue4" if (source/'Cue4.pcm').exists() else "Cue3",5.8,.46)
    if stage==7:
        audio("Cue1",.34,.46)
        audio("Cue2",.94,.46)
    if stage==8:audio("Cue2",0,.46)
    if stage==13:audio("DrainSource",0,.41)
    print("ACT",stage,start,len(frames))
    start+=len(frames)
scene.frame_end=start-1
settings=scene.render.image_settings
if hasattr(settings,"media_type"):settings.media_type="VIDEO"
settings.file_format="FFMPEG"
scene.render.ffmpeg.format="MPEG4"
scene.render.ffmpeg.codec="H264"
scene.render.ffmpeg.audio_codec="AAC"
scene.render.ffmpeg.constant_rate_factor="HIGH"
scene.render.filepath=str(source/'Opening023.mp4')
bpy.ops.render.render(animation=True)
print('REEL COMPLETE',start-1)
