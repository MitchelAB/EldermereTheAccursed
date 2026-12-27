"""Author the four Tarn-only surfaces for the beast's 2.4 m UV0 projection."""

from pathlib import Path
import sys

DEST = "/Game/WarlockStory/Dev/Highland/Beast"

# The model uses planar patches in metres. Keep the fibres on those patches
# during movement and filter out detail smaller than a pixel at combat range.
COMMON = """
float2 p = Coords * 2.4;
float footprint = max(length(ddx(p)), length(ddy(p)));
float closeDetail = 1. - smoothstep(.001, .005, footprint);
float mediumDetail = 1. - smoothstep(.004, .018, footprint);
float pores = (field.n(p*350.)-.5)*closeDetail;
"""

SURFACES = {
    "GraveHide": """
float stain = field.cloud(p*4.1);
float2 lay = mul(float2x2(.84,-.54,.54,.84),p);
lay.x += .071*stain + .013*field.n(p*21.);
float tuft = field.n(lay*float2(66.,12.));
float fibre = (field.n(lay*float2(238.,39.))-.5)*closeDetail;
float seam = abs(field.n(lay*float2(18.,7.)+.18*tuft)-.48);
float split = (1.-smoothstep(.006,.064,seam))*mediumDetail;
float3 albedo = lerp(float3(.029,.018,.017),float3(.119,.069,.044),smoothstep(.25,.77,stain));
float wear = smoothstep(.64,.92,tuft)*smoothstep(.36,.66,stain)*mediumDetail;
albedo = lerp(albedo,float3(.165,.136,.105),wear*.55);
albedo *= 1.+.65*(tuft-.5)*mediumDetail+.7*fibre+.32*pores-.55*split;
return float4(albedo,.81+.105*(stain-.5)+.07*split-.084*wear-.115*fibre+.06*pores);
""",
    "GraveBone": """
float ochre = field.cloud(8.7*p);
float pits = field.n(p*91.);
float pore = smoothstep(.7,.94,pits)*mediumDetail;
float fault = abs(field.n(p*float2(10.,17.)+.44*ochre+.075*pits)-.56);
float crack = (1.-smoothstep(.002,.035,fault))*smoothstep(.41,.67,ochre)*mediumDetail;
float3 ivory = lerp(float3(.48,.385,.266),float3(.176,.104,.052),smoothstep(.29,.81,ochre));
ivory *= 1.-.56*crack-.38*pore+.225*pores+.19*(pits-.5)*mediumDetail;
return float4(ivory,.594+.172*ochre+.093*pore+.074*crack+.1*pores);
""",
    "GraveShadow": """
float soot = field.n(p*11.);
float stria = (field.n(p*float2(31.,96.)+.81*soot)-.5)*mediumDetail;
float3 horn = lerp(float3(.007,.005,.006),float3(.029,.024,.022),soot);
return float4(horn*(1.+.55*stria+.34*pores),.72+.19*(soot-.5)-.18*stria+.095*pores);
""",
    "GraveEyes": """
float ember = smoothstep(.2,.86,field.n(p*53.));
float3 glint = lerp(float3(.57,.026,.009),float3(1.85,.192,.036),ember);
return float4(glint*(1.+.24*pores),.31+.062*ember);
""",
}

# Recover tangent-space slope directly from the same filtered surface pattern.
# Use the signed UV determinant to handle mirrored islands and guard thin faces.
RELIEF = """
float2 u = ddx(Coords), v = ddy(Coords);
float det = u.x*v.y-u.y*v.x;
float h = dot(Surface.rgb,float3(.3,.55,.15));
float2 slope = (float2(v.y,-v.x)*ddx(h) + float2(-u.y,u.x)*ddy(h))
             * sign(det)/max(abs(det),1.e-12);
float2 tilt = clamp(slope * SCALE,-.24,.24);
return normalize(float3(-tilt,1.));
"""


def create():
    """Return saved materials by FBX slot, leaving the campaign assets intact."""
    import unreal
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import AuthorVoidStudy as study

    lib = unreal.EditorAssetLibrary
    prop = unreal.MaterialProperty
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    result = {}
    for slot, body in SURFACES.items():
        name = "M_TarnBeast" + slot[5:]
        path = f"{DEST}/{name}"
        mat = unreal.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(
            name, DEST, unreal.Material, unreal.MaterialFactoryNew())
        if not mat:
            raise RuntimeError(path)
        study.GRAPH.delete_all_material_expressions(mat)
        uv = study.node(mat, unreal.MaterialExpressionTextureCoordinate, -920, 0)
        sample = study.shader(mat, {"Coords": uv}, COMMON + body)
        study.channels(mat, sample, "a", prop.MP_ROUGHNESS)
        eye = slot == "GraveEyes"
        study.output(study.bench.scalar(mat, .36 if eye else .245, 335), prop.MP_SPECULAR)
        if eye:
            study.channels(mat, sample, "rgb", prop.MP_EMISSIVE_COLOR)
            study.output(study.bench.vector(mat, (.115, .014, .008), 465), prop.MP_BASE_COLOR)
        else:
            study.channels(mat, sample, "rgb", prop.MP_BASE_COLOR)
            scale = {"GraveHide": ".006", "GraveBone": ".0011", "GraveShadow": ".011"}[slot]
            relief = study.shader(mat, {"Coords": uv, "Surface": sample}, RELIEF.replace("SCALE", scale))
            relief.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
            study.output(relief, prop.MP_NORMAL)
        study.GRAPH.recompile_material(mat)
        if not lib.save_loaded_asset(mat):
            raise RuntimeError(path)
        result[slot] = mat
    return result


if __name__ == "__main__":
    create()
