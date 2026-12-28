"""Offline PCM measurements. No playback or changes to user settings."""
from array import array
from math import log10, sqrt
from pathlib import Path
import wave


def db(sample):
    return 20 * log10(max(sample, 1e-10) / 32768)


sources = sorted((Path(__file__).resolve().parents[1] / "Assets/TitleAtmosphere").glob("A_Cast*.wav"))
if len(sources) != 6:
    raise RuntimeError("Expected one cue for each Accursed school")
for path in sources:
    with wave.open(str(path), "rb") as stream:
        if stream.getsampwidth() != 2 or stream.getnchannels() != 1:
            raise ValueError(path)
        pcm = array("h", stream.readframes(stream.getnframes()))
        rate = stream.getframerate()
    peak = max(map(abs, pcm))
    if peak == 0 or peak >= 32767:
        raise ValueError(f"Silent or full scale source {path}")
    rms = sqrt(sum(s*s for s in pcm)/len(pcm))
    print(f"{path.stem} {len(pcm)/rate:.2f}s peak {db(peak):.2f} RMS {db(rms):.2f} dBFS")
