"""Check generated HLSL on the CPU with the local Windows SDK. No graphics context."""
import json
from pathlib import Path
import subprocess
import sys

project = Path(__file__).resolve().parents[1]
dxc = Path(sys.argv[1])
script = project / 'Scripts' / 'ValePaint.py'
target = project / 'Saved' / 'ShaderCheck'
target.mkdir(exist_ok=True, parents=True)
layout = json.loads((project / 'Assets' / 'Valemere' / 'Layout.json').read_text())
# Only evaluate the string construction section of the local material authoring script.
code = script.read_text()
program = code[code.index('def linear('):code.index('def make(')]
scope = {'data': layout}
exec(compile(program, str(script), 'exec'), scope)
for part in ('surface', 'soil'):
    text = scope['noise'] + scope[part]
    assert 'VERGES' not in text and 'PALETTE' not in text
    src = target / (part + '.hlsl')
    src.write_text('float4 main(float3 Place:TEXCOORD0,float2 Flag:TEXCOORD1,float2 BrushUV:TEXCOORD2):SV_Target {\n' + text + '\n}\n')
    subprocess.run([str(dxc), '-T', 'ps_6_6', '-E', 'main', '-Fo', str(src.with_suffix('.dxil')), str(src)], check=True)
    print('PASS', part, 'offline DXC ps_6_6')
