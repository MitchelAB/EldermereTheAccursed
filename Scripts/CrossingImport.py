"""UE 5.9 Python. Import only the original Crossing kit."""
import json,sys,unreal as u
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from ValeMeshImport import load_kit
root=Path(__file__).resolve().parents[1]/'Assets'/'Crossing'
load_kit(u,'/Game/Marches',json.loads((root/'Kit.json').read_text()),lambda k:root/('SM_'+k+'.fbx'),u.load_asset('/Game/Valemere/M_Pigment'))
import ValeBeyond
u.log('CROSSING IMPORT PASS')
