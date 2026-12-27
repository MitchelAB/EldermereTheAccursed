"""Use UV0 from the slate kit. Keep metre-scale weathering continuous between rocks."""
from pathlib import Path
import sys
import unreal
sys.path.insert(0,str(Path(__file__).resolve().parent))
import CreateVisualBenchmark as bench
from CreateHighlandWalk import DEST, ROOT, GRAPH, node, load, arcane, channels, shader

def slate():
    mat=load(DEST+"/M_HighlandSlate")
    old=bench.FOLDER
    bench.FOLDER=DEST
    try:
        maps={}
        cs=unreal.TextureCompressionSettings
        st=unreal.MaterialSamplerType
        for layer,compression,sampler in (
            ("BaseColor",cs.TC_DEFAULT,st.SAMPLERTYPE_COLOR),
            ("NormalDX",cs.TC_NORMALMAP,st.SAMPLERTYPE_NORMAL),
            ("Roughness",cs.TC_MASKS,st.SAMPLERTYPE_MASKS)):
            name="Slate_"+layer
            asset=bench.imported(name,ROOT/"Assets"/"HighlandRock"/"Surface"/(name+".png"))
            asset.set_editor_property("compression_settings",compression)
            asset.set_editor_property("srgb",layer=="BaseColor")
            arcane.save(asset)
            maps[layer]=(asset,sampler)
    finally:
        bench.FOLDER=old
    GRAPH.delete_all_material_expressions(mat)
    pins={"PosWS":node(mat,unreal.MaterialExpressionWorldPosition,-800,-260)}
    for i,(layer,(asset,sampler)) in enumerate(maps.items()):
        tap=node(mat,unreal.MaterialExpressionTextureSample,-810,i*246)
        tap.set_editor_property("texture",asset)
        tap.set_editor_property("sampler_type",sampler)
        if layer=="NormalDX":
            bench.output(tap,unreal.MaterialProperty.MP_NORMAL)
        else:
            pins[layer+"Tap"]=tap
    mixed=shader(mat,pins,"""
        float3 m=PosWS*.01;
        float2 strata=float2(m.x*.61+m.y*.82,m.z+.12*m.x-.047*m.y);
        float flow=field.n(strata*.29);
        float streak=field.n(strata*float2(2.4,.46)+flow);
        float wash=field.n(strata*float2(.65,5.8)+.8*streak);
        float stain=smoothstep(.41,.84,.44*streak+.56*flow);
        float damp=1.-smoothstep(-6.,-2.,m.z+.42*wash);
        float3 tint=lerp(float3(.84,.89,.97),float3(.91,.766,.58),stain);
        return float4(BaseColorTap.rgb*tint*(.72+.49*wash)*(1.-.46*damp),
                      clamp(RoughnessTap.r+.08*(wash-.5)-.28*damp,.19,.95));
    """)
    channels(mat,mixed,"rgb",unreal.MaterialProperty.MP_BASE_COLOR)
    channels(mat,mixed,"a",unreal.MaterialProperty.MP_ROUGHNESS)
    arcane.save(mat)

if __name__=="__main__":
    slate()
