"""Rebuild the generated test study only. Verify the previous map in Git first."""
from pathlib import Path
import runpy
for name in ['ValeImport','ValePaint','ValeMap']:
    runpy.run_path(str(Path(__file__).with_name(name+'.py')))
