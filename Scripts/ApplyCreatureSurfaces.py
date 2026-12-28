"""Run after ImportStagRig and ApplyChapterMotion. Reuse material slots and original eyes."""
from pathlib import Path
import sys
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST,ROOT,load,LIB,TOOLS
from CreateVisualBenchmark import GRAPH,node,connect,output,vector,scalar

folder=DEST+'/Creature'
LIB.make_directory(folder) if not LIB.does_directory_exist(folder) else None
def texture(name,normal):
    path=folder+'/'+name
    if not LIB.does_asset_exist(path):
        task=u.AssetImportTask()
        task.filename=str(ROOT/'Assets'/'VillageKit'/(name+'.png'))
        task.destination_path=folder
        task.automated=True
        TOOLS.import_asset_tasks([task])
    t=load(path)
    t.set_editor_property('srgb',False)
    t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP if normal else u.TextureCompressionSettings.TC_MASKS)
    assert LIB.save_loaded_asset(t,False)
    return t

def surface(name,dark,light,rough,scale):
    title='M_Chapter'+name
    path=folder+'/'+title
    m=load(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(title,folder,u.Material,u.MaterialFactoryNew())
    GRAPH.delete_all_material_expressions(m)
    m.set_editor_property('used_with_skeletal_mesh',True)
    uv=node(m,u.MaterialExpressionTextureCoordinate,-580,0)
    uv.set_editor_property('u_tiling',scale)
    uv.set_editor_property('v_tiling',scale)
    for normal in (True,False):
        s=node(m,u.MaterialExpressionTextureSample,-320,500 if normal else 0)
        s.set_editor_property('texture',texture('T_'+name+('Normal' if normal else 'Mask'),normal))
        s.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        connect(uv,s,'Coordinates')
        if normal:
            output(s,u.MaterialProperty.MP_NORMAL)
    for channel,a,b,field,y in [('R',vector(m,dark,-200),vector(m,light,-60),u.MaterialProperty.MP_BASE_COLOR,0),
                                 ('G',scalar(m,rough-.12,220),scalar(m,rough+.12,350),u.MaterialProperty.MP_ROUGHNESS,300)]:
        blend=node(m,u.MaterialExpressionLinearInterpolate,300,y)
        connect(a,blend,'A')
        connect(b,blend,'B')
        connect(s,blend,'Alpha',channel)
        output(blend,field)
    output(scalar(m,.24,520),u.MaterialProperty.MP_SPECULAR)
    # First rendered load compiles the graph.
    assert LIB.save_loaded_asset(m,False)
    return m

horn=surface('Horn',(.026,.015,.009),(.204,.129,.068),.75,3.)
pelt=surface('Pelt',(.009,.005,.004),(.095,.050,.028),.84,4.)
shell=surface('Chitin',(.005,.004,.006),(.052,.032,.029),.47,3.)
for kind in ('Ram','Stag','Spider'):
    mesh=load(DEST+'/SK_'+kind)
    slots=mesh.get_editor_property('materials')
    changes={'IntroHide':shell if kind=='Spider' else pelt,'IntroKeratin':horn}
    count=0
    for i,slot in enumerate(slots):
        key=str(slot.get_editor_property('material_slot_name'))
        if key in changes:
            slot.set_editor_property('material_interface',changes[key])
            slots[i]=slot
            count+=1
    assert count>=1
    mesh.set_editor_property('materials',slots)
    assert LIB.save_loaded_asset(mesh,False)
    u.log(kind+' assigned '+str(count)+' chapter surfaces')
