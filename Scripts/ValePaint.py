"""Material family. Pigments are independent of the reference image."""
import unreal as u, json
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'Assets'/'Valemere'
data=json.loads((root/'Layout.json').read_text())
dest='/Game/Valemere'
lib=u.EditorAssetLibrary
mel=u.MaterialEditingLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
def linear(h):
    return 'float3('+','.join('%.5f'%((int(h[i:i+2],16)/255)**2.15) for i in (0,2,4))+')'
colours=','.join(linear(h) for h in data['palette'].values())
noise="""
struct Brush {
 float Hash(float2 p){
    float3 h=frac(p.xyx*float3(.1031,.1030,.0973)); h+=dot(h,h.yzx+33.33);
    return frac((h.x+h.y)*h.z);
 }
 float Value(float2 p){
    float2 i=floor(p),f=frac(p);f=f*f*(3.-2.*f);
    return lerp(lerp(Hash(i),Hash(i+float2(1,0)),f.x),
                lerp(Hash(i+float2(0,1)),Hash(i+1.),f.x),f.y);
 }
};
Brush B;
float3 p=Place.xyz*.01;
float2 q=p.xy+float2(.47,-.76)*p.z;
float a=B.Value(q*1.7),b=B.Value(q*6.4+a),c=B.Value(q*23.0),f=B.Value(q*52.0);
float wash=.52+.41*a+.33*b+.23*c+.13*f;
"""
# Ground staining follows the five current buildings. Generate the expressions
# from their transforms so the damp verge follows placement changes.
verges=[]
for key,x,y,z,yaw,s,_ in data['sites']:
    if key not in ('Byre','Hall'):continue
    d,w=(3.15,2.56) if key=='Hall' else (2.36,2.06)
    from math import cos,sin,radians
    a=radians(yaw)
    axis=f"float2({cos(a):.6f},{sin(a):.6f})"
    verges.append(f"""{{float2 offset=p.xy-float2({x:.4f},{y:.4f});
    float2 along={axis};
    float2 localXY=float2(dot(offset,along),dot(offset,float2(-along.y,along.x)));
    float2 wall=abs(localXY)-float2({d*s:.4f},{w*s:.4f});
    foot=min(foot,max(wall.x,wall.y));
    stepTrack=min(stepTrack,length(float2((localXY.x+{(d+1.1)*s:.4f})*.55,localXY.y)));
    }}""")
soil="""
float y=3.6*sin(.26*p.x)+.13*p.x;
float dx=.936*cos(.26*p.x)+.13;
float d=min(abs(p.y-y)*rsqrt(1+dx*dx),p.y>-6?abs(p.x+3-1.55*sin(.33*p.y))*1.35:200);
float wet=B.Value(q*.33+a*.23);
float foot=99.,stepTrack=99.;
VERGES
float broken=B.Value(q*.69+float2(.06,.04)*b);
float3 grass=lerp(float3(.045,.051,.031),float3(.161,.155,.06),smoothstep(.25,.87,wet+.3*b-.19*c));
float edge=min(d+.52*broken+.32*b+.22*c,stepTrack*1.48+.64*a);
float3 soil=lerp(float3(.093,.060,.038),float3(.22,.16,.094),c*.38+a*.62);
float rut=smoothstep(.02,.19,abs(d+.17*a-.89));
soil*=.73+.27*rut;
float3 base=lerp(soil,grass,smoothstep(1.74,2.87,edge));
base=lerp(base,float3(.066,.055,.035),smoothstep(.57,.86,b*.4+wet*.6)*(1.-c)*.81);
float skirt=1.-smoothstep(.06,1.4,foot+.5*b-.37*a);
float mud=smoothstep(.38,.8,wet*.61+broken*.39+.14*c)*smoothstep(.46,1.55,edge);
base=lerp(base,float3(.055,.036,.023),mud*.53);
base=lerp(base,float3(.044,.038,.019),skirt*.53);
base*=lerp(.55,1.,smoothstep(.03,.75,foot+.09*a));
return float4(base*wash*(.68+.36*wet),clamp(.93-.37*mud-.08*c,.47,.96));
""".replace('VERGES','\n'.join(verges))
surface="""
static const float3 Pigment[] = {PALETTE};
int idx=clamp(int(floor(Flag.x)),0,25);
float tone=clamp(2*(1-Flag.y),.5,1.36);
float3 base=Pigment[idx];
float2 uv=BrushUV.xy;
float stain=B.Value(q*.83+a*.24);
float wood=(idx==6||idx==7||idx==10||idx==24)?1:0;
float streaks=B.Value(float2(uv.x*31.,uv.y*1.54)+.74*b);
float stripe=B.Value(float2(uv.x*2.7,uv.y*38.)+a);
base*=lerp(1.,.48+.74*streaks+.34*stripe,wood);
if(idx==8)base*=.36+.46*stain+.32*c;
if(idx==4||idx==5||idx==25) {
  base=lerp(base,float3(.052,.052,.046),.43);
  float aging=B.Value(q*1.66+float2(.14,.38)*stain);
  float moss=smoothstep(.56,.84,aging*.35+stain*.36+b*.17+c*.12);
  base=lerp(base,float3(.078,.088,.047),moss*.81);
  base*=.47+.43*streaks+.31*stain+.19*c;
}
if(idx==19||idx==18)base*=.64+.25*b;
if(idx==3||idx==18||idx==19||idx==4||idx==5)
    base=lerp(base,float3(.094,.102,.049),.75*smoothstep(.68,.88,stain*.52+b*.48));
if(idx==19||idx==3||idx==18){
    float fracture=1.-smoothstep(.005,.039,abs(.49-B.Value(q*3.2+.14*b)));
    base*=.74+.27*c+.17*a-.22*fracture;
}
if(idx==19)base=lerp(base,float3(.063,.052,.033),.47*smoothstep(.37,.76,stain+.16*c));
if(idx==8)base=lerp(base,float3(.083,.074,.053),.52*smoothstep(.5,.76,a+.18*b));
return float4(base*wash*tone*(.70+.5*stain),idx==17?1:0);
""".replace("PALETTE",colours)
def make(name,island,body=None):
    path=dest+'/'+name
    m=u.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    mel.delete_all_material_expressions(m)
    def node(kind,x,y):return mel.create_material_expression(m,kind,x,y)
    m.set_editor_property('two_sided',True)
    pins={'Place':node(u.MaterialExpressionWorldPosition,-900,0)}
    if not island:
        pins['Flag']=node(u.MaterialExpressionTextureCoordinate,-900,140)
        uv=node(u.MaterialExpressionTextureCoordinate,-900,300)
        uv.set_editor_property('coordinate_index',1)
        pins['BrushUV']=uv
    paint=node(u.MaterialExpressionCustom,-500,0)
    inputs=[]
    for name0 in pins:
        pin=u.CustomInput();pin.set_editor_property('input_name',name0);inputs.append(pin)
    paint.set_editor_property('inputs',inputs)
    paint.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT4)
    paint.set_editor_property('code',noise+(body if body else soil if island else surface))
    for key,src in pins.items():assert mel.connect_material_expressions(src,'',paint,key)
    def mask(axes,h):
        n=node(u.MaterialExpressionComponentMask,-280,h)
        for c in 'rgba':n.set_editor_property(c,c in axes)
        assert mel.connect_material_expressions(paint,'',n,'Input')
        return n
    assert mel.connect_material_property(mask('rgb',0),'',u.MaterialProperty.MP_BASE_COLOR)
    if island:
        r=mask('a',110)
    else:
        r=node(u.MaterialExpressionConstant,-220,110)
        r.set_editor_property('r',.77)
    assert mel.connect_material_property(r,'',u.MaterialProperty.MP_ROUGHNESS)
    if not island:
        glow=node(u.MaterialExpressionConstant3Vector,-270,320)
        glow.set_editor_property('constant',u.LinearColor(3.4,1.24,.3,1))
        mult=node(u.MaterialExpressionMultiply,-70,260)
        assert mel.connect_material_expressions(mask('a',210),'',mult,'A')
        assert mel.connect_material_expressions(glow,'',mult,'B')
        assert mel.connect_material_property(mult,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
        m.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
        a=node(u.MaterialExpressionScalarParameter,-780,610)
        a.set_editor_property('parameter_name','Sight')
        a.set_editor_property('default_value',1.)
        fn=node(u.MaterialExpressionMaterialFunctionCall,-440,610)
        fn.set_material_function(u.load_asset('/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA'))
        assert mel.connect_material_expressions(a,'',fn,'Alpha Threshold')
        assert mel.connect_material_property(fn,'',u.MaterialProperty.MP_OPACITY_MASK)
    mel.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    return m
if __name__ == "__main__":
    fold=make("M_Track",True)
    finish=make("M_Pigment",False)
    for key in data['parts']:
        asset=u.load_asset(dest+'/SM_'+key)
        for slot in range(len(asset.get_editor_property('static_materials'))):
            asset.set_material(slot,fold if key=='Fold' else finish)
        assert lib.save_loaded_asset(asset,False)
    u.log('VALE PAINT PASS')
