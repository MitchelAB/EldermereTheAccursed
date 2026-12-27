"""Author the walkable non-canon pass. Run after the Blender generators."""
from pathlib import Path
import sys
import random
import unreal

sys.path.insert(0,str(Path(__file__).resolve().parent))
from HighlandProfile import SEED, route, surface
from AuthorVoidStudy import shader, channels
from CreateVisualBenchmark import node, GRAPH, FOLDER as BENCH, arcane

ROOT=Path(__file__).resolve().parents[1]
DEST="/Game/WarlockStory/Dev/Highland"
MAP=DEST+"/L_HighlandWalk"
TOOLS=unreal.AssetToolsHelpers.get_asset_tools()
LIB=unreal.EditorAssetLibrary
STUDIES="/Game/WarlockStory/Dev/Dungeon/Studies/"
load=arcane.load_required


def imported(folder, name, solid=False):
    path=DEST+"/"+name
    if not LIB.does_asset_exist(path):
        task=unreal.AssetImportTask()
        task.filename=str(ROOT/"Assets"/folder/(name+".fbx"))
        task.destination_path=DEST
        task.automated=True
        options=unreal.FbxImportUI()
        options.import_as_skeletal=False
        options.import_materials=False
        options.import_textures=False
        options.static_mesh_import_data.auto_generate_collision=False
        options.static_mesh_import_data.generate_lightmap_u_vs=False
        task.options=options
        TOOLS.import_asset_tasks([task])
    mesh=load(path)
    if solid:
        setup=mesh.get_editor_property("body_setup")
        setup.set_editor_property("collision_trace_flag",unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    if not LIB.save_loaded_asset(mesh,only_if_is_dirty=False):
        raise RuntimeError(name)
    unreal.log(f"Highland imported {name} {mesh.get_bounds()}")
    return mesh


def surface_material(key,code,twosided=False,sky=False):
    name="M_Highland"+key
    path=DEST+"/"+name
    mat=load(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(name,DEST,unreal.Material,unreal.MaterialFactoryNew())
    GRAPH.delete_all_material_expressions(mat)
    mat.set_editor_property("two_sided",twosided)
    if sky:
        mat.set_editor_property("shading_model",unreal.MaterialShadingModel.MSM_UNLIT)
        mat.set_editor_property("is_sky",True)
    data={"WorldP":node(mat,unreal.MaterialExpressionWorldPosition,-590,0)}
    result=shader(mat,data,"float3 m=WorldP.xyz*.01;\n"+code)
    channels(mat,result,"rgb",unreal.MaterialProperty.MP_EMISSIVE_COLOR if sky else unreal.MaterialProperty.MP_BASE_COLOR)
    if not sky:
        channels(mat,result,"a",unreal.MaterialProperty.MP_ROUGHNESS)
    arcane.save(mat)
    return mat


GROUND="""
float2 uv=m.xy;
float t=uv.x+112.;
float lane=abs(uv.y-(10.*sin(t*.052)-4.*sin(t*.114)));
float grain=field.n(uv*63.);
float dirt=field.cloud(uv*2.1);
float chips=field.cloud(uv*15.);
float patches=field.cloud(uv*.38);
float way=1.-smoothstep(1.68,3.8,lane+1.2*(dirt-.5)+2.15*(patches-.5));
float water=smoothstep(.48,.64,dirt*.36+patches*.64)*way;
float tread=1.-smoothstep(.07,.30,abs(lane-.83+(dirt-.5)*.28));
float3 soil=lerp(float3(.057,.045,.031),float3(.23,.179,.113),dirt)*(.83-.27*tread);
float3 peat=lerp(float3(.023,.027,.022),float3(.122,.115,.056),smoothstep(.29,.68,patches));
float3 colour=lerp(peat,soil,way);
float shale=smoothstep(.54,.7,chips)*smoothstep(.38,.6,grain);
colour=lerp(colour,float3(.24,.229,.211),shale)*(.29+.91*chips+.45*grain);
return float4(colour*(1.-.64*water),lerp(.83,.23,water));
"""
STONE="""
float2 p=float2(m.x+.71*m.y,m.z+.16*m.x-.05*m.y);
float stain=field.cloud(p*float2(.7,.22));
float grain=field.cloud(p*5.3);
float veins=abs(frac(p.y*2.7+.55*stain+.25*grain)-.5);
float3 slate=lerp(float3(.036,.039,.045),float3(.21,.207,.192),stain*.68+grain*.32);
return float4(slate*(.56+.76*grain)*(.74+.26*smoothstep(.0,.09,veins)),.5+.34*stain);
"""
PEAKS="""
float2 p=float2(m.x+m.y*.77,m.z*.43+.2*m.x);
float flecks=field.cloud(p*.107);
float ice=smoothstep(98.,215.,m.z+210.*(flecks-.53));
return float4(lerp(float3(.095,.103,.116)*(.48+flecks),float3(.48,.5,.52),ice),.77);
"""
SKY="""
float3 view=normalize(m);
float2 st=view.xy/(max(.0,view.z)+.13);
float storm=field.cloud(st*float2(1.7,1.25)+3.);
float billows=field.cloud(st*5.+storm);
float haze=1.-smoothstep(.0,.57,view.z);
float cloud=smoothstep(.24,.75,storm*.71+billows*.29);
float sunlight=pow(saturate(dot(view,normalize(float3(1.,-.28,.17)))),12.);
float3 sky=lerp(float3(.093,.137,.182),float3(.62,.599,.537),haze);
sky+=float3(.87,.49,.22)*sunlight;
sky*=.27+1.45*cloud;
sky+=float3(.31,.24,.18)*smoothstep(.51,.59,billows)*sunlight;
return float4(sky,1.);
"""


def main():
    rng=random.Random(SEED)
    levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    meshes={key:imported(folder,"SM_"+key,solid) for key,folder,solid in (
        ("HighlandBasin","HighlandTerrain",True),("HighlandSkyline","HighlandTerrain",False),
        ("HighlandSedge","HighlandTerrain",False),("WindOakA","HighlandTrees",True),
        ("WindOakB","HighlandTrees",True),("SlateCrag","HighlandRock",True),("SlateOutcrop","HighlandRock",True))}
    ground=surface_material("Road",GROUND)
    slate=surface_material("Slate",STONE)
    if (ROOT/"Assets"/"HighlandRock"/"Surface"/"Slate_NormalDX.png").exists():
        from HighlandSlate import slate as apply_slate
        apply_slate()
    peak=surface_material("Peaks",PEAKS)
    sky=surface_material("Clouds",SKY,True,True)
    bark=surface_material("Bark","""
        float2 p=float2(m.x+m.y*.76,m.z*.16);
        float n=field.cloud(p*8.+field.n(p*2.));
        return float4(float3(.117,.081,.053)*(.13+1.34*n*n),.86);
    """)
    grass=surface_material("Sedge","""
        float q=field.n(m.xy*3.6)+.27*field.n(m.xy*28.);
        return float4(lerp(float3(.029,.028,.012),float3(.27,.204,.096),q*.8),.85);
    """,True)
    if not (levels.load_level(MAP) if LIB.does_asset_exist(MAP) else levels.new_level(MAP)):
        raise RuntimeError("Terrain map unavailable")
    placed={a.get_actor_label():a for a in actors.get_all_level_actors()}

    def place(kind,label,xyz,yaw=0,pitch=0):
        pos=unreal.Vector(*(100*v for v in xyz))
        rot=unreal.Rotator(yaw=yaw,pitch=pitch)
        obj=placed.get(label)
        if obj:
            obj.set_actor_location(pos,False,True)
            obj.set_actor_rotation(rot,True)
        else:
            obj=actors.spawn_actor_from_class(kind,pos,rot)
            obj.set_actor_label(label)
        return obj

    def prop(label,model,xyz,mat=None,scale=1.,yaw=0,solid=False,shadow=True):
        obj=place(unreal.StaticMeshActor,label,xyz,yaw)
        comp=obj.static_mesh_component
        comp.set_static_mesh(model)
        comp.set_collision_profile_name("BlockAll" if solid else "NoCollision")
        comp.set_cast_shadow(shadow)
        if mat:
            for slot in range(comp.get_num_materials()):
                comp.set_material(slot,mat)
        obj.set_actor_scale3d(unreal.Vector(*(scale if isinstance(scale,tuple) else [scale]*3)))
        return obj

    prop("Pass surface",meshes["HighlandBasin"],(0,0,0),ground,solid=True)
    prop("Background ranges",meshes["HighlandSkyline"],(0,0,0),peak,scale=(1.14,1.14,.58),shadow=False)
    prop("Outer escarpment",meshes["HighlandSkyline"],(0,0,-30),peak,scale=(1.44,1.44,.91),yaw=26,shadow=False)
    prop("Roadside rushes",meshes["HighlandSedge"],(0,0,0),grass,shadow=False)
    prop("Storm vault",load("/Engine/BasicShapes/Sphere"),(0,0,0),sky,4200,shadow=False)
    place(unreal.PlayerStart,"Pass approach",(-112,0,1.42),4,3)
    cube=load("/Engine/BasicShapes/Cube")
    for k in (-1,1):
        for axis in (0,1):
            wall=prop(f"Study boundary {k} {axis}",cube,(k*150 if axis==0 else 0,k*150 if axis==1 else 0,46),
                      scale=(1,303,158) if axis==0 else (303,1,158),solid=True,shadow=False)
            wall.set_actor_hidden_in_game(True)
    for i in range(164):
        x=rng.uniform(-134,132)
        y=route(x)+rng.choice((-1,1))*rng.uniform(6,64)
        s=rng.uniform(.57,1.3)
        for gate_x in (-89,-18,59,109):
            if abs(x-gate_x) < 9 and abs(y-route(gate_x)) < 17:
                y += 14 if y > route(gate_x) else -14
        prop(f"Oak {i}",meshes["WindOakA" if i%2 else "WindOakB"],(x,y,surface(x,y)-.32),bark,s,rng.uniform(0,360),True)
    for i in range(142):
        x=rng.uniform(-134,137)
        sign=rng.choice((-1,1))
        s=rng.uniform(.66,2.6)
        y=route(x)+sign*(11+8*s+rng.uniform(0,49))
        prop(f"Bedrock {i}",meshes["SlateCrag"],(x,y,surface(x,y)-1.9*s),slate,
             (s,s,s*rng.uniform(.65,1.56)),rng.uniform(-53,53),True)
    for i in range(158):
        x=rng.uniform(-129,132)
        s=rng.uniform(.16,1.46)
        y=route(x)+rng.choice((-1,1))*(2.85+3.2*s+rng.uniform(0,9))
        prop(f"Outcrop {i}",meshes["SlateOutcrop"],(x,y,surface(x,y)-.46*s),slate,
             (s,s,s*rng.uniform(.52,1.44)),rng.uniform(-130,130),True)

    # Short clusters of loose shale on the verges, out of the central walking lane.
    verge=random.Random(914)
    for i in range(180):
        x=verge.uniform(-121,121)
        y=route(x)+verge.choice((-1,1))*verge.uniform(1.7,3.65)
        size=verge.uniform(.021,.126)
        prop(f"Shale {i}",meshes["SlateOutcrop"],(x,y,surface(x,y)-size*.58),slate,
             (size,size*.83,size*.62),verge.uniform(-180,180),shadow=False)
    masonry=load(BENCH+"/M_VigilCross")
    paving=load(BENCH+"/M_VigilFloor")
    spire=load(STUDIES+"SM_EverlightSpire")
    amber=load("/Game/WarlockStory/Campaign/Opening/M_EverlightAmber")
    iron=load(STUDIES+"M_GraveShadow")
    for i,(cx,cy,s) in enumerate(((8,-28,1.2),(76,43,1.85),(113,-24,1.42),(-108,56,.94))):
        z=surface(cx,cy)
        for j,(dx,dy,q) in enumerate(((0,0,1.0),(3.2,5.3,.72),(3,-5,.68),(8.4,.9,.86))):
            x,y=cx+dx*s,cy+dy*s
            obj=prop(f"Watch silhouette {i} {j}",spire,(x,y,min(z,surface(x,y))-1),None,s*q,22.5)
            comp=obj.static_mesh_component
            for k,slot in enumerate(comp.get_material_slot_names()):
                comp.set_material(k,{"Ashlar":masonry,"Slate":iron,"Glass":amber}[str(slot)])
            prop(f"Tower footing {i} {j}",cube,(x,y,surface(x,y)+2*s*q),masonry,(4.55*s*q,4.55*s*q,10*s*q),solid=True)
    arch=load(STUDIES+"SM_DungeonDoorwayStudy")
    turn=90 if arch.get_bounds().box_extent.x>arch.get_bounds().box_extent.y else 0
    wall=load("/Game/WarlockStory/Dev/ArcaneKit/SM_ArcaneRuinedWall")
    brazier=load("/Game/WarlockStory/UI/CampaignSetup/SM_TitleBrazier")
    flame=load(BENCH+"/M_VigilFire")
    plane=load("/Engine/BasicShapes/Plane")
    for i,x in enumerate((-89,-18,59,109)):
        y=route(x)
        z=surface(x,y)
        prop(f"Road arch {i}",arch,(x,y,z-.49),masonry,(2.15,2.15,2.1),turn)
        for sign in (-1,1):
            for j in range(3):
                b=y+sign*(4.4+j*3.8)
                prop(f"Broken curtain {i} {j} {sign}",wall,(x,b,surface(x,b)-.7),masonry,
                     (1.12,2.25,rng.uniform(.92,2.02)),90)
            b=y+sign*3.48
            prop(f"Abutment {i} {sign}",cube,(x,b,z+1.35),masonry,(1.64,1.21,4.65),solid=True)
            prop(f"Coping {i} {sign}",cube,(x,b,z+3.68),paving,(1.85,1.42,.28))
            bx=x-1.85
            by=y+sign*2.51
            bz=surface(bx,by)
            prop(f"Fire basket {i} {sign}",brazier,(bx,by,bz))
            for j in range(2):
                fire=prop(f"Fire {i} {sign} {j}",plane,(bx,by,bz+1.66),flame,(.74,.97,1),shadow=False)
                fire.set_actor_rotation(unreal.Rotator(roll=90,yaw=67+j*73),True)
            light=place(unreal.PointLight,f"Coals {i} {sign}",(bx,by,bz+1.71)).get_component_by_class(unreal.PointLightComponent)
            light.set_mobility(unreal.ComponentMobility.MOVABLE)
            light.set_editor_property("intensity",42.)
            light.set_editor_property("attenuation_radius",520.)
            light.set_editor_property("light_color",unreal.Color(r=255,g=144,b=57,a=255))
            light.set_editor_property("cast_shadows",False)

    for label,yaw,pitch,energy,tint,shadows in (
        ("Winter sun",164,-14,4.3,(255,207,154),True),
        ("Cloud fill",-32,-59,1.6,(173,193,224),False)):
        sun=place(unreal.DirectionalLight,label,(0,0,148),yaw,pitch).get_component_by_class(unreal.DirectionalLightComponent)
        sun.set_mobility(unreal.ComponentMobility.MOVABLE)
        sun.set_editor_property("intensity",energy)
        sun.set_editor_property("cast_shadows",shadows)
        sun.set_editor_property("light_color",unreal.Color(r=tint[0],g=tint[1],b=tint[2],a=255))
        sun.set_editor_property("forward_shading_priority",int(shadows))
    fog=place(unreal.ExponentialHeightFog,"Mist",(0,0,-2)).get_component_by_class(unreal.ExponentialHeightFogComponent)
    fog.set_editor_property("fog_density",.031)
    fog.set_editor_property("fog_height_falloff",.082)
    fog.set_editor_property("fog_inscattering_luminance",unreal.LinearColor(.24,.265,.29,1))
    fog.set_editor_property("fog_cutoff_distance",130000.)
    fog.set_volumetric_fog(True)
    grade=place(unreal.PostProcessVolume,"Pass grade",(0,0,0))
    grade.set_editor_property("unbound",True)
    post=grade.get_editor_property("settings")
    for k,v in (("auto_exposure_method",unreal.AutoExposureMethod.AEM_MANUAL),
                ("auto_exposure_apply_physical_camera_exposure",False),("auto_exposure_bias",.54),
                ("color_saturation",unreal.Vector4(.94,.95,.95,.86)),
                ("motion_blur_amount",0.),("vignette_intensity",.43),("bloom_intensity",.39)):
        post.set_editor_property("override_"+k,True)
        post.set_editor_property(k,v)
    grade.set_editor_property("settings",post)
    if not levels.save_current_level():
        raise RuntimeError("Could not save highland walk")
    unreal.log("Saved standalone highland terrain walk")


if __name__=="__main__":
    main()
