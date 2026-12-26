"""Update the arena spell content and import the Blender practice models."""

from pathlib import Path
import runpy

for script in (
    "CreateAncientEntityDefinitions.py",
    "CreateArenaSpellbook.py",
    "CreateArcaneNiagaraEffects.py",
    "ImportArcanePracticeModels.py",
):
    runpy.run_path(str(Path(__file__).with_name(script)), run_name="__main__")
