"""Separate camera glove material. Params are presentation-only and normalized."""
from pathlib import Path
import sys,unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import AuthorVoidStudy as st
dest="/Game/WarlockStory/Dev/Highland/Hands"
name="M_TarnMarkedLeather"
lib=u.EditorAssetLibrary
path=dest+"/"+name
mat=u.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,dest,u.Material,u.MaterialFactoryNew())
st.GRAPH.delete_all_material_expressions(mat)
def param(key,y):
    node=st.node(mat,u.MaterialExpressionScalarParameter,-710,y)
    node.set_editor_property("parameter_name",key)
    return node
data={"Coords":st.node(mat,u.MaterialExpressionTextureCoordinate,-710,-180),
      "Taint":param("Taint",10),"Surge":param("Surge",200),"Bond":param("Bond",390)}
surface=st.shader(mat,data,"""
float2 uv=Coords;
float grain=field.n(uv*113.);
float mottling=field.cloud(uv*5.2);
float crease=abs(field.n(uv*float2(18.,37.)+.28*grain)-.52);
float3 hide=float3(.084,.048,.029)*(.47+.7*mottling+.38*grain-.16*exp(-32.*crease));
float2 p=uv*float2(3.9,5.7);
p.y+=.46*p.x+.58*field.n(p*1.7)+.15*field.n(p*7.);
float main=abs(frac(p.y+.14*sin(3.8*p.x))-.5);
float fork=abs(frac(p.y*.54+p.x*1.85+.16*field.n(p*4.))-.5);
float distanceV=min(main,fork*1.65+.085*main);
float density=saturate(Taint);
float strength=density*(.66+.34*Surge);
float edge=.022+.049*strength;
float spread=smoothstep(.15,.64,mottling+strength*.58-.32);
float veinMask=(1.-smoothstep(.003,edge,distanceV))*spread;
float halo=exp(-12.*distanceV)*spread;
float3 pigment=Bond<.5 ? float3(.004,.002,.013) : (Bond<1.5 ? float3(.32,.229,.159) : float3(.19,.012,.008));
float wash=Bond<.5 ? .76 : (Bond<1.5 ? .43 : .34);
hide=lerp(hide,pigment,strength*wash*(.36+grain+.61*halo));
float3 accent=Bond<.5 ? float3(.25,.045,.59) : (Bond<1.5 ? float3(.66,.012,.017) :
    lerp(float3(.78,.023,.007),float3(1.,.49,.086),smoothstep(.38,.72,field.n(p*1.9))));
float amount=(.92*veinMask+.27*halo)*strength;
return float4(hide,amount);
""")
st.channels(mat,surface,"rgb",u.MaterialProperty.MP_BASE_COLOR)
# Separate hue output for glowing fissures.
code=surface.get_editor_property("code")
glow=st.shader(mat,data,code.split("Field field;")[-1].replace("return float4(hide,amount);","return float4(accent*amount*(.82+3.3*Surge),1.);"))
st.channels(mat,glow,"rgb",u.MaterialProperty.MP_EMISSIVE_COLOR)
st.output(st.bench.scalar(mat,.66,335),u.MaterialProperty.MP_ROUGHNESS)
assert lib.save_loaded_asset(mat,False)
