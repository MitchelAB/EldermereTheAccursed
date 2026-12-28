"""Split the approved performance at the two camera cuts without resampling."""
from pathlib import Path
import wave

folder = Path(__file__).resolve().parents[1] / "Assets" / "TitleAtmosphere"
with wave.open(str(folder / "BlackDawn-Hearth.wav")) as source:
    params = source.getparams()
    assert params[:4] == (2, 2, 48000, 21 * 48000)
    original = source.readframes(params.nframes)
    size = 7 * params.framerate * params.nchannels * params.sampwidth
    check = bytearray()
    for i in range(3):
        path = str(folder / f"A_DawnVoice{i}.wav")
        with wave.open(path, "wb") as cue:
            cue.setparams(params._replace(nframes=7 * params.framerate))
            cue.writeframes(original[i * size:(i + 1) * size])
        with wave.open(path) as cue:
            check.extend(cue.readframes(cue.getnframes()))
    assert check == original
    print("Verified three seven-second cues against the original PCM.")
