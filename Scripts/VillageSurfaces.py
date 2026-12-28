"""Original procedural finishes for the provisional starting village cottages."""
from pathlib import Path
import sys


# World metres. Project walls vertically, ledges horizontally. A roof's reed
# courses follow gravity even if a cottage is rotated off the world axes.
COMMON = """
float3 m = WorldP.xyz*.01;
float3 N = abs(Parameters.TangentToWorld[2]);
float2 p = N.z>.82 ? m.xy : float2(N.x>N.y ? m.y : m.x, m.z);
float pixel = max(length(ddx(m)),length(ddy(m)));
float detail = 1.-smoothstep(.002,.009,pixel);
float middle = 1.-smoothstep(.011,.047,pixel);
float age = field.cloud(p*1.34);
float rain = field.n(p*float2(6.2,1.25)+.71*age);
float grit = (field.n(p*163.)-.5)*detail;
"""

SURFACES = {
    "Timber": """
float meander = field.n(p*float2(3.7,1.6));
float2 timber = p+float2(.056*meander+.015*age,0.);
float bands = field.n(timber*float2(35.,2.9));
float fibre = (field.n(timber*float2(187.,8.2))-.5)*detail;
float split = smoothstep(.75,.94,field.n(timber*float2(57.,2.2))+.12*fibre)*middle;
float silver = smoothstep(.48,.76,age*.65+.35*rain);
float3 oak = lerp(float3(.073,.038,.021),float3(.168,.138,.106),silver);
oak *= .69+.58*bands+.64*fibre+.28*grit-.43*split+.11*rain;
return float4(max(.008,oak),.71+.12*silver+.09*split-.12*fibre+.06*grit);
""",
    "Thatch": """
float3 face = Parameters.TangentToWorld[2];
float2 ridge = dot(face.xy,face.xy)>.001 ? normalize(float2(-face.y,face.x)) : float2(1.,0.);
float2 straw = float2(dot(ridge,m.xy),m.z);
float tuft = field.n(straw*float2(10.,2.7));
straw.x += .032*tuft+.017*age;
float clump = field.n(straw*float2(48.,4.5));
float reed = (field.n(straw*float2(226.,13.))-.5)*detail;
float cut = frac(straw.y*3.1+.28*tuft+.14*clump+.07*reed);
float lip = (1.-smoothstep(.0,.19,cut))*middle;
float wet = smoothstep(.33,.72,age*.69+.31*rain);
float3 strawColour = lerp(float3(.24,.152,.068),float3(.078,.063,.035),wet);
strawColour *= .72+.42*tuft+.48*(clump-.5)*middle+.7*reed-.34*lip+.15*grit;
return float4(max(.012,strawColour),.92-.13*wet+.085*reed);
""",
    "Plaster": """
float sand = field.n(p*39.);
float stain = .57*age+.43*rain;
float chalk = smoothstep(.27,.58,stain+.025*grit);
float spall = 1.-smoothstep(.297,.32,stain+.065*(sand-.5)+.055*grit);
float fissure = abs(field.n(p*3.8+.28*age+.025*sand)-.52);
float crack = (1.-smoothstep(.001,.012,fissure))*smoothstep(.56,.74,rain)*detail;
float3 lime = lerp(float3(.205,.154,.108),float3(.437,.399,.325),chalk);
lime = lerp(lime,float3(.097,.067,.044),spall);
lime *= 1.+.19*(sand-.5)*middle+.14*grit-.48*crack;
return float4(lime,.855+.075*spall+.08*grit-.043*rain);
""",
    "Stone": """
// Roughly dressed rubble, mortar recessed by 8-18 mm along broken beds.
float chips = field.n(p*22.);
float2 q = p+.041*(age-.5)+.029*(chips-.5)+.005*grit;
float row = floor(q.y/.213);
float width = lerp(.315,.574,field.hash(float2(row,1.4)));
float2 cells = float2(q.x/width+field.hash(float2(1.8,row)),q.y/.213);
float variation = field.hash(floor(cells));
float2 inset = (.5-abs(frac(cells)-.5))*float2(width,.213);
float distanceIn = min(inset.x,inset.y)-.005*(1.-smoothstep(.0,.045,inset.x+inset.y));
float joint = (1.-smoothstep(.005,.019,distanceIn))*middle;
float3 rock = lerp(float3(.088,.084,.08),float3(.218,.207,.181),variation);
rock *= .61+.45*age+.32*chips+.24*grit;
rock = lerp(rock,float3(.047,.041,.031)*(.64+.7*chips),joint);
return float4(rock,.718+.14*joint+.07*grit+.11*(chips-.5));
""",
    "Iron": """
float pit = field.n(p*71.);
float oxide = smoothstep(.53,.65,.45*age+.3*rain+.25*pit+.104*grit);
float3 iron = lerp(float3(.176,.173,.169),float3(.111,.039,.017),oxide);
iron *= .67+.5*pit+.32*grit;
return float4(iron,.46+.36*oxide+.13*grit+.08*(pit-.5));
""",
}

# Recover a tangent-space normal from the slope of the projected surface.
# The offset is in metres per linear albedo unit. Clamp steep edge gradients.
RELIEF = """
float3 dx = ddx(WorldP.xyz)*.01, dy = ddy(WorldP.xyz)*.01;
float3 norm = Parameters.TangentToWorld[2];
float3 a = cross(dy,norm), b = cross(norm,dx);
float det = dot(dx,a);
float h = dot(Finish.rgb,float3(.29,.56,.15))*HEIGHT_SCALE;
float3 slope = (a*ddx(h)+b*ddy(h))*sign(det)/max(1.e-12,abs(det));
float2 tilt = float2(dot(slope,Parameters.TangentToWorld[0]),dot(slope,Parameters.TangentToWorld[1]));
return float4(normalize(float3(-clamp(tilt,-.38,.38),1.)),1.-smoothstep(.54,.76,Finish.a));
"""

HEIGHTS = {"Timber": .022, "Thatch": .039, "Plaster": .009, "Stone": .066, "Iron": .008}


def create():
    """Build and save one material per Blender slot and return the slot mapping."""
    import unreal
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import CreateHighlandWalk as walk
    import CreateVisualBenchmark as bench

    outputs = {}
    prop = unreal.MaterialProperty
    folder = walk.DEST + "/Village"
    for slot, code in SURFACES.items():
        name = "M_Village" + slot
        path = folder + "/" + name
        mat = walk.load(path) if walk.LIB.does_asset_exist(path) else walk.TOOLS.create_asset(
            name, folder, unreal.Material, unreal.MaterialFactoryNew())
        if not mat:
            raise RuntimeError(path)
        walk.GRAPH.delete_all_material_expressions(mat)
        world = walk.node(mat, unreal.MaterialExpressionWorldPosition, -960, 0)
        sample = walk.shader(mat, {"WorldP": world}, COMMON + code)
        walk.channels(mat, sample, "rgb", prop.MP_BASE_COLOR)
        walk.channels(mat, sample, "a", prop.MP_ROUGHNESS)
        relief = walk.shader(mat, {"WorldP": world, "Finish": sample},
                             RELIEF.replace("HEIGHT_SCALE", str(HEIGHTS[slot])))
        walk.channels(mat, relief, "rgb", prop.MP_NORMAL)
        if slot == "Iron":
            walk.channels(mat, relief, "a", prop.MP_METALLIC)
        bench.output(bench.scalar(mat, .32, 410), prop.MP_SPECULAR)
        walk.GRAPH.layout_material_expressions(mat)
        if "nullrhi" not in unreal.SystemLibrary.get_command_line().lower():
            walk.GRAPH.recompile_material(mat)
        walk.arcane.save(mat)
        outputs[slot] = mat
    return outputs


if __name__ == "__main__":
    create()
