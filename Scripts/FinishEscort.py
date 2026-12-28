"""Build motion-aware face surfaces for both village performers."""
from pathlib import Path
import sys
import unreal as u
sys.path.insert(0,str(Path(__file__).parent))
from CreateVisualBenchmark import GRAPH, node, output, scalar
from AuthorVoidStudy import shader, channels
from CreateHighlandWalk import load, LIB, TOOLS
root='/Game/WarlockStory/Dev/Cast/'

def material(name):
    m=load(root+name) if LIB.does_asset_exist(root+name) else TOOLS.create_asset(name,root[:-1],u.Material,u.MaterialFactoryNew())
    GRAPH.delete_all_material_expressions(m)
    return m
def local(m):
    pos=node(m,u.MaterialExpressionPreSkinnedPosition,-1100,320)
    interp=node(m,u.MaterialExpressionVertexInterpolator,-870,320)
    assert GRAPH.connect_material_expressions(pos,"",interp,"")
    return interp
def save(m):
    GRAPH.recompile_material(m)
    assert LIB.save_loaded_asset(m,False)
props=u.MaterialProperty

# Channels correspond to FVillagePerformance::Pose. Centimetres in head space.
def channel(m,index):
    pin=node(m,u.MaterialExpressionScalarParameter,-980,480+index*165)
    pin.set_editor_property('parameter_name',('Lid','LookAcross','LookUp','Brow','Jaw')[index])
    pin.set_editor_property('use_custom_primitive_data',True)
    pin.set_editor_property('primitive_data_index',index)
    return pin

def movement(m,eye_z,eye_x):
    pos=node(m,u.MaterialExpressionPreSkinnedPosition,-980,1400)
    offset=shader(m,{'P':pos,'Lid':channel(m,0),'Brow':channel(m,3),'Jaw':channel(m,4)},'''
float x=abs(P.x), z=P.z-EYE_Z;
float front=smoothstep(5.8,9.5,P.y);
float eye=1.-smoothstep(1.05,1.82,abs(x-EYE_X));
float fold=eye*(1.-smoothstep(.49,1.28,abs(z)));
float ridge=eye*(1.-smoothstep(.2,1.52,abs(z-1.68)));
float chin=(1.-smoothstep(-8.,-6.58,z))*(1.-smoothstep(4.,7.,x));
float lip=exp(-.5*pow(abs((z+6.7)/.56),2.))*(1.-smoothstep(1.,3.,x));
float lift=Brow*ridge*(.26+.16*saturate(4.-x));
float shut=clamp(-z-.09,-.54,.33)*Lid*fold;
return float4(front*float3(.08*sign(P.x)*ridge*Brow,.16*Lid*fold-.14*Jaw*chin,lift+shut-Jaw*(.47*chin+.11*lip)),0.);
'''.replace('EYE_Z',str(eye_z)).replace('EYE_X',str(eye_x)))
    offset.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    transform=node(m,u.MaterialExpressionTransform,90,900)
    source=u.MaterialVectorCoordTransformSource
    transform.set_editor_property('transform_source_type',getattr(source,next(k for k in dir(source) if k.endswith('LOCAL'))))
    assert GRAPH.connect_material_expressions(offset,'',transform,'Input')
    output(transform,props.MP_WORLD_POSITION_OFFSET)

hidden=material("M_EscortHidden")
hidden.set_editor_property("blend_mode",u.BlendMode.BLEND_MASKED)
output(scalar(hidden,0,0),props.MP_OPACITY_MASK)
save(hidden)

# Eye opening centres from section 5 of each baked mesh (MeasureCast.py).
# The attacker's neutral render mesh differs from his preview socket position.
for role,eye_z,eye_x in [('Assailant',176.39,3.2),('Escort',167.75,3.02)]:
    mesh=load(root+'SM_'+role+'Face')
    eye=material('M_'+role+'Eye')
    result=shader(eye,{'P':local(eye),'Lid':channel(eye,0),'Across':channel(eye,1),'Up':channel(eye,2)},'''
    float2 p=float2(abs(P.x+Across)-EYE_X,P.z-EYE_Z-Up);
    float d=length(p);
    float3 iris=lerp(float3(.015,.012,.009),float3(.092,.078,.043),smoothstep(.15,.39,d));
    iris*=1.-.8*smoothstep(.41,.54,d);
    iris*=.25+.75*smoothstep(.19,.23,d);
    float3 sclera=lerp(iris,float3(.20,.16,.13),smoothstep(.54,.6,d));
    float z=P.z-EYE_Z;
    float seal=smoothstep(.48,.58,abs(z+.08)+Lid*.61);
    float crease=smoothstep(.006,.065,abs(z+.08));
    return float4(lerp(sclera,float3(.123,.061,.041)*(.35+.65*crease),seal),.24+.38*seal);
    '''.replace('EYE_Z',str(eye_z)).replace('EYE_X',str(eye_x)))
    channels(eye,result,'rgb',props.MP_BASE_COLOR)
    channels(eye,result,'a',props.MP_ROUGHNESS)
    save(eye)
    skin=material('M_'+role+'Skin')
    tex=load(root+"T_"+role+"Basecolor")
    u.log(role+' base sRGB '+str(tex.get_editor_property('srgb')))
    colour=node(skin,u.MaterialExpressionTextureSample,-870,0)
    colour.set_editor_property("texture",tex)
    if not tex.get_editor_property('srgb'):
        colour.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    result=shader(skin,{'P':local(skin),'Albedo':colour},'''
    float x=abs(P.x), z=P.z-EYE_Z+167.75;
    float grain=field.n(P.xz*float2(27,9)+P.y*.9);
    float browZ=169.26-.118*pow(abs(x-3.32),2.);
    float brow=(1.-smoothstep(.13,.55,abs(z-browZ)))*smoothstep(.68,1.4,x)*(1.-smoothstep(4.45,5.8,x));
    float beard=smoothstep(-1.,1.1,161.-z+.45*x+grain*.66)*smoothstep(155.,157.,z);
    beard*=smoothstep(1.0,2.,length(float2(x*.53,z-160.7)));
    float mask=smoothstep(3.,7.,P.y)*saturate(brow+beard*.57);
    // Occlusion from the overhanging cowl on the forehead and temples.
    float hood=1.-.56*smoothstep(168.,175.,z)-.18*smoothstep(5.,8.,x);
    float3 rgb=lerp(Albedo.rgb*.42,float3(.019,.013,.009)*(.6+grain),mask*(.73+.27*grain))*hood;
    return float4(rgb,.52+.2*grain);
    '''.replace('EYE_Z',str(eye_z)).replace('EYE_X',str(eye_x)))
    channels(skin,result,'rgb',props.MP_BASE_COLOR)
    channels(skin,result,'a',props.MP_ROUGHNESS)
    output(scalar(skin,.24,410),props.MP_SPECULAR)
    normal=node(skin,u.MaterialExpressionTextureSample,-400,620)
    normal.set_editor_property('texture',load(root+'T_'+role+'Normal'))
    normal.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    output(normal,props.MP_NORMAL)
    movement(skin,eye_z,eye_x)
    save(skin)
    for i in range(9):
        mesh.set_material(i,skin if i==0 else eye if i in (3,4) else hidden)
    assert LIB.save_loaded_asset(mesh,False)
    u.log(role+' face shaded')
