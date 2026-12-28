"""Unreal Editor Python. Create only the exploration extension's materials."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import ValePaint as paint
paint.dest='/Game/Marches'
paint.lib.make_directory(paint.dest)
# Metres, same road curves as ValeMarch.cpp. Keep the authored central lanes.
roads="""
float blend=smoothstep(31.,56.,abs(p.x));
float lane=lerp(y,14.*sin(.029*p.x)+.086*p.x,blend);
float branch=lerp(-3+1.55*sin(.33*p.y),-13.+12.*sin(.039*p.y),smoothstep(24.,55.,abs(p.y)));
d=min(abs(p.y-lane)*lerp(rsqrt(1+dx*dx),.95,blend),abs(p.x-branch)*1.35);
d=min(d,abs(p.x+211.-14.*sin(.028*p.y))*1.29);
d=min(d,abs(p.x-304.+21.*sin(.025*p.y))*1.09);
d=min(d,abs(abs(p.y)-230.-18.*sin(.026*p.x)));
d=min(d,abs(length(p.xy-float2(-126.,103.))-102.)*1.45);
"""
track=paint.soil.replace('float wet=',roads+'float wet=').replace('return float4(base',"""
float stain=B.Value(q*.053+.09*b);
base*=lerp(float3(.67,.81,.71),float3(1.27,1.12,.85),stain);
base=lerp(base,float3(.09,.093,.08)*(.7+.6*a),smoothstep(473.,485.,max(abs(p.x),abs(p.y))));
return float4(base""")
paint.make("M_Moor",True,track)
paint.make("M_Flow",True,"""
float ripple=B.Value(q*float2(2,15)+.5*a);
float glint=smoothstep(.71,.96,ripple+.13*b);
return float4(lerp(float3(.023,.062,.069),float3(.25,.32,.31),glint*.65+.15*b),.19);
""")
paint.u.log('MARCH PAINT PASS')
