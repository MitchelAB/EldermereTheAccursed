"""Reimport the Valemere library and terrain shader without touching the authored level."""
from pathlib import Path
import runpy
import unreal as u
folder=Path(__file__).resolve().parent
level=folder.parent/'Content'/'Valemere'/'L_ValemereStudy.umap'
previous=level.read_bytes()
for step in ['ValeImport','ValePaint']:
    runpy.run_path(str(folder/(step+'.py')))
assert previous==level.read_bytes()
u.log('VALE REFRESH PASS')
