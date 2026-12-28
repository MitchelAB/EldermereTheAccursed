"""Isolated art review. Run after CreateVisualBenchmark.py. No shared materials edited."""
import random
import sys
from pathlib import Path
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import CreateVisualBenchmark as bench
from CreateVisualBenchmark import arcane, node, connect, output, GRAPH, FOLDER

NOISE = """
struct Field {
    float hash(float2 q) {
        float3 h=frac(q.xyx*float3(.1031,.1030,.0973));
        h+=dot(h,h.yzx+33.33);
        return frac((h.x+h.y)*h.z);
    }
    float n(float2 v) {
        float2 i=floor(v), f=frac(v);
        f=f*f*(3.-2.*f);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                    lerp(hash(i+float2(0,1)),hash(i+1.),f.x),f.y);
    }
    float cloud(float2 p) {
        float a=0.;
        float gain=.53;
        [unroll] for(int j=0;j<5;j++) {
            a+=gain*n(p);
            p=mul(float2x2(1.62,-1.27,1.27,1.62),p)+3.4;
            gain*=.49;
        }
        return a;
    }
};
Field field;
"""


def shader(mat, inputs, code):
    custom = node(mat, unreal.MaterialExpressionCustom, -240, 0)
    pins = []
    for key in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", unreal.Name(key))
        pins.append(pin)
    custom.set_editor_property("inputs", pins)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property("code", NOISE + code)
    for key, source in inputs.items():
        connect(source, custom, key)
    return custom


def channels(mat, source, axes, prop):
    mask = node(mat, unreal.MaterialExpressionComponentMask, 80, 0 if axes=="rgb" else 190)
    for c in "rgba":
        mask.set_editor_property(c, c in axes)
    connect(source, mask, "Input")
    output(mask, prop)


def stone(face, axes):
    mat = bench.material("M_Vigil"+face)
    GRAPH.delete_all_material_expressions(mat)
    world = node(mat, unreal.MaterialExpressionWorldPosition, -1210, 0)
    uv = node(mat, unreal.MaterialExpressionComponentMask, -1020, 0)
    for c in "rgb":
        uv.set_editor_property(c, c in axes)
    connect(world, uv, "Input")
    # Oblique stone courses continue around jambs and through the intrados.
    if face != "Floor":
        swizzle = node(mat, unreal.MaterialExpressionComponentMask, -1020, 180)
        for c in "rgb":
            swizzle.set_editor_property(c,c in ("rb" if face=="Cross" else "gb"))
        connect(world,swizzle,"Input")
        weight=node(mat,unreal.MaterialExpressionConstant2Vector,-1030,310)
        weight.set_editor_property("r",.82)
        weight.set_editor_property("g",0.)
        bias=node(mat,unreal.MaterialExpressionMultiply,-800,170)
        connect(swizzle,bias,"A")
        connect(weight,bias,"B")
        wrap=node(mat,unreal.MaterialExpressionAdd,-660,0)
        connect(uv,wrap,"A")
        connect(bias,wrap,"B")
        uv=wrap
    scale = node(mat, unreal.MaterialExpressionDivide, -850, 0)
    scale.set_editor_property("const_b", 240.)
    connect(uv, scale, "A")
    data = {"Coords":scale, "PosWS":world}
    for i, (name, kind) in enumerate((("BaseColor","COLOR"), ("Roughness","MASKS"), ("NormalDX","NORMAL"))):
        sample = node(mat, unreal.MaterialExpressionTextureSample, -610, i*230)
        sample.set_editor_property("texture",arcane.load_required(f"{FOLDER}/T_BenchmarkStone_{name}"))
        sample.set_editor_property("sampler_type", getattr(unreal.MaterialSamplerType,"SAMPLERTYPE_"+kind))
        connect(scale,sample,"Coordinates")
        if i==2:
            output(sample,unreal.MaterialProperty.MP_NORMAL)
        else:
            data[name+"Tap"]=sample
    damp = "smoothstep(.42,.67,patches)" if face=="Floor" else "saturate(.84-PosWS.z*.008+2.1*(patches-.45))"
    result=shader(mat,data,"""
        float patches=field.cloud(Coords*float2(3.7,1.96));
        float soot=field.cloud(Coords*float2(11.,3.));
        float wet="""+damp+""";
        float3 rock=BaseColorTap.rgb*lerp(float3(.49,.47,.42),float3(.92,.87,.76),soot);
        rock*=lerp(float3(1,1,1),float3(.36,.42,.46),wet);
        return float4(rock,lerp(RoughnessTap.r,.21+.12*soot,wet));
    """)
    channels(mat,result,"rgb",unreal.MaterialProperty.MP_BASE_COLOR)
    channels(mat,result,"a",unreal.MaterialProperty.MP_ROUGHNESS)
    arcane.save(mat)
    return mat


RIFT = """
float2 p=Coords*2.-1.;
float t=Seconds*.54;
float2 adv=p*float2(4.8,3.6)+float2(-t*.5,t);
float vap=field.cloud(adv);
float turbulence=field.cloud(adv*2.+vap*1.7);
float y=p.y;
float taper=saturate(1.-abs(y)*1.14);
float crack=.23*y+.20*(field.cloud(float2(y*6.,t*.38))-.5)+.085*(turbulence-.5);
float x=p.x-crack;
float d=abs(x)-taper*(.061+.19*max(0.,vap-.24));
float seamDist=abs(d);
float wisp=saturate(1.7*turbulence-.42);
float energy=exp(-seamDist*115.)*(.23+wisp*1.75);
float heat=exp(-seamDist*18.)*wisp;
float haze=exp(-abs(x)*3.8)*smoothstep(.28,.69,vap+turbulence*.21);
[unroll] for(int k=0;k<5;k++){
    float h=frac(.39+k*.37)*1.18-.59;
    float side=(k%2==0)?1.:-1.;
    float u=x*side-.05;
    float fault=y-h+u*(.35+k*.19)+.135*(field.n(float2(u*27.,k+floor(t*4.)*.05))-.5);
    float split=exp(-abs(fault)*201.)*saturate(1.-u*1.78)*step(.0,u);
    energy+=split*(.2+wisp);
}
float3 light=float3(.44,.19,.83)*heat+float3(1.16,.69,1.87)*energy+
             float3(.105,.063,.18)*haze*wisp;
float coverage=saturate(energy+heat+haze*.89+smoothstep(-.01,.01,-d));
return float4(light*lerp(.025,1.,smoothstep(-.035,.0,d)),coverage*smoothstep(.0,.21,taper));
"""

BOLT = """
float2 p=Coords*2.-1.;
float t=Seconds*2.7;
float cloud=field.cloud(p*3.6+float2(-t,.4*t));
float2 q=p-float2(.39,.0);
float wake=saturate(1.-abs(q.x)*.69);
float y=q.y+.41*(cloud-.5)*saturate(-q.x);
float d=length(float2(q.x*1.85,y))-.26+.29*(cloud-.5);
float flare=exp(-42.*abs(d));
float filament=0.;
[unroll] for(int i=0;i<4;i++){
    float s=y+.10*(i-1.5)+.32*(field.n(float2(p.x*5.-t,2.*i+Seconds))-.5);
    filament+=exp(-62.*abs(s))*wake*step(q.x,-.06);
}
float a=exp(-3.4*abs(y))*wake*saturate(.96-q.x*3.)*cloud;
float3 col=float3(1.43,.87,2.15)*flare+float3(.74,.35,1.35)*filament+float3(.26,.11,.49)*a;
return float4(col*smoothstep(-.09,.01,d),saturate(flare+filament+1.54*a+step(d,0.))*smoothstep(.0,.23,1.-abs(p.x)));
"""


def effect(name, code):
    mat=bench.material("M_Vigil"+name)
    GRAPH.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode",unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model",unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("used_with_niagara_sprites",True)
    result=shader(mat,{"Coords":node(mat,unreal.MaterialExpressionTextureCoordinate,-610,0),
                       "Seconds":node(mat,unreal.MaterialExpressionTime,-610,150)},code)
    channels(mat,result,"rgb",unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    channels(mat,result,"a",unreal.MaterialProperty.MP_OPACITY)
    arcane.save(mat)
    system=bench.deliver("NS_Vigil"+name,unreal.NiagaraSystem,unreal.NiagaraSystemFactoryNew())
    template=arcane.load_required(f"{arcane.EMITTERS}/SingleLoopingParticle")
    if not unreal.WarlockStoryNiagaraAuthoring.configure_system(system,template,mat,True):
        raise RuntimeError(name)
    arcane.save(system)
    return system


def main():
    levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.load_level(bench.MAP):
        raise RuntimeError(bench.MAP)
    scene={a.get_actor_label():a for a in actors.get_all_level_actors()}
    def place(label,kind,xyz,yaw=0.):
        loc=unreal.Vector(*xyz)
        actor=scene.get(label) or actors.spawn_actor_from_class(kind,loc,unreal.Rotator())
        actor.set_actor_label(label)
        actor.set_actor_location(loc,False,True)
        actor.set_actor_rotation(unreal.Rotator(yaw=yaw),True)
        return actor

    floor,side,cross=stone("Floor","rg"),stone("Side","rb"),stone("Cross","gb")
    for name,actor in scene.items():
        if name.startswith(("Stone paving","Low plinth","Shallow gallery")):
            actor.static_mesh_component.set_material(0,floor)
        elif name.startswith(("Far arch","Rear gallery","Stone lintel")):
            actor.static_mesh_component.set_material(0,cross)
        elif name.startswith("Long masonry"):
            actor.static_mesh_component.set_material(0,side)
    for label in ("Existing gothic arch scale reference","Existing lantern for material scale","Overhead oak tie 0",
                  "Overhead oak tie 1","Overhead oak tie 2"):
        scene[label].set_actor_hidden_in_game(True)
    for label in ("Shallow gallery canopy -1","Shallow gallery canopy 1","Damaged oak leaf"):
        scene[label].set_actor_hidden_in_game(True)
    scene["Rear gallery closure"].set_actor_location(unreal.Vector(1184,0,152),False,True)
    scene["Area spell aftermath presentation sample"].set_actor_location(unreal.Vector(345,96,30),False,True)
    kit="/Game/WarlockStory/Dev/Dungeon/Studies/"
    def decor(label,model,xyz,scale,surface=None,yaw=0):
        obj=place(label,unreal.StaticMeshActor,xyz,yaw)
        comp=obj.static_mesh_component
        comp.set_static_mesh(model)
        comp.set_collision_profile_name("NoCollision")
        obj.set_actor_scale3d(unreal.Vector(*scale))
        if surface:
            for index in range(comp.get_num_materials()):
                comp.set_material(index,surface)
        return obj
    arch=arcane.load_required(kit+"SM_DungeonDoorwayStudy")
    bounds=arch.get_bounds().box_extent
    turn=90 if bounds.x>bounds.y else 0
    decor("Vigil arch",arch,(426,0,0),(1.72,1.72,1.28),cross,turn)
    for sign in (-1,1):
        for i,x in enumerate((-90,189)):
            decor(f"Vigil arcade {sign} {i}",arch,(x,sign*284,0),(1.28,1.28,1.29),side,turn+90)
    cube=arcane.load_required("/Engine/BasicShapes/Cube")
    decor("Vigil ceiling",cube,(0,0,361),(13,7,.23),floor)
    decor("Vigil choir pavement",cube,(976,0,-16),(4.1,7,.32),floor)
    for sign in (-1,1):
        decor(f"Vigil choir wall {sign}",cube,(843,sign*215,185),(7.2,.27,3.7),side)
    decor("Vigil inner arch",arch,(835,10,0),(1.46,1.46,1.3),cross,turn)
    grille=arcane.load_required(kit+"SM_DungeonWroughtIronDrainGrate")
    extent=grille.get_bounds().box_extent
    gate=decor("Vigil grate",grille,(852,10,140),(1,1,1),arcane.load_required(FOLDER+"/M_BenchmarkIron"))
    if extent.z < min(extent.x,extent.y):
        gate.set_actor_rotation(unreal.Rotator(pitch=90),True)
        gate.set_actor_scale3d(unreal.Vector(142/extent.x,124/extent.y,1))
    elif extent.y < extent.x:
        gate.set_actor_rotation(unreal.Rotator(yaw=90),True)
        gate.set_actor_scale3d(unreal.Vector(124/extent.x,1,142/extent.z))
    else:
        gate.set_actor_scale3d(unreal.Vector(1,124/extent.y,142/extent.z))
    centre,_=gate.get_actor_bounds(False)
    gate.set_actor_location(gate.get_actor_location()+unreal.Vector(852,10,148)-centre,False,True)
    brazier=arcane.load_required("/Game/WarlockStory/UI/CampaignSetup/SM_TitleBrazier")
    decor("Vigil fire basket",brazier,(88,-230,14),(.82,.82,.82))
    fire=bench.material("M_VigilFire")
    GRAPH.delete_all_material_expressions(fire)
    fire.set_editor_property("two_sided",True)
    fire.set_editor_property("blend_mode",unreal.BlendMode.BLEND_TRANSLUCENT)
    fire.set_editor_property("shading_model",unreal.MaterialShadingModel.MSM_UNLIT)
    combustion=shader(fire,{"Coords":node(fire,unreal.MaterialExpressionTextureCoordinate,-610,0),
                           "Seconds":node(fire,unreal.MaterialExpressionTime,-610,150)}, """
        float2 p=Coords;
        float height=1.-p.y;
        float noise=field.cloud(p*float2(4.,2.2)+float2(.0,Seconds*1.68));
        float heat=field.cloud(p*float2(7.,3.2)+float2(noise,Seconds*2.7));
        float plume=1.-abs(p.x-.50+.33*(noise-.5))*2.36-height*1.02;
        float f=saturate((plume+.74*(heat-.54)-.11)*2.1);
        float coverage=smoothstep(.0,.27,f)*smoothstep(.0,.15,height)*smoothstep(.0,.28,p.y);
        return float4(lerp(float3(1.85,.19,.012),float3(8.,3.32,.46),f*f),coverage);
    """)
    channels(fire,combustion,"rgb",unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    channels(fire,combustion,"a",unreal.MaterialProperty.MP_OPACITY)
    arcane.save(fire)
    plane=arcane.load_required("/Engine/BasicShapes/Plane")
    for i in range(2):
        flames=decor("Vigil flame "+str(i),plane,(88+i*3,-230,150-i*4),(.58-i*.14,.83-i*.08,1),fire)
        flames.set_actor_rotation(unreal.Rotator(roll=90,yaw=65+i*74),True)
        flames.static_mesh_component.set_cast_shadow(False)
    rng=random.Random(204)
    rubble=[arcane.load_required(kit+"SM_DungeonAshlarRubble_"+k) for k in ("Corner","Chip","Spall")]
    for i in range(80):
        x=rng.uniform(-204,400)
        y=rng.choice((-1,1))*rng.uniform(104,293)
        size=rng.uniform(.14,.95)
        if abs(x-88)<78 and abs(y)>177:
            y*=.53
        decor(f"Vigil rubble {i}",rng.choice(rubble),(x,y,0),(size,size,size),floor,rng.uniform(-180,180))
    def light(label,xyz,color,energy,radius):
        light_actor=place(label,unreal.PointLight,xyz)
        if label=="Vigil reflected rupture":
            light_actor.set_editor_property("tags",[unreal.Name("SchoolStudyBounce")])
        bulb=light_actor.get_component_by_class(unreal.PointLightComponent)
        bulb.set_mobility(unreal.ComponentMobility.MOVABLE)
        bulb.set_editor_property("light_color",unreal.Color(r=color[0],g=color[1],b=color[2],a=255))
        bulb.set_editor_property("intensity",energy)
        bulb.set_editor_property("attenuation_radius",radius)
        bulb.set_editor_property("source_radius",16.)
        bulb.set_editor_property("volumetric_scattering_intensity",.14)
    light("Local warm lantern",(88,-230,153),(255,150,79),21.,362)
    light("Cool light beyond the arch",(718,144,225),(143,173,202),23.,370)
    light("Warm grazing light for the oak door",(208,200,191),(237,178,121),6.,330)
    light("Neutral bounce toward the foreground",(-160,12,209),(153,171,189),12.,472)
    light("Vigil reflected rupture",(222,-62,98),(154,103,212),14.,268)
    light("Vigil far candle",(1020,-63,104),(255,168,95),7.,284)
    fog=scene["Restrained distance haze"].get_component_by_class(unreal.ExponentialHeightFogComponent)
    fog.set_editor_property("fog_density",.026)
    grade=scene["Benchmark exposure and bloom"]
    post=grade.get_editor_property("settings")
    for key,value in (("auto_exposure_method",unreal.AutoExposureMethod.AEM_MANUAL),
                      ("auto_exposure_apply_physical_camera_exposure",False),("auto_exposure_bias",1.17),
                      ("bloom_intensity",.45),("vignette_intensity",.47)):
        post.set_editor_property("override_"+key,True)
        post.set_editor_property(key,value)
    grade.set_editor_property("settings",post)
    for label,at,system,size in (
        ("Sustained rupture presentation sample",(231,-53,123),effect("Rupture",RIFT),(194,291)),
        ("Void Bolt moving presentation sample",(-57,-94,130),effect("Bolt",BOLT),(135,66))):
        actor=scene[label]
        actor.set_actor_location(unreal.Vector(*at),False,True)
        comp=actor.get_component_by_class(unreal.NiagaraComponent)
        comp.set_asset(system)
        comp.set_variable_vec2("User.HoldDiameter",unreal.Vector2D(*size))
    if not levels.save_current_level():
        raise RuntimeError("Could not save benchmark")


if __name__=="__main__":
    main()
