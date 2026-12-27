"""Break up the trial fir sprays with a world-space needle mask."""
from pathlib import Path
import sys, unreal
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST,load,arcane,GRAPH,node
from AuthorVoidStudy import shader,channels

def dress():
    for name,tint in [("FirNeedles",".058,.090,.070"),("FirSilver",".093,.132,.089")]:
        mat=load(DEST+"/M_Highland"+name)
        GRAPH.delete_all_material_expressions(mat)
        mat.set_editor_property("blend_mode",unreal.BlendMode.BLEND_MASKED)
        mat.set_editor_property("two_sided",True)
        world=node(mat,unreal.MaterialExpressionWorldPosition,-620,0)
        result=shader(mat,{"WorldP":world},"""
float3 m=WorldP.xyz*.01;
float2 p=float2(m.x+.72*m.y,m.z+.23*m.x-.41*m.y);
float a=field.n(p*12.);
float b=field.n(float2(p.x*108.+p.y*45.,p.y*18.));
float c=field.n(float2(p.y*91.-p.x*63.,p.x*17.));
float leaf=max(b,c)*.65+a*.35;
float3 rgb=float3("""+tint+""")*(.28+1.33*b*c+.46*a);
return float4(rgb,step(.56,leaf));
""")
        channels(mat,result,"rgb",unreal.MaterialProperty.MP_BASE_COLOR)
        channels(mat,result,"a",unreal.MaterialProperty.MP_OPACITY_MASK)
        arcane.save(mat)
if __name__=="__main__":
    dress()
