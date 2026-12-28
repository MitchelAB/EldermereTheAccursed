"""Small placement overrides relative to the preserved original Valemere layout."""
from ValeTerrain import on_fold,rot
import json
from pathlib import Path

library=Path(__file__).resolve().parents[1]/'Assets'/'Valemere'
base=json.loads((library/'Layout.json').read_text())
def original(key,x):
    site,=[s for s in base['sites'] if s[0]==key and abs(s[1]-x)<.00001]
    return site

well=original('Well',1.6)
lamp=original('Beacon',2.75)
old_fence=original('Hurdle',-8)
fence=(-10.65,-6.33,-22)
fx,fy,ft=fence
fz=on_fold(fx,fy)+.043
# Relocate tufts poking through the well flags, cottage steps and central track.
tufts=[(original('Sedge',x),a,b) for x,a,b in [
    (1.75555,3.78,-2.81),(1.58454,1.14,-4.66),
    (-7.70583,-6.84,-8.87),(-8.64021,-9.65,-7.44),(-7.23023,-8.94,-6.39),
    (-8.31468,-10.19,-6.07),(-6.71503,-6.22,-7.23)]]
def door(d,s=0):
    return rot(-9.4,-11,244,-d,s)
