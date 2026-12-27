"""Generate original, peak-limited introductory spell cues using Blender's NumPy."""
from pathlib import Path
import wave
import numpy as np

rate = 32000
rng = np.random.default_rng(503)
for name, pitch, tail, sweep in (
    ("Void", 96, 1.15, 235), ("Blood", 119, .76, 122), ("Soul", 391, 1.52, -125),
    ("Gravity", 61, 1.07, 160), ("Shadow", 88, .67, 310), ("Necromancy", 73, 1.66, -29)
):
    t = np.arange(int(rate*tail))/rate
    u = t/tail
    phase = 2*np.pi*(pitch*t + sweep*.116*(1-np.exp(-t/.116)))
    wind = np.interp(t*3400, np.arange(int(tail*3400)+2), rng.standard_normal(int(tail*3400)+2))
    hiss = wind * np.sin(np.pi*u)**.36 * np.exp(-u*4.5)
    signal = (.5*np.sin(phase)+.23*np.sin(phase*1.51)+.13*np.sin(phase*3.02))*np.exp(-5*u)
    if name == "Soul":
        signal += .45*np.sin(phase*2.005)*np.exp(-3*u)
        hiss *= .22
    if name == "Shadow":
        hiss *= 2.5
    if name == "Gravity":
        signal += .4*np.sin(phase*.75)*np.exp(-3*u)
    if name in ("Blood", "Necromancy"):
        for at in rng.uniform(0.02,tail*.63,12):
            a = np.maximum(0,t-at)
            signal += .3*np.sin(a*rng.uniform(1200,5600))*np.exp(-a*68)
    signal = (signal + .68*hiss)*np.minimum(1,t/.02)*np.minimum(1,(tail-t)/.09)
    signal *= .49/np.max(abs(signal))
    with wave.open(str(Path(__file__).parent/f"A_Cast{name}.wav"),"wb") as out:
        out.setparams((1,2,rate,len(t),"NONE","NONE"))
        out.writeframes(np.int16(signal*32767).tobytes())
