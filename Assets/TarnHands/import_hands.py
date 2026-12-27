"""Unreal commandlet. Author only the optional Tarn first-person presentation assets."""
from pathlib import Path
import sys
import unreal


SOURCE = Path(__file__).resolve().parent
sys.path.insert(0, str(SOURCE.parents[1]/'Scripts'))
import AuthorVoidStudy as study

DEST = '/Game/WarlockStory/Dev/Highland/Hands'
SURFACES = {
    'Leather': ((.084,.048,.029), .63, 0.),
    'Binding': ((.036,.019,.013), .71, 0.),
    'Thread': ((.255,.185,.092), .83, 0.),
    'Wool': ((.034,.039,.047), .93, 0.),
    'Iron': ((.119,.125,.131), .5, .76),
    'Bronze': ((.337,.198,.074), .44, .72),
}


def surface(name, rgb, rough, metallic):
    mat_name = 'M_TarnHand'+name
    path = f'{DEST}/{mat_name}'
    lib = unreal.EditorAssetLibrary
    mat = unreal.load_asset(path) if lib.does_asset_exist(path) else (
        unreal.AssetToolsHelpers.get_asset_tools().create_asset(mat_name,DEST,unreal.Material,unreal.MaterialFactoryNew()))
    graph = unreal.MaterialEditingLibrary
    graph.delete_all_material_expressions(mat)
    # UV-space micrograin stays with the hand when the player turns.
    weave = '.11*cos(uv.x*556.)*cos(uv.y*508.)' if name == 'Wool' else '0.'
    code = """
        float2 uv=Coords;
        float grain=field.n(uv*113.);
        float mottling=field.cloud(uv*5.2);
        float crease=abs(field.n(uv*float2(18.,37.)+.28*grain)-.52);
        float tint=.47+.7*mottling+.38*grain-.16*exp(-32.*crease)+""" + weave + """;
        return float4(float3""" + str(rgb) + """*tint,saturate(""" + str(rough) + """+.18*(grain-.5)+.15*(mottling-.5)));
    """
    result = study.shader(mat, {'Coords':study.node(mat,unreal.MaterialExpressionTextureCoordinate,-690,0)}, code)
    study.channels(mat,result,'rgb',unreal.MaterialProperty.MP_BASE_COLOR)
    study.channels(mat,result,'a',unreal.MaterialProperty.MP_ROUGHNESS)
    metal = study.node(mat,unreal.MaterialExpressionConstant,80,340)
    metal.set_editor_property('r',metallic)
    study.output(metal,unreal.MaterialProperty.MP_METALLIC)
    if not lib.save_loaded_asset(mat):
        raise RuntimeError(path)
    return mat


def main():
    mats = {'Tarn'+key:surface(key,*values) for key,values in SURFACES.items()}
    for part in ('Cuff','Palm','Digit','Tip','Thumb'):
        name = 'SM_Tarn'+part
        task = unreal.AssetImportTask()
        task.filename = str(SOURCE/(name+'.fbx'))
        task.destination_path = DEST
        task.destination_name = name
        task.automated = task.replace_existing = True
        opts = unreal.FbxImportUI()
        opts.import_as_skeletal = opts.import_materials = opts.import_textures = False
        opts.static_mesh_import_data.auto_generate_collision = False
        task.options = opts
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        mesh = unreal.load_asset(f'{DEST}/{name}')
        if not mesh:
            raise RuntimeError(name)
        for i,slot in enumerate(mesh.get_editor_property('static_materials')):
            mesh.set_material(i,mats[str(slot.get_editor_property('material_slot_name'))])
        if not unreal.EditorAssetLibrary.save_loaded_asset(mesh):
            raise RuntimeError(name)
        unreal.log(f'{name} extents {mesh.get_bounds().box_extent}')


if __name__ == '__main__':
    main()
