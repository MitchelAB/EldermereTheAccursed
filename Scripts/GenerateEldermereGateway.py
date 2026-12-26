"""Generate a reusable stone gateway in Blender's background mode."""

from math import cos, pi, sin
from pathlib import Path
import sys

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from GenerateArcanePrototype import arch, box, combine, material

OUTPUT = Path(__file__).resolve().parents[1] / "Assets" / "GatewayPrototype"


def build_gateway():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    stone = material("GatewayBasalt", (0.15, 0.15, 0.17))
    trim = material("GatewayTrim", (0.20, 0.18, 0.16))
    parts = [arch(stone, trim)]
    for side in (-1, 1):
        for height, depth in ((0.11, 1.20), (0.31, 1.02), (2.31, 0.86)):
            parts.append(box((side * 1.50, 0, height), (0.90, depth, 0.20), trim, 0.045))
        for angle in (-pi / 6, 0.0, pi / 6):
            accent = box((side * (1.49 + 0.15 * sin(angle)), -0.38, 1.5 + 0.33 * cos(angle)),
                         (0.06, 0.03, 0.25), trim, 0.012)
            accent.rotation_euler.y = angle
            parts.append(accent)
    parts.append(box((0, 0, 4.88), (0.37, 0.75, 0.65), trim, 0.11))
    combine("SM_EldermereGateway", parts)
    OUTPUT.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(OUTPUT / "EldermereGateway.blend"))
    bpy.ops.export_scene.fbx(filepath=str(OUTPUT / "SM_EldermereGateway.fbx"),
                            use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
                            axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")


if __name__ == "__main__":
    build_gateway()
