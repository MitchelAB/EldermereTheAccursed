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
// Exposed ledges, damp silt and pooled twin ruts. Blend across the existing roads.
float bank=abs(p.x-(156.+13.*sin(.029*p.y)+4.*sin(.057*p.y)));
float ledge=smoothstep(.44,.87,stain*.57+abs(sin(p.z*.9))*.12+b*.48);
base=lerp(base,float3(.085,.073,.057)*wash,ledge*smoothstep(1.8,4.,d)*.68);
base=lerp(base,float3(.057,.051,.033)*(.65+.4*c),1.-smoothstep(5.9,9.+a*2.,bank));
float wheel=1.-smoothstep(.038,.14,abs(d-.72+.084*b));
float damp=smoothstep(.28,.75,wet);
base*=1.-.42*wheel*damp;
base=lerp(base,float3(.056,.065,.068),.57*wheel*smoothstep(.68,.8,wet));
float2 laid=float2(p.x+p.y*.1,p.y)*float2(3.8,4.7)+b*.15;
laid.x+=.5*fmod(floor(laid.y),2.);
float2 chip=abs(frac(laid)-.5);
float cobble=(1.-smoothstep(.32,.51,max(chip.x,chip.y)))*smoothstep(.32,.71,stain+.14*a);
base=lerp(base,float3(.149,.131,.105)*(.54+.5*a+.32*c),cobble*(1.-smoothstep(.85,1.93,d))*.76);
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
