"""Isolated conventional school studies for AuthorVoidStudy.shader.

Square camera-facing cards. All motion is local to the material, including
the false reflections in Illusion. These samples grant no spells.
"""

_CARD = """
float2 p=float2(2.*Coords.x-1.,1.-2.*Coords.y);
float t=Seconds;
float edgeFade=1.-smoothstep(.77,.99,max(abs(p.x),abs(p.y)));
"""

SHAPES = {
    "Infernal": _CARD + """
// Rising, sheared tongues with a darker column of soot behind them.
float2 wind=float2(p.x+.11*sin(4.*p.y-2.*t),p.y-1.15*t);
float billow=field.cloud(wind*float2(3.6,2.3));
float detail=field.cloud(wind*float2(10.,4.)+billow*2.);
float h=saturate((p.y+.59)*.71);
float x=p.x+.36*(billow-.5)+.12*(detail-.5);
float fuel=.38-.34*h-abs(x)+.59*(billow-.49)+.28*(detail-.5);
float base=smoothstep(-.68,-.34,p.y+.19*detail-.6*abs(x));
float fire=base*smoothstep(-.11,.13,fuel);
float smoke=smoothstep(.29,.67,detail)*exp(-4.*abs(x))*smoothstep(-.14,.49,p.y);
float spark=0.;
[unroll] for(int i=0;i<11;i++){
    float id=field.hash(float2(i,8.));
    float u=frac(id+t*(.45+.28*id));
    float2 q=p-float2(1.13*(id-.5)+.1*sin(7.*u+i),1.25*u-.36);
    spark+=exp(-length(q*float2(97.,38.)))*sin(3.14159*u);
}
float3 ember=lerp(float3(.43,.049,.007),float3(1.64,.72,.18),smoothstep(.02,.42,fuel)*base);
float3 rgb=lerp(float3(.043,.032,.026),ember,saturate(2.1*fire+spark))+float3(1.,.36,.08)*spark;
return float4(rgb,edgeFade*saturate(.84*fire+.35*smoke+spark));
""",
    "Arcane": _CARD + """
// Silver compass cuts orbit a faceted central seal.
float a=.21*t;
float2 q=float2(dot(p,float2(cos(a),sin(a))),dot(p,float2(-sin(a),cos(a))));
float r=length(q);
float s=field.cloud(q*5.+float2(.2*t,-.35*t));
float2 v=abs(q);
v=float2(max(v.x,v.y),min(v.x,v.y));
float track=abs(r-.59);
float cut=abs(v.x+v.y-.56);
float nib=abs(v.x-.67)+1.7*v.y;
float glyph=min(abs(nib-.121),min(cut,abs(v.x-.394)));
float filigree=exp(-91.*glyph)+exp(-115.*track)*smoothstep(.032,.09,v.y);
float focus=.28*exp(-10.*r)*s+.87*exp(-72.*abs(v.x+.54*v.y-.135));
float shine=saturate(.5+.3*sin(13.*r-t)+.95*(s-.49));
float3 rgb=lerp(float3(.089,.23,.49),float3(.82,1.08,1.37),saturate(focus+.52*filigree+.39*shine));
float veil=.44*exp(-4.6*r)*s;
return float4(rgb*float3(.25,.33,.42),edgeFade*saturate(veil+focus+filigree*(.38+.58*shine)));
""",
    "Lightning": _CARD + """
// A continuously drifting discharge. No brightness steps or frame reseeding.
float y=p.y+.064*(field.n(p*7.+float2(.2*t,0.))-.5);
float shift=.28*t;
float mainX=.19*y+.42*(field.n(float2(5.*y,shift))-.5)
           +.17*(field.n(float2(16.*y,1.7*shift))-.5)
           +.06*(field.n(float2(52.*y,2.4*shift))-.5);
float d=abs(p.x-mainX);
float arc=exp(-84.*d);
float corona=exp(-13.*d);
[unroll] for(int i=0;i<5;i++){
    float seed=field.hash(float2(i,7.));
    float h=.71-.265*i+.16*(seed-.5);
    float side=(i%2==0)?1.:-1.;
    float u=h-y;
    float origin=.19*h+.42*(field.n(float2(5.*h,shift))-.5)
                +.17*(field.n(float2(16.*h,1.7*shift))-.5)
                +.06*(field.n(float2(52.*h,2.4*shift))-.5);
    float wander=.33*(field.n(float2(6.*y,shift+i))-.5)+.11*(field.n(float2(26.*y,shift-i))-.5);
    float path=side*u*(.47+1.24*seed)+smoothstep(0.,.12,u)*wander;
    float fork=abs(p.x-origin-path);
    float fall=step(0.,u)*(1.-smoothstep(.065,.74-.32*seed,u));
    arc+=.69*exp(-114.*fork)*fall;
    corona+=.51*exp(-24.*fork)*fall;
}
float3 rgb=lerp(float3(.13,.34,.72),float3(1.18,1.36,1.58),saturate(1.85*arc));
return float4(.64*rgb,edgeFade*saturate(.96*arc+.24*corona));
""",
    "Illusion": _CARD + """
// Displaced reflections fold independently like layers of uneven glass.
float2 adv=p*float2(3.,1.68)+float2(.16*t,-.29*t);
float warp=field.cloud(adv)-.5;
float silk=field.cloud(adv*2.7+warp);
float trace=0.;
float mist=0.;
[unroll] for(int i=-1;i<=1;i++){
    float2 q=p;
    q.x+=i*(.24+.075*sin(t+4.*q.y))+.46*warp;
    q.y+=.075*sin(3.*p.x+.74*t+2.*i);
    float d=length(q*float2(1.73,.82))-.53+.096*(silk-.5);
    float glint=.42+.36*sin(t+q.y*6.+i*3.)+.21*silk;
    trace+=exp(-68.*abs(d))*glint;
    mist+=exp(-8.*abs(d))*silk;
}
float3 rgb=lerp(float3(.19,.105,.335),float3(.82,.74,1.05),saturate(trace+.26*silk));
return float4(rgb,edgeFade*saturate(.52*trace+.26*mist));
""",
    "Healing": _CARD + """
// Threads of warm light gather into a single bright stitch and drift upward.
float soft=field.cloud(p*float2(4.,2.)-float2(0.,.62*t));
float thread=0.;
[unroll] for(int i=0;i<5;i++){
    float phase=i*1.25664+3.7*p.y-1.09*t;
    float x=(.054+.43*abs(p.y))*sin(phase)+.15*(soft-.5);
    thread+=exp(-58.*abs(p.x-x))*(.5+.38*cos(phase));
}
float pollen=0.;
[unroll] for(int j=0;j<20;j++){
    float id=field.hash(float2(j,4.7));
    float u=frac(t*(.12+.09*id)+j*.618);
    float2 q=p-float2((id-.5)*1.17+.083*sin(t+j),1.72*u-.86);
    pollen+=exp(-length(q*float2(81.,55.)))*sin(3.14159*u);
}
float balm=exp(-length(p*float2(4.6,2.4)))*(.49+soft);
float pool=thread*(1.-smoothstep(.22,.89,abs(p.y)));
float3 rgb=lerp(float3(.59,.31,.082),float3(1.35,1.13,.72),saturate(pool+balm+pollen));
return float4(rgb*float3(.34,.27,.19),edgeFade*saturate(.26*balm+.52*pool+pollen));
""",
    "Protective": _CARD + """
// Pointed vault with a transparent centre and inlaid lozenges on the ribs.
float2 q=float2(abs(p.x),p.y);
float radius=length(float2(q.x+.39,q.y*.9));
float d=max(radius-.86,q.x-.432);
float water=field.cloud(p*3.9-float2(.12*t,.47*t));
float gleam=.5+.5*cos(5.6*p.y-1.6*t+3.*water);
float rib=exp(-98.*abs(d))+ .64*exp(-115.*abs(d+.136));
float2 inlay=float2(d+.068,frac(q.y*4.+.5)-.5);
float rune=exp(-132.*abs(abs(inlay.x)+.156*abs(inlay.y)-.051));
rune*=1.-smoothstep(.54,.76,abs(q.y));
float silver=saturate((rib+rune)*(.39+.58*gleam)+.28*water);
float glass=(1.-smoothstep(-.02,.032,d))*(.063+.18*water+.12*gleam);
float3 rgb=lerp(float3(.078,.196,.28),float3(.77,1.,1.16),silver);
return float4(rgb,edgeFade*saturate(glass+silver*.69*(rib+rune)));
""",
    "Nature": _CARD + """
// Three intertwined canes. Branches and thorns inherit the parent sway.
struct Briar {
    float axis(float y, float k, float time) {
        return .14*sin(5.3*y+.37)+.043*sin(13.*y+2.*k)
             +k*(.28+.14*sin(7.*y+k)+.065*sin(11.*y))
             +.032*(1.+y)*sin(1.4*time+3.*y+k);
    }
};
Briar vine;
float grain=field.cloud(p*float2(36.,16.));
float2 q=p+float2(.049,.027)*(grain-.5);
float stem=0.;
float shine=0.;
[unroll] for(int j=-1;j<=1;j++){
    float tip=.89-.34*abs(j)+.17*j;
    float x=q.x-vine.axis(q.y,j,t);
    float fibre=field.n(float2(67.*x+sin(24.*q.y),11.*q.y));
    float width=(.012+.049*saturate(tip-q.y))*(1.-.38*abs(j))*(.46+grain+.35*fibre);
    float wood=smoothstep(-.007,.007,width-abs(x))*smoothstep(0.,.09,tip-q.y);
    stem=max(stem,wood);
    shine=max(shine,wood*(.34+.66*fibre)*saturate(.53-.65*x/width));
}
float leaf=0.;
float tint=0.;
[unroll] for(int i=0;i<18;i++){
    int cane=(i%3)-1;
    float seed=field.hash(float2(i,6.4));
    float y=-.81+(.28-.059*abs(cane)+.027*cane)*(i/3)+.16*seed;
    float side=(i%2==0)?1.:-1.;
    float x=side*(q.x-vine.axis(y,cane,t));
    float u=saturate(x/(.134+.22*seed));
    float v=q.y-y-u*(.024+.17*seed)+u*(1.-u)*(.31-.14*seed);
    float thorn=smoothstep(-.006,.006,.06*(1.-u)*(1.-u)-abs(v))*step(0.,x)*step(u,.999);
    stem=max(stem,thorn);
    shine=max(shine,thorn*saturate(.48+8.*v+.43*u));
    if(i%4==1){
        float along=saturate((x-.03)/(.15+.18*seed));
        float across=q.y-y-along*(.28-.33*seed+.033*sin(t+i))-.075*sin(3.14159*along);
        float blade=smoothstep(.0,.009,(.028+.057*seed)*sin(3.14159*along)*(.39+grain)-abs(across));
        leaf=max(leaf,blade);
        tint=max(tint,blade*saturate(.25+.41*grain+.2*sign(across)+.32*exp(-180.*abs(across))));
    }
}
float3 bark=lerp(float3(.004,.002,.001),float3(.129,.078,.034),shine*grain);
float3 green=lerp(float3(.004,.012,.003),float3(.074,.121,.024),tint*grain);
return float4(lerp(bark,green,leaf),edgeFade*max(stem,leaf));
""",
}
