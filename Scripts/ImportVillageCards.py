"""Import original project captures. The UMG brush frames the scenery above the HUD."""
from pathlib import Path
import unreal as u
root=Path(__file__).resolve().parents[1]
folder='/Game/WarlockStory/UI/CampaignSetup'
for village in ('Briarhaven','Stonebrook','Mistwood'):
    name='T_Origin_'+village
    task=u.AssetImportTask()
    task.filename=str(root/'Assets'/'VillageKit'/(name+'.png'))
    task.destination_path=folder
    task.automated=True
    path=folder+'/'+name
    if not u.EditorAssetLibrary.does_asset_exist(path):
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset=u.EditorAssetLibrary.load_asset(path)
    asset.set_editor_property('max_texture_size',1024)
    asset.set_editor_property('never_stream',True)
    assert u.EditorAssetLibrary.save_loaded_asset(asset,False)
    u.log('Origin verified '+village)
