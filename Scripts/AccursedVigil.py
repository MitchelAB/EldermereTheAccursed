"""Original spell studies for the Vigil materials. Append each body to AuthorVoidStudy.NOISE.

UVs face right, with V increasing downwards. Seconds is continuous world time.
The emitter controls duration. Outputs are straight RGB radiance and coverage.
"""

_UV = """
float2 p=Coords*2.-1.;
float edgeFade=smoothstep(0.,.14,1.-max(abs(p.x),abs(p.y)));
float t=Seconds;
"""

SHAPES = {
    # A wet raised ridge flows towards a needle point. The gold only catches on one bevel.
    "Blood": _UV + """
float2 flow=float2(4.7*p.x-3.8*t,10.*p.y+.35*t);
float liquid=field.cloud(flow);
float vein=field.cloud(flow*float2(.68,2.6)+liquid);
float tip=saturate((.91-p.x)*1.52);
float neck=smoothstep(-.62,.28,p.x);
float halfWidth=(.046+.139*neck)*tip;
float ripple=(liquid-.5)*(.15-.12*neck)*tip;
float y=p.y+ripple+.032*sin(p.x*6.-t*3.)*tip;
float d=abs(y)-halfWidth*(.75+.49*vein);
float stem=smoothstep(-.86,-.28,p.x+.26*(liquid-.5))*(1.-smoothstep(.89,.93,p.x));
float body=stem*(1.-smoothstep(-.008,.011,d));
float rim=exp(-79.*abs(d))*stem;
float wet=exp(-56.*abs(y+halfWidth*(.39+.47*vein)))*stem;
float gold=wet*smoothstep(.29,.66,liquid)*smoothstep(.025,.11,halfWidth);
float tail=0.;
[unroll] for(int k=0;k<3;k++){
    float v=(p.x+1.)*4.6-t*3.1+k*3.71;
    float h=y+(.09+.21*field.n(float2(v*.47,k+3.)))*(k==1?-1.:1.);
    float drop=length(float2(.113*(frac(v)-.5),h));
    tail+=exp(-1500.*drop*drop)*smoothstep(.38,.83,field.hash(float2(floor(v),k+1.)));
}
tail*=1.-smoothstep(-.66,.04,p.x);
float3 col=float3(.09,.001,.006)+float3(.84,.009,.022)*(.66*vein+rim+tail)
          +float3(.74,.068,.055)*wet+float3(1.45,.83,.26)*gold;
return float4(col,edgeFade*saturate(body+tail+rim*.54+wet*.4));
""",
    # Oblique thorax. Each costal arch passes behind the spine and turns into
    # the foreground at the flank. The last three pairs break away below the sternum.
    "Necromancy": _UV + """
float2 adv=p*float2(5.2,2.8)+float2(.14*t,.84*t);
float ash=field.cloud(adv);
float smoke=field.cloud(adv*1.83+ash*2.1);
float2 q=p+float2(.028*p.y+.017*sin(t*.88),.018*sin(t*1.48));
q.x*=1.+.019*sin(t*1.87);
float grain=field.n(q*float2(61.,94.));
float patina=field.cloud(q*float2(14.,21.));
q+=float2(.017*(patina-.5),.009*(grain-.5));
float spineX=-.137+.051*q.y*q.y;
float sternX=.193+.042*q.y;
float sx=q.x-spineX;
float joint=abs(frac((q.y+.77)*11.7)-.5);
float vertebra=length(float2(sx*14.5,joint*2.2));
float back=(1.-smoothstep(.72,1.,vertebra))*(1.-smoothstep(.67,.84,abs(q.y)));
float behind=back*(.45+.55*smoothstep(-.05,.014,sx));
float front=0.;
float ivory=0.;
[unroll] for(int i=0;i<9;i++){
    float v=i*.125;
    float width=.31+.39*sin(v*2.28);
    float y0=-.603+1.037*v;
    float u=q.x/width;
    float flank=sqrt(saturate(1.-u*u));
    float arc=q.y-y0-.043*u;
    float rearDist=abs(arc+.133*flank);
    float wrap=1.-smoothstep(width-.012,width+.008,abs(q.x));
    float rear=wrap*(1.-smoothstep(.009,.028,rearDist));
    behind=max(behind,rear*(.27+.32*flank));
    float toBreast=abs(q.x-sternX);
    float join=1.-smoothstep(.0,.19+.1*v,toBreast);
    float openEnd=smoothstep(.58,1.,v);
    float cartilage=join*(.052+.115*v);
    float cutaway=smoothstep(.0,.075,toBreast-.27*openEnd);
    float dist=arc-(.087+.097*v)*flank+cartilage;
    float thickness=(.015+.014*flank)*(.88+.27*patina)*(1.-.32*join);
    float ridge=dist/max(.009,thickness);
    float coat=wrap*(1.-smoothstep(.67,1.19,abs(ridge)));
    coat*=lerp(1.,cutaway,step(.65,v));
    float key=saturate(.65-.63*ridge-.29*u);
    float sheen=.51*exp(-8.*(ridge+.39)*(ridge+.39));
    float shade=(.15+.68*key+sheen)*(.53+.47*flank)*(1.-.49*join);
    front=max(front,coat);
    ivory=max(ivory,shade*coat);
}
// The manubrium broadens beneath the collar, narrowing to a xiphoid point.
float h=saturate((q.y+.602)/.793);
float sternWidth=(.039+.039*exp(-92.*(h-.085)*(h-.085)))*(1.-smoothstep(.76,1.,h));
float stern=(1.-smoothstep(sternWidth,sternWidth+.012,abs(q.x-sternX)))
           *smoothstep(-.632,-.578,q.y)*(1.-smoothstep(.16,.201,q.y));
ivory=lerp(ivory,.48+.24*saturate(.52-10.*(q.x-sternX)),stern);
front=max(front,stern);
float cage=1.-smoothstep(.56,.88,length(float2(q.x,q.y*.95)));
float worn=.39+.57*patina+.18*grain;
float flecks=smoothstep(.83,.98,field.n(adv*float2(9.,5.1)))*smoothstep(.49,.74,smoke);
float veil=smoothstep(.28,.72,smoke)*smoothstep(.19,.61,ash);
float wisp=exp(-17.*abs(ash+.31*smoke-.77))*veil;
float3 bone=float3(.262,.229,.181)*worn;
float3 col=float3(.009,.006,.007)+bone*behind*.34+float3(.136,.004,.012)*wisp;
col=lerp(col,bone*(.085+ivory),front)+float3(.24,.183,.135)*flecks;
float coverage=saturate(.41*cage+behind+.97*front+.56*veil+.45*wisp+flecks);
return float4(col,coverage*edgeFade*(1.-smoothstep(.67,.94,abs(q.y))));
""",
    # A broad, light-absorbing whip with a hooked tip and a fraying crimson underside.
    "Shadow": _UV + """
float u=saturate(.5+.53*p.x);
float bend=sin(u*6.9-t*3.7)*(.36-.22*u)+.13*sin(10.*u-1.9*t);
float2 q=float2(p.x,p.y-bend);
float2 wind=q*float2(5.,3.6)+float2(-2.6*t,.48*t);
float soot=field.cloud(wind);
float fray=field.cloud(wind*2.25+soot*2.);
float w=.29*pow(1.-u,.73);
float y=q.y+.33*w*(soot-.5);
float d=abs(y)-w*(.59+.67*fray);
float blade=1.-smoothstep(-.017,.014,d);
float torn=exp(-7.4*max(d,0.))*smoothstep(.23,.69,fray)*saturate(1.4-u);
float hem=exp(-91.*abs(d))*smoothstep(.29,.63,soot)*smoothstep(-.03,.08,y);
float silk=0.;
[unroll] for(int j=0;j<3;j++){
    float v=field.n(float2(q.x*4.-t*2.,j*3.3+t*.23));
    float thread=y+(j==1?-1.:1.)*w*(.77+1.58*v);
    silk+=exp(-62.*abs(thread))*smoothstep(.19,.72,fray);
}
float3 col=float3(.006,.004,.009)+float3(.064,.046,.068)*(torn+.66*silk)
          +float3(.68,.028,.046)*(hem+.19*silk);
return float4(col,edgeFade*saturate(blade+.76*torn+silk+hem)*(1.-smoothstep(.92,.98,p.x)));
""",
    # Offset polar streams coil inward. Their gaps keep the pulled object visible.
    "Gravity": _UV + """
float2 q=float2(p.x+.19*p.y,p.y*1.13);
float r=length(q);
float2 dir=q/max(r,.001);
float stone=field.cloud(dir*3.7+float2(r*4.+t*2.,-.38*t));
float inward=field.cloud(dir*7.+float2(6.4*r+2.9*t,stone));
float lens=r+.105*(stone-.5);
float theta=atan2(q.y,q.x+.00001)+lens*3.1+t*1.41;
float stream=0.;
float glint=0.;
[unroll] for(int j=0;j<3;j++){
    float a=theta+j*2.094395;
    float orbit=.45+.24*sin(a);
    float dist=abs(lens-orbit);
    float arc=smoothstep(-.4,.75,cos(a)+.44*(inward-.5));
    stream+=exp(-dist*24.)*arc;
    glint+=exp(-dist*121.)*arc*smoothstep(.28,.7,stone);
}
float rim=exp(-52.*abs(lens-.26))*.47;
float haze=exp(-6.*abs(lens-.49))*smoothstep(.21,.71,inward);
float3 col=float3(.24,.092,.45)*stream+float3(1.09,.79,1.55)*glint
          +float3(.39,.23,.77)*rim+float3(.065,.044,.11)*haze;
return float4(col,edgeFade*saturate(stream+glint+rim+.62*haze)*smoothstep(.1,.25,r));
""",
    # Pearl-white, split into two drifting spiritual veils around a luminous seed.
    "Soul": _UV + """
float2 q=p-float2(.46,0.);
float wake=saturate(-q.x*.77);
float n=field.cloud(p*float2(3.7,5.1)+float2(-t*2.,.46*t));
q.y+=.47*(n-.5)*wake;
float seed=length(float2(q.x*1.3,q.y));
float heart=exp(-14.*seed);
float veil=0.;
float thread=0.;
[unroll] for(int k=0;k<4;k++){
    float phase=1.57*k+q.x*5.8+t*2.;
    float y=q.y+(.033+wake*.43)*sin(phase)+.1*(n-.5);
    float d=abs(y);
    float strength=(.58+.41*cos(phase))*(1.-smoothstep(-.05,.19,q.x));
    veil+=strength*exp(-12.*d);
    thread+=strength*exp(-87.*d);
}
float aura=exp(-4.3*seed)*n;
float tail=1.-smoothstep(.41,1.,wake);
float3 col=float3(1.81,1.86,1.79)*heart+float3(1.09,1.19,1.21)*thread
          +float3(.38,.47,.54)*veil+float3(.69,.65,.62)*aura;
return float4(col,edgeFade*saturate(2.*heart+(thread+veil*.69)*tail+aura));
""",
}

_RADIAL = _UV + """
float r=length(p);
float2 dir=p/max(.001,r);
float a=atan2(p.y,p.x+.00001);
float fog=field.cloud(p*4.7+float2(-.31*t,1.65*t));
float streak=field.cloud(dir*5.4+float2(r*2.3-t*2.8,fog));
float fade=1.-smoothstep(.49,.95,r);
"""

IMPACTS = {
    # Swept liquid crown, with returning drops. No fragment gameplay.
    "Blood": _RADIAL + """
float spray=0.;
[unroll] for(int i=0;i<7;i++){
    float age=frac(t*1.58+i*.381);
    float dx=(i-3.)*.29;
    float2 jet=float2(dx*(.57+.22*sin(i*7.)),.91*abs(dx)-1.19);
    float2 pos=jet*(.21+age)+float2(.09*age,.94*age*age);
    float2 tangent=normalize(jet+float2(.09,1.88*age)+float2(.001,.001));
    float2 delta=p-pos;
    float2 drop=float2(dot(delta,tangent)*.38,dot(delta,float2(-tangent.y,tangent.x)));
    spray+=exp(-960.*dot(drop,drop))*smoothstep(.0,.14,age)*(1.-smoothstep(.61,1.,age));
}
float d=length(p*float2(.89,1.31))-.24-.91*max(streak-.4,0.)+.17*(fog-.5);
float lip=exp(-64.*abs(d));
float beads=smoothstep(.67,.85,field.n(p*15.+float2(.0,-2.*t)))*smoothstep(.49,.7,streak);
float3 col=float3(.28,.003,.012)*fog+float3(.88,.021,.033)*(lip+beads+.59*spray)
          +float3(.93,.58,.23)*lip*smoothstep(.56,.81,fog);
return float4(col,saturate(edgeFade*spray+fade*(lip+beads+1.-smoothstep(-.01,.02,d))));
""",
    "Necromancy": _RADIAL + """
// Low elliptical seal under the servant and broken bone-ivory cinders lifting from it.
float2 base=float2(p.x*.83,(p.y-.24)*1.83);
float ring=length(base)+.051*(fog-.5);
float bearing=atan2(base.y,base.x+.00001);
float seal=exp(-89.*abs(ring-.51))+exp(-76.*abs(ring-.61))*.54;
float marks=exp(-31.*abs(ring-.57))*smoothstep(.46,.91,cos(19.*bearing+1.4*t));
float ash=smoothstep(.42,.75,fog)*smoothstep(.32,.65,streak);
float embers=field.n(float2(26.*p.x+fog*1.9,12.*p.y+t*16.));
float flake=smoothstep(.76,.97,embers)*(1.-smoothstep(-.35,.34,p.y))*fade;
float3 col=float3(.33,.011,.023)*(seal+ash)+float3(.59,.48,.36)*(marks+.36*seal*streak+flake);
return float4(col,edgeFade*saturate(seal+marks+flake+fade*(ash+.36*fog)));
""",
    "Shadow": _RADIAL + """
// A diagonal furrow with one exposed red edge and smoke peeling off the cut.
float along=.83*p.x-.56*p.y;
float cut=.56*p.x+.83*p.y+.16*(fog-.5)+.21*along*along;
float depth=saturate(1.-along*along);
float width=.11*depth*(.35+streak);
float scar=exp(-66.*abs(cut+width))*smoothstep(.22,.59,streak);
float wound=1.-smoothstep(width,width+.024,abs(cut));
float curl=exp(-21.*abs(cut+.19+.33*(fog-.5)))*smoothstep(.26,.68,streak);
float smoke=smoothstep(.17,.68,fog+.26*streak)*exp(-2.9*abs(cut));
float3 col=float3(.006,.004,.009)+float3(.066,.047,.069)*(smoke+curl)*(1.-wound)+float3(.64,.018,.035)*scar;
return float4(col,fade*saturate(wound+scar+smoke*1.26+curl));
""",
    "Gravity": _RADIAL + """
float orbit=r+.11*(fog-.5)+.06*sin(a*3.+2.1*t);
// Inward-running waves with an open central window on the physical target.
float phase=frac(1.86*orbit+1.48*t);
float wave=exp(-17.*abs(phase-.52))*smoothstep(.21,.67,streak);
float fins=pow(saturate(cos(a*7.+r*9.+t*4.)),8.)*smoothstep(.23,.56,fog);
float fold=exp(-52.*abs(orbit-.46))*smoothstep(.17,.64,streak);
float rays=smoothstep(.5,.74,streak)*exp(-5.*abs(r-.41));
fold+=wave*.73+fins*.37;
float3 col=float3(.72,.41,1.26)*fold+float3(.27,.12,.52)*rays;
return float4(col,fade*saturate(fold+rays+.24*fog)*smoothstep(.1,.31,r));
""",
    "Soul": _RADIAL + """
float rays=smoothstep(.46,.75,streak)*exp(-r*3.1);
// Thin pearl veils uncoil in opposing directions and rise from the point of contact.
float lift=saturate(-p.y);
float braid=.29*lift*sin(6.1*lift-t*4.6);
float veil=exp(-31.*abs(abs(p.x+.08*(fog-.5))-abs(braid)))*smoothstep(.0,.28,lift);
float wing=exp(-32.*abs(p.y+.44*abs(p.x)+.19*(fog-.5)))*smoothstep(.17,.73,streak);
float plume=exp(-12.*abs(p.x+.19*(fog-.5)))*smoothstep(.15,.62,fog);
plume+=.85*veil+.53*wing;
float glint=exp(-17.*r);
float3 col=float3(.61,.75,.86)*(rays+plume)+float3(1.74,1.71,1.62)*(glint+.67*rays);
return float4(col,fade*saturate(glint+rays+plume+.36*fog));
""",
}
