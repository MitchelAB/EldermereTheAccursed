"""Author the two axial flight views only. Run with the Unreal Python commandlet.

The cards are centered at the moving bolt and face the caster. User.HoldDiameter
should be square. The longitudinal study views and contact materials are separate.
"""
from pathlib import Path
import sys


# The wake is closer to the camera than the bolt. In projection its tendrils
# spread outwards with age, disappearing before the edge of the square sprite.
_AXIS = """
float2 p=Coords*2.-1.;
float r=length(p);
float2 dir=p/max(.001,r);
float t=Seconds;
float az=atan2(p.y,p.x+.00001);
float edge=1.-smoothstep(.65,.965,r);
"""

VOID = _AXIS + """
float2 advect=p*3.8+float2(.47*t,-.68*t);
float vapour=field.cloud(advect);
float stream=field.cloud(3.15*dir+float2(2.9*r-2.14*t,vapour));
float dist=r-.295+.165*(vapour-.5)+.046*(stream-.5);
float shell=exp(-63.*abs(dist));
float core=1.-smoothstep(-.01,.014,dist);
float heat=exp(-13.*abs(dist))*(.37+stream);
float wake=smoothstep(.0,.09,dist)*edge;
float strands=0.;
[unroll] for(int k=0;k<5;k++){
    float age=frac(t*.96+.382*k);
    float twist=1.256637*k+1.42*r-.64*t+.78*(vapour-.5);
    float2 ray=float2(cos(twist),sin(twist));
    float along=dot(p,ray);
    float across=dot(p,float2(-ray.y,ray.x));
    float knot=along-(.31+.52*age);
    float streak=exp(-abs(across)*103.-knot*knot*42.);
    strands+=streak*4.*age*(1.-age);
}
float haze=exp(-4.6*max(0.,dist))*smoothstep(.22,.69,stream+.17*vapour);
float3 rim=float3(1.14,.62,1.89)*shell*(.43+stream)+float3(.36,.122,.67)*heat;
float3 light=rim*smoothstep(-.036,.0,dist)+wake*
    (float3(.86,.46,1.49)*strands+float3(.13,.062,.26)*haze);
float coverage=core+shell+heat*.72+wake*(1.23*strands+.78*haze);
return float4(light,edge*saturate(coverage));
"""

BLOOD = _AXIS + """
// A lenticular spear section. Raised flutes catch a cold wet highlight,
// interrupted by sparse gold on the crest, with a dark wine-red underside.
float2 q=p*float2(1.27,.89);
float radius=length(q);
float fluid=field.cloud(q*5.1+float2(-1.6*t,.49*t));
float phase=az+.46*t+.58*fluid;
float flute=cos(3.*phase);
float boundary=.327+.032*flute+.085*(fluid-.5);
float d=radius-boundary;
float body=1.-smoothstep(-.009,.01,d);
float thickness=sqrt(saturate(1.-radius*radius/(boundary*boundary)));
float facing=saturate(.58*thickness-.51*dir.x-.62*dir.y);
float bevel=exp(-92.*abs(d+.024))*(.21+facing);
float ridge=exp(-24.*abs(sin(3.*phase)))*smoothstep(.02,.085,radius)*body;
float wet=exp(-79.*abs(d+.083+.033*flute))*facing*facing;
float gold=(ridge*.71+bevel)*smoothstep(.49,.75,fluid);
float3 col=float3(.105,.001,.005)+float3(.52,.007,.018)*
    (.63*facing+.42*fluid+bevel+ridge)+float3(.93,.22,.17)*wet+float3(1.01,.64,.19)*gold;
float drops=0.;
[unroll] for(int k=0;k<6;k++){
    float age=frac(1.35*t+.618034*k);
    float angle=1.047198*k+.19*sin(t*1.46+k);
    float2 ray=float2(cos(angle),sin(angle));
    float along=dot(q,ray)-(.32+.43*age);
    float across=dot(q,float2(-ray.y,ray.x))+.037*age*age;
    float width=.041-.024*age;
    float bead=exp(-along*along*172.-across*across/(width*width));
    drops+=bead*4.*age*(1.-age);
}
float wake=exp(-9.*abs(d))*smoothstep(.32,.7,fluid);
float3 spray=float3(.54,.009,.017)*(.42+drops)+float3(.48,.12,.086)*drops*drops;
return float4(lerp(spray,col,body),edge*saturate(body+.31*wake+drops));
"""

PROFILES = {"VoidFlight": VOID, "BloodFlight": BLOOD}


def main():
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from BuildSchoolEffects import write_effects

    write_effects(PROFILES)


if __name__ == "__main__":
    main()
