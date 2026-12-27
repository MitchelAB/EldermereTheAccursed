"""Index the 24 Unreal PNGs captured by VisualBenchmark.Schools with -WarlockContactPhases."""
import argparse
import hashlib
from pathlib import Path
import struct


DEFAULT = Path(__file__).resolve().parents[1] / "Saved/Artifacts/ContactPhases"
SCHOOLS = ("Void", "Blood", "Shadow", "Gravity", "Necromancy", "Soul")


def inspect_png(path):
    data = path.read_bytes()
    if (data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR"
            or data[-8:] != b"IEND\xaeB\x60\x82"):
        raise ValueError(f"Incomplete PNG capture at {path}")
    size = struct.unpack(">II", data[16:24])
    if not all(size):
        raise ValueError(f"Invalid dimensions at {path}")
    return size, hashlib.sha256(data).digest()


def gallery(folder):
    rows = []
    dimensions = set()
    seen = set()
    for school in SCHOOLS:
        frames = []
        for phase in range(1, 5):
            filename = f"Study_{school}Impact_{phase:02d}.png"
            size, digest = inspect_png(folder / filename)
            if digest in seen:
                raise ValueError(f"Duplicate capture at {filename}. Check the benchmark viewport.")
            dimensions.add(size)
            seen.add(digest)
            frames.append(f'<a href="{filename}"><img src="{filename}" alt="{school} contact frame {phase}">'
                          f'<span>0{phase}</span></a>')
        rows.append(f'<section><h2>{school}</h2><div class="strip">{"".join(frames)}</div></section>')
    if len(dimensions) != 1:
        raise ValueError(f"Mixed viewport sizes {sorted(dimensions)}")
    width, height = dimensions.pop()
    return PAGE.replace("@SIZE@", f"{width} × {height}").replace("@ROWS@", "".join(rows))


PAGE = """<!doctype html>
<html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Eldermere · Spell impacts</title>
<style>
*{box-sizing:border-box}body{background:#121113;color:#ede5d9;margin:0 auto;max-width:1800px;padding:4vw;font:16px/1.5 system-ui}
header,section{border-top:1px solid #544639;padding:1.3rem 0}small,h2,button{color:#ddbb8b}
small{letter-spacing:.2em}h1,h2{font:normal clamp(2.4rem,4vw,4rem) Georgia,serif;margin:.55rem 0}
h2{font-size:1.65rem;margin:0 0 .8rem}p{color:#c1bab1;max-width:75ch}
.strip{display:grid;grid-template-columns:repeat(4,1fr);gap:1vw}
a{position:relative;display:block;overflow:hidden;color:white}img{display:block;width:100%}
.close img{transform:scale(2.15)}span{position:absolute;bottom:0;left:0;font:14px monospace;background:#110e10ce;padding:.35em .6em}
button{cursor:pointer;font:inherit;border:1px solid #9b815c;background:#201c19;padding:.45rem .9rem}
a:hover,a:focus,button:focus{outline:2px solid #ddbb8b}
.step .strip a{display:none}.step .strip a.current{display:block}
.step main{display:grid;grid-template-columns:repeat(3,1fr);gap:1vw}.step .strip{display:block}
@media(max-width:800px){.strip,.step main{grid-template-columns:repeat(2,1fr)}}
@media(max-width:480px){.step main{display:block}}
</style>
<header><small>ELDERMERE &nbsp; / &nbsp; ACCURSED MAGIC</small>
<h1>Spell impacts</h1>
<p>Four samples per school from the Unreal benchmark at @SIZE@. Captures are spaced at least 120 ms apart
in game time. These looping material studies show motion without the gameplay timing or damage effects.</p>
<p>Open any frame at full resolution. Use the arrow keys to compare all six schools at the same step.</p>
<button id="zoom">Enlarge center</button> <button id="all">All frames</button>
<button id="prev" aria-label="Previous frame">←</button> <button id="next" aria-label="Next frame">→</button>
<output aria-live="polite"></output></header>
<main>@ROWS@</main>
<script>
const body=document.body, get=id=>document.getElementById(id), label=document.querySelector('output');
let phase=-1;
function step(direction){
  phase=phase<0?(direction>0?0:3):(phase+direction+4)%4;
  body.classList.add('step');
  document.querySelectorAll('.strip a').forEach((a,i)=>a.classList.toggle('current',i%4===phase));
  label.value='Frame '+(phase+1)+' / 4';
}
get('zoom').onclick=()=>get('zoom').textContent=body.classList.toggle('close')?'Full framing':'Enlarge center';
get('all').onclick=()=>{phase=-1;body.classList.remove('step');label.value=''};
get('next').onclick=()=>step(1);get('prev').onclick=()=>step(-1);
document.addEventListener('keydown',e=>{
  if(e.key==='ArrowRight')step(1);
  if(e.key==='ArrowLeft')step(-1);
  if(e.key==='Escape')get('all').click();
});
</script></html>"""


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", nargs="?", type=Path, default=DEFAULT)
    args = parser.parse_args()
    output = args.folder / "index.html"
    output.write_text(gallery(args.folder), encoding="utf-8")
    print(f"Indexed 24 Unreal captures in {output}")
