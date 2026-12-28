"""Build the shared wardrobe material and import the original parts into UE 5.9."""
import json
from pathlib import Path
import unreal as u

root=Path(__file__).resolve().parents[1]/'Assets'/'People02'
dest='/Game/People02'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary

def costume_material(palette):
    name='M_Costume'
    path=dest+'/'+name
    m=u.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    mel.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
    def node(kind,x,y):return mel.create_material_expression(m,kind,x,y)
    uv=node(u.MaterialExpressionTextureCoordinate,-860,0)
    weave=node(u.MaterialExpressionTextureCoordinate,-860,180)
    weave.set_editor_property('coordinate_index',1)
    tint=node(u.MaterialExpressionVectorParameter,-860,320)
    tint.set_editor_property('parameter_name','Tint')
    tint.set_editor_property('default_value',u.LinearColor(.22,.105,.045,1))
    custom=node(u.MaterialExpressionCustom,-500,0)
    pins=dict(Pigment=uv,Weave=weave,Dye=tint)
    inputs=[]
    for key in pins:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',key)
        inputs.append(pin)
    custom.set_editor_property('inputs',inputs)
    custom.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT4)
    swatches=','.join('float3('+','.join('%.5f'%x for x in rgb)+')' for rgb in palette.values())
    code="""
struct Fleck {
    float hash(float2 p) {
        float3 h=frac(p.xyx*float3(.1031,.1030,.0973));
        h+=dot(h,h.yzx+33.33);
        return frac((h.x+h.y)*h.z);
    }
    float value(float2 p) {
        float2 i=floor(p),f=frac(p);
        f=f*f*(3.-2.*f);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                    lerp(hash(i+float2(0,1)),hash(i+1.),f.x),f.y);
    }
};
Fleck F;
static const float3 Swatch[]={SWATCHES};
int ix=clamp(int(floor(Pigment.x)),0,LAST);
float3 base=ix==0 ? Dye.rgb : Swatch[ix];
float a=F.value(Weave*14.),b=F.value(Weave*57.+a),c=F.value(Weave*166.);
float tone=clamp(2.*(1.-Pigment.y),.34,1.52);
float wear=.68+.29*a+.23*b+.12*c;
float rough=(ix==8||ix==9)?.38:((ix>=3&&ix<=7)?.63:.87);
return float4(base*tone*wear,rough+.09*(b-.5));
"""
    custom.set_editor_property('code',code.replace('SWATCHES',swatches).replace('LAST',str(len(palette)-1)))
    for key,src in pins.items():assert mel.connect_material_expressions(src,'',custom,key)
    for y,axes,prop in [(0,'rgb',u.MaterialProperty.MP_BASE_COLOR),(160,'a',u.MaterialProperty.MP_ROUGHNESS)]:
        mask=node(u.MaterialExpressionComponentMask,-240,y)
        for c in 'rgba':mask.set_editor_property(c,c in axes)
        assert mel.connect_material_expressions(custom,'',mask,'Input')
        assert mel.connect_material_property(mask,'',prop)
    mel.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    return m

def import_people():
    data=json.loads((root/'People02.json').read_text())
    assert len(data['parts'])==60
    u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
    material=costume_material(data['palette'])
    tasks=[]
    for name in data['parts']:
        task=u.AssetImportTask()
        task.filename=str(root/(name+'.fbx'))
        task.destination_path=dest
        task.automated=True
        task.replace_existing=True
        task.replace_existing_settings=True
        options=u.FbxImportUI()
        options.import_as_skeletal=False
        options.import_materials=False
        options.import_textures=False
        options.static_mesh_import_data.auto_generate_collision=False
        options.static_mesh_import_data.generate_lightmap_u_vs=False
        options.static_mesh_import_data.combine_meshes=True
        task.options=options
        tasks.append(task)
    tools.import_asset_tasks(tasks)
    for name,spec in data['parts'].items():
        mesh=u.load_asset(dest+'/'+name)
        assert mesh and mesh.get_num_sections(0)==1,name
        bounds=mesh.get_bounds()
        for axis,lo,hi in zip('xyz',spec['min'],spec['max']):
            mid=getattr(bounds.origin,axis)
            extent=getattr(bounds.box_extent,axis)
            assert abs(mid-extent-lo)<.3 and abs(mid+extent-hi)<.3,(name,axis,bounds,lo,hi)
        mesh.set_material(0,material)
        assert lib.save_loaded_asset(mesh,False)
    u.log('People02 IMPORT PASS 60 parts')

if __name__=='__main__':
    import_people()
