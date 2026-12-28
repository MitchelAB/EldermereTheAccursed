import unreal as u
from pathlib import Path
import json,sys
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
from ValeMeshImport import load_kit
p=here.parent/'Assets'/'Road02'
specs=json.loads((p/'Kit.json').read_text())
for v in specs.values():v['min']=[]
load_kit(u,'/Game/Road02',specs,lambda k:p/('SM_'+k+'.fbx'),u.load_asset('/Game/Valemere/M_Pigment'))
u.log('ROAD02 IMPORT PASS')
