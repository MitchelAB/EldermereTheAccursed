"""UE 5.9 editor Python. Run from the Eldermere project after Stag02.py."""
from pathlib import Path
import unreal as u

D = Path(__file__).resolve().parents[1] / 'Assets' / 'Stag02'
DEST = '/Game/Stag02'
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
mel = u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')


def bring(name, skeleton=None, anim=False):
    task = u.AssetImportTask()
    task.filename = str(D / (name+'.fbx'))
    task.destination_path = DEST
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.replace_existing_settings = True
    opts = u.FbxImportUI()
    opts.set_editor_property('automated_import_should_detect_type', False)
    opts.import_materials = False
    opts.import_textures = False
    opts.import_as_skeletal = True
    opts.import_mesh = not anim
    opts.import_animations = anim
    opts.create_physics_asset = False
    if skeleton:
        opts.skeleton = skeleton
    if anim:
        opts.mesh_type_to_import = u.FBXImportType.FBXIT_ANIMATION
        opts.anim_sequence_import_data.set_editor_property('use_default_sample_rate', True)
        opts.set_editor_property('override_animation_name', name)
    else:
        opts.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH
        info = opts.skeletal_mesh_import_data
        info.set_editor_property('vertex_color_import_option', u.VertexColorImportOption.REPLACE)
        info.set_editor_property('update_skeleton_reference_pose', False)
    task.options = opts
    tools.import_asset_tasks([task])
    objs = [obj for obj in task.get_objects() if isinstance(obj, u.AnimSequence if anim else u.SkeletalMesh)]
    assert len(objs)==1, (name,task.imported_object_paths)
    asset = objs[0]
    path = DEST+'/'+name
    if asset.get_name()!=name:
        assert lib.rename_loaded_asset(asset,path)
    assert asset.get_path_name()==path+'.'+name, asset.get_path_name()
    if skeleton:
        assert asset.get_editor_property('skeleton')==skeleton, name
    return asset


# Grain follows the UVs through all poses. Warm streaks and narrow streaks of
# dry guard hair fade with distance to preserve the silhouette at normal zoom.
PIGMENT = """
struct Grain {
    float hash2(float2 p) {
        float3 h=frac(p.xyx*float3(.1031,.1030,.0973));
        h+=dot(h,h.yzx+33.33);
        return frac((h.x+h.y)*h.z);
    }
    float wash(float2 p) {
        float2 i=floor(p), f=frac(p);
        f=f*f*(3.-2.*f);
        return lerp(lerp(hash2(i),hash2(i+float2(1,0)),f.x),
                    lerp(hash2(i+float2(0,1)),hash2(i+1.),f.x),f.y);
    }
};
Grain G;
float2 p=GrainUV*ScaleUV;
float pool=G.wash(p*float2(7.,3.));
float2 coarse=float2(36.*p.x+pool,6.*p.y);
float stroke=G.wash(coarse);
float2 fine=float2(104.*p.x+2.*stroke,16.*p.y);
float bristle=G.wash(fine);
float a=saturate(1.-length(fwidth(coarse))*.34);
float b=saturate(1.-length(fwidth(fine))*.55);
float value=.80+.50*pool+a*(stroke-.5)*.59+b*(bristle-.5)*.64;
return pow(max(Dye.rgb,.001),2.2)*value;
"""


def surface(name, scale, fire=False):
    path=DEST+'/'+name
    mat=u.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,DEST,u.Material,u.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mel.set_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    def node(kind,x,y):
        return mel.create_material_expression(mat,kind,x,y)
    colour=node(u.MaterialExpressionVertexColor,-820,0)
    coord=node(u.MaterialExpressionTextureCoordinate,-820,180)
    pigment=node(u.MaterialExpressionCustom,-500,0)
    pins=[]
    for key in ('Dye','GrainUV'):
        pin=u.CustomInput()
        pin.set_editor_property('input_name',key)
        pins.append(pin)
    pigment.set_editor_property('inputs',pins)
    pigment.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    pigment.set_editor_property('code',PIGMENT.replace('ScaleUV',str(float(scale))))
    assert mel.connect_material_expressions(colour,'',pigment,'Dye')
    assert mel.connect_material_expressions(coord,'',pigment,'GrainUV')
    assert mel.connect_material_property(pigment,'',u.MaterialProperty.MP_BASE_COLOR)
    rough=node(u.MaterialExpressionConstant,-240,160)
    rough.set_editor_property('r',.48 if fire else .81)
    assert mel.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
    if fire:
        glow=node(u.MaterialExpressionMultiply,-220,300)
        glow.set_editor_property('const_b',3.)
        assert mel.connect_material_expressions(pigment,'',glow,'A')
        assert mel.connect_material_property(glow,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    assert lib.save_loaded_asset(mat,False)
    return mat


def dress(mesh,pelt,cinder):
    mats=mesh.get_editor_property('materials')
    assert len(mats)==2
    for m in mats:
        slot=str(m.get_editor_property('material_slot_name'))
        assert slot in ('Pelt','Cinder'), slot
        m.set_editor_property('material_interface',cinder if slot=='Cinder' else pelt)
    mesh.set_editor_property('materials',mats)
    assert lib.save_loaded_asset(mesh,False)


stag=bring('SK_Stag02')
skeleton=stag.get_editor_property('skeleton')
assert skeleton and lib.save_loaded_asset(skeleton,False)
cinder=surface('M_Cinder02',1,True)
dress(stag,surface('M_Stag02',1),cinder)
for key,n in dict(Idle=96,Run=18,Attack=33,Charge=33,Stomp=33,Hazard=33,Death=45).items():
    seq=bring('AN_Stag02_'+key,skeleton,True)
    duration=seq.get_play_length()
    assert abs(duration-n/30.)<.002,(key,duration)
    assert lib.save_loaded_asset(seq,False)
    u.log('STAG02 '+key+' '+str(duration))
assert lib.save_loaded_asset(skeleton,False)
original=u.load_asset('/Game/WarlockStory/Dev/Highland/Beast/SK_TarnBeast_Skeleton')
assert original
dress(bring('SK_Tarn02',original),surface('M_Tarn02',6),cinder)
u.log('STAG02 IMPORT PASS')
