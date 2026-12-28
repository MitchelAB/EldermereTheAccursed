"""Original seamless mono layers from seeded noise. No external recordings."""
from array import array
from math import exp, sin, tau, sqrt
from pathlib import Path
import random
import wave

RATE = 24000


def layer(name, seconds, seed, low, high):
    rng = random.Random(seed)
    count = RATE * seconds
    noise = array("f", (rng.uniform(-1, 1) for _ in range(count)))
    slow = fast = smooth = 0.
    a, b = (1-exp(-tau*hz/RATE) for hz in (low, high))
    samples = []
    # Warm up the filters with the end of the loop.
    for i in range(-RATE, count):
        slow += a*(noise[i]-slow)
        fast += b*(noise[i]-fast)
        smooth += b*(fast-slow-smooth)
        if i < 0:
            continue
        t = tau*i/count
        if name == "Water":
            wavelet = (.5+.5*sin(9*t+sin(4*t)+.45*sin(17*t)))**3
            v = (.35+.55*wavelet+.10*sin(3*t))*smooth + .18*wavelet*(fast-slow)
        else:
            gust = .61+.16*sin(3*t)+.12*sin(5*t+.9)+.08*sin(11*t)
            v = gust*smooth + .042*gust**3*(fast-slow)
        samples.append(v)
    scale = 32767*.28/max(map(abs, samples))
    pcm = array("h", (round(scale*s) for s in samples))
    rms = sqrt(sum(s*s for s in pcm)/count)
    print(name, "RMS", round(rms), "wrap delta", abs(pcm[0]-pcm[-1]))
    with wave.open(str(Path(__file__).with_name(f"A_Tarn{name}.wav")), "wb") as out:
        out.setparams((1, 2, RATE, count, "NONE", "NONE"))
        out.writeframes(pcm.tobytes())


if __name__ == "__main__":
    layer("Wind", 23, 8602, 60, 300)
    layer("Water", 17, 1776, 220, 1850)
