"""Index the Unreal captures locally, leaving pixels unchanged. Run from project root."""
from pathlib import Path
import re
import struct
from AccursedVigil import SHAPES as accursed
from ConventionalVigil import SHAPES as conventional

folder = Path(__file__).resolve().parents[1] / "Saved" / "Artifacts"
schools = ["Void", *accursed]
sections = {
    "Accursed magic": [(s, "Study_" + s) for s in schools],
    "Conventional magic": [(s, "Study_" + s) for s in conventional],
    "Contact studies": [(s, "Study_" + s + "Impact") for s in schools],
    "Dungeon casts": [(spell + " / " + entity, entity + "_" + spell)
                      for entity, spells in [("UnboundVoid", ["VoidBolt","GravitationalPull","SoulStrike"]),
                                             ("WitheredKing", ["ShadowLash","RaiseTheDead","SoulStrike"]),
                                             ("CrimsonSovereign", ["BloodLance","SoulStrike"])]
                      for spell in spells]
}
page = """<!doctype html><html lang="en"><meta charset="utf-8"><title>Eldermere · Magic studies</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
*{box-sizing:border-box}body{background:#100f11;color:#e9ddcc;margin:4vw;font:16px/1.55 system-ui}
header{border-top:1px solid #96734d;padding-top:1.4em}small{letter-spacing:.26em;color:#d4ad7a}
h1,h2,figcaption{font:normal clamp(30px,4vw,55px) Georgia,serif;margin:.4em 0}h2{font-size:28px;color:#dbb780;margin:2em 0 .8em}
main{display:grid;gap:1.4em;grid-template-columns:repeat(auto-fit,minmax(min(100%,410px),1fr))}
figure{margin:0}img{display:block;width:100%;aspect-ratio:16/9;object-fit:cover}a{color:inherit;text-decoration:none}
a:hover img,a:focus img{outline:1px solid #dbb780}figcaption{font-size:20px}p{color:#c0b7ae;max-width:72ch}
</style><header><small>ELDERMERE &nbsp; / &nbsp; THE ACCURSED</small><h1>Magic studies</h1>
<p>First-person Unreal captures at 1920 × 1080. Open any frame at full size.
The first three groups show isolated visual samples. Dungeon casts show playable introductory spells.
Conventional magic is reserved for NPCs.</p></header>"""
for title, items in sections.items():
    page += f"<h2>{title}</h2><main>"
    for label, filename in items:
        with (folder / (filename + ".png")).open("rb") as source:
            header = source.read(24)
        if header[1:4] != b"PNG" or struct.unpack(">II",header[16:24]) != (1920,1080):
            raise ValueError(filename)
        label = re.sub(r"(?<=[a-z])(?=[A-Z])"," ",label).replace("Raise The Dead","Raise the Dead")
        page += f'<a href="{filename}.png"><figure><img loading="lazy" alt="{label}" src="{filename}.png"><figcaption>{label}</figcaption></figure></a>'
    page += "</main>"
(folder/"MagicStudies.html").write_text(page+"</html>",encoding="utf8")
print("Validated",sum(map(len,sections.values())),"screenshots")
