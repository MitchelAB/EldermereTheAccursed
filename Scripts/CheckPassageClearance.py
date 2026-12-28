# Read the native geometry check output without loading the editor.
from pathlib import Path
import re
import math

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Saved/Artifacts/PassageKit"
SRC = ROOT / "Source/WarlockStory/Private"
walk = (SRC / "Tests/TutorialTrialTest.cpp").read_text()
walk = walk.split("const TArray<FStop> Route={")[1].split("};")[0]
stops = [(int(x), int(y)) for x,y in re.findall(r"\{(-?\d+),(-?\d+)", walk)]
assert len(stops) >= 34 and stops[0]==(-420,0) and stops[-1]==(1840,630)
samples = []
for (x,y),(a,b) in zip(stops,stops[1:]):
    count = max(1, math.ceil(math.hypot(a-x,b-y)/10))
    samples.extend((x+(a-x)*i/count,y+(b-y)*i/count) for i in range(count))

# Test each triangle's bounding box against a 34 cm capsule radius plus
# 6 cm sampling margin. This is conservative and does not simulate Unreal.
def validate(file):
    verts,rooms,probes = [],set(),set()
    for line in file.read_text().splitlines():
        if line.startswith("o "):
            rooms.add(line[2:])
        if line.startswith("v "):
            x,y,z = map(float,line.split()[1:])
            verts.append((100*x,-100*y,100*z))
        if not line.startswith("f "):
            continue
        tri = [verts[int(i)-1] for i in line.split()[1:]]
        xs,ys,zs = zip(*tri)
        if max(zs)<=4 or min(zs)>=209:
            continue
        probes.add((min(xs)-40,max(xs)+40,min(ys)-40,max(ys)+40))
    assert rooms == {"Lesson","Gallery","Beast","Escape"} and len(probes)>50
    blocked = [(round(x),round(y)) for x,y in samples
               if any(l<=x<=r and b<=y<=t for l,r,b,t in probes)]
    if blocked:
        raise ValueError(f"{file.stem} possible overlap at {blocked[:8]}")
    print(file.stem, len(samples), "centreline samples clear at body height")


for name in ("Crypt","Fortress","BuriedSettlement"):
    validate(OUT / (name+".obj"))

finishes = re.findall(r'TEXT\("(/Game/[^.]+)\.', (SRC/"PassageDressing.cpp").read_text())
assert len(finishes)==9
for material in finishes:
    path = ROOT / "Content" / (material.removeprefix("/Game/")+".uasset")
    if not path.is_file():
        raise FileNotFoundError(path)
print("All nine referenced finishes exist")
