"""Build animated water, articulated servant finishes and two forward spell profiles."""
import sys
from pathlib import Path
import unreal
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST,LIB,GRAPH,node,load,arcane,channels,shader
import CreateVisualBenchmark as bench
from BuildFlightEffects import _AXIS
from BuildSchoolEffects import write_effects
import ImportHighlandServant as servant

PROP=unreal.MaterialProperty

def water():
    mat=load(DEST+"/M_HighlandTarn")
    GRAPH.delete_all_material_expressions(mat)
    pos=node(mat,unreal.MaterialExpressionWorldPosition,-800,0)
    clock=node(mat,unreal.MaterialExpressionTime,-800,180)
    # Moving slopes alter both the reflected scene and directional light response.
    normal=shader(mat,{"PosWS":pos,"Seconds":clock},"""
        float2 p=PosWS.xy*.01;
        float2 flow=float2(.29,.08);
        float2 q=p-flow*Seconds;
        float bend=field.n(q*.35);
        float a=dot(q,float2(2.7,1.12))+bend*2.4;
        float b=dot(p,float2(-1.9,5.3))-.82*Seconds+.48*sin(a);
        float c=dot(q,float2(13.4,5.1))+.9*sin(b)+1.4*bend;
        float d=dot(p,float2(-8.,22.)) - Seconds*2.7+1.37*sin(a);
        float fine=1.-smoothstep(.75,3.,max(fwidth(c),fwidth(d)));
        float2 slopes=float2(.036,.015)*cos(a)+float2(-.016,.034)*cos(b)
            +fine*(float2(.028,.011)*cos(c)+float2(-.009,.019)*cos(d));
        return float4(normalize(float3(-slopes,1.)),.13+.085*bend+.018*sin(a));
    """)
    mat.set_editor_property("tangent_space_normal",False)
    channels(mat,normal,"rgb",PROP.MP_NORMAL)
    channels(mat,normal,"a",PROP.MP_ROUGHNESS)
    bench.output(bench.vector(mat,(.009,.031,.034),-310),PROP.MP_BASE_COLOR)
    bench.output(bench.scalar(mat,.39,420),PROP.MP_SPECULAR)
    arcane.save(mat)

def worn():
    surfaces={
        "GraveIron":((.095,.109,.12),.63,.67),
        "GraveBrass":((.22,.12,.043),.58,.71),
        "GraveSash":((.077,.012,.011),.93,0.),
        "GraveCloth":((.026,.027,.03),.95,0.),
        "GraveLeather":((.056,.028,.014),.81,0.),
        "GraveBone":((.29,.213,.128),.82,0.),
        "GraveShadow":((.004,.003,.003),.94,0.)}
    old=bench.FOLDER
    bench.FOLDER=servant.DEST
    try:
        mats={}
        for key,(color,rough,metal) in surfaces.items():
            m=bench.material("M_Worn"+key)
            GRAPH.delete_all_material_expressions(m)
            m.set_editor_property("two_sided",key in ("GraveCloth","GraveSash"))
            local=node(m,unreal.MaterialExpressionLocalPosition,-680,0)
            effect=shader(m,{"LocalP":local},"""
                float2 p=LocalP.xy+LocalP.z*float2(.39,.76);
                float dirt=field.cloud(p*.17);
                float grit=field.n(p*3.8);
                float wear=field.n(p*float2(1.9,.14)+.47*dirt);
                float ridge=smoothstep(.62,.82,wear)*smoothstep(.35,.75,grit);
                float3 rgb=float3%s*(.38+.79*dirt+.34*grit+.45*ridge);
                float age=smoothstep(.47,.73,dirt)*smoothstep(.37,.66,wear);
                rgb*=lerp(float3(1,1,1),float3(.92,.68,.51),age);
                return float4(rgb,clamp(%f+.14*(grit-.5)-.11*ridge,.36,.99));
            """ % (str(color),rough))
            channels(m,effect,"rgb",PROP.MP_BASE_COLOR)
            channels(m,effect,"a",PROP.MP_ROUGHNESS)
            bench.output(bench.scalar(m,metal,440),PROP.MP_METALLIC)
            arcane.save(m)
            mats[key]=m
        for path in LIB.list_assets(servant.DEST):
            if "/SM_Walker" not in path: continue
            mesh=load(path)
            for i,slot in enumerate(mesh.get_editor_property("static_materials")):
                key=str(slot.get_editor_property("material_slot_name"))
                if key in mats: mesh.set_material(i,mats[key])
            if not LIB.save_loaded_asset(mesh,only_if_is_dirty=False): raise RuntimeError(path)
    finally:
        bench.FOLDER=old

SOUL=_AXIS+"""
float plume=field.cloud(p*5.+.9*t);
float veil=field.n(dir*4.+r*2.-t);
float threads=0.;
[unroll] for(int i=0;i<5;i++){
    float angle=az+1.256637*i+.61*sin(5.*r+t+i)+.87*r+.31*t;
    float strand=exp(-abs(sin(angle))*max(1.,r*35.))*smoothstep(.1,.93,cos(angle));
    threads+=strand*exp(-4.*abs(r-.32-.12*sin(t*2.+i)));
}
float pearl=exp(-22.*r*r)+.39*exp(-37.*abs(r-.23-.14*(plume-.5)));
float silk=threads*(.4+.7*veil);
float glow=exp(-4.1*r)*plume;
return float4(float3(1.35,1.31,1.22)*pearl+float3(.73,.9,1.08)*(silk+glow),
edge*saturate(pearl+silk+glow*1.8));
"""
SHADOW=_AXIS+"""
float smoke=field.cloud(p*5.3+float2(-t*.38,t*.51));
float shaft=r-.21+.13*(smoke-.51);
float rim=exp(-43.*abs(shaft));
float shreds=0.;
[unroll] for(int i=0;i<4;i++){
    float theta=az+i*1.5708+2.36*r+.76*sin(t*2.+r*4.+i*2.);
    float ribbon=abs(sin(theta))*r;
    shreds+=exp(-ribbon*(15.+21.*r))*smoothstep(.24,.81,cos(theta))*(1.-smoothstep(.21,.77,r));
}
float dark=1.-smoothstep(-.02,.08,shaft);
float smokeEdge=saturate(.6*smoke+shreds);
float glint=(rim+.5*shreds)*smoothstep(.44,.73,smoke);
return float4(float3(.008,.006,.012)+float3(.07,.046,.065)*smokeEdge+float3(.54,.019,.026)*glint,
 edge*saturate(dark+shreds+.68*smoke*(1.-r)));
"""
if __name__=="__main__":
    water()
    write_effects({"SoulFlight":SOUL,"ShadowFlight":SHADOW})
    servant.main()
    worn()
