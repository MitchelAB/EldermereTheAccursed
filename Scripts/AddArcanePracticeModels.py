"""Append original practice targets and summon meshes to the existing Blender kit."""

from math import cos, sin, tau
from pathlib import Path
import sys

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from GenerateArcanePrototype import box, combine, crystal

KIT = Path(__file__).resolve().parents[1] / "Assets" / "ArcanePrototype"


def material(name, color):
    surface = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    surface.diffuse_color = (*color, 1.0)
    return surface


def sphere(center, size, surface):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=0.5, location=center)
    obj = bpy.context.object
    obj.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(surface)
    return obj


def disk(center, radius, depth, surface):
    bpy.ops.mesh.primitive_cylinder_add(vertices=24, radius=radius, depth=depth,
                                       location=center, rotation=(0.0, tau / 4, 0.0))
    obj = bpy.context.object
    obj.data.materials.append(surface)
    return obj


def build(name, parts):
    module = bpy.data.objects.get(name)
    if module is None:
        module = combine(name, parts())
    bpy.ops.object.select_all(action="DESELECT")
    module.select_set(True)
    bpy.context.view_layer.objects.active = module
    bpy.ops.export_scene.fbx(filepath=str(KIT / "FBX" / f"{name}.fbx"), use_selection=True,
                            object_types={"MESH"}, apply_unit_scale=True, axis_forward="-Y", axis_up="Z",
                            add_leaf_bones=False)
    return module


def main():
    timber = material("PracticeTimber", (0.17, 0.085, 0.039))
    straw = material("PracticeCanvas", (0.39, 0.25, 0.14))
    iron = material("Iron", (0.18, 0.13, 0.10))
    bone = material("PracticeBone", (0.51, 0.46, 0.34))
    ember = material("PracticeBlood", (0.43, 0.032, 0.047))
    dark = material("PracticeObsidian", (0.11, 0.028, 0.038))

    def target(armored):
        parts = [
            box((0, 0, 0.09), (0.92, 0.78, 0.18), iron),
            box((0, 0, 0.80), (0.17, 0.16, 1.42), timber),
            box((0, 0, 1.20), (0.15, 1.1, 0.12), timber),
            sphere((0.03, 0, 1.57), (0.33, 0.33, 0.39), iron if armored else straw),
        ]
        if armored:
            parts.append(box((0.08, 0, 1.14), (0.31, 0.67, 0.56), iron, edge=0.09))
        else:
            parts.extend([disk((0.12, 0, 1.10), 0.39, 0.18, straw),
                          disk((0.216, 0, 1.10), 0.24, 0.018, timber),
                          disk((0.23, 0, 1.10), 0.105, 0.016, ember)])
        return parts

    def undead():
        parts = [sphere((0, 0, 1.26), (0.31, 0.29, 0.33), bone),
                 box((0.06, 0, 1.13), (0.15, 0.23, 0.09), bone),
                 box((-0.055, 0, 0.75), (0.11, 0.11, 0.78), bone),
                 box((-0.025, 0, 0.54), (0.20, 0.31, 0.14), bone)]
        for side in (-1, 1):
            parts.extend([sphere((0.138, side * 0.061, 1.30), (0.072, 0.076, 0.07), iron),
                          sphere((0, side * 0.27, 0.80), (0.11, 0.105, 0.57), bone),
                          sphere((0, side * 0.12, 0.28), (0.13, 0.12, 0.50), bone),
                          box((0.062, side * 0.12, 0.045), (0.24, 0.12, 0.09), bone)])
        for index in range(4):
            z = 0.67 + index * 0.09
            for segment in range(8):
                angle = tau * segment / 8
                part = sphere((0.10 * cos(angle), 0.19 * sin(angle), z), (0.12, 0.09, 0.055), bone)
                part.rotation_euler.z = angle + tau / 4
                parts.append(part)
        return parts

    def construct():
        parts = []
        for height, size, radius, x, y, surface in (
            (0.99, 0.64, 0.31, 0, 0, dark), (1.38, 0.37, 0.16, 0.05, 0, ember),
            (0.92, 0.43, 0.12, 0.13, 0, ember),
            (0.30, 0.61, 0.15, 0, -0.16, dark), (0.30, 0.61, 0.15, 0, 0.16, dark),
            (0.85, 0.62, 0.15, 0.03, -0.31, ember), (0.85, 0.62, 0.15, 0.03, 0.31, ember),
        ):
            part = crystal("Blood shard", surface, size, radius)
            part.location = (x, y, height)
            parts.append(part)
        return parts

    for index, (name, parts) in enumerate((
        ("SM_ArcaneStrawTarget", lambda: target(False)),
        ("SM_ArcaneArmoredTarget", lambda: target(True)),
        ("SM_ArcaneUndeadServant", undead),
        ("SM_ArcaneBloodConstruct", construct),
    )):
        obj = build(name, parts)
        if obj:
            obj.location = (4.0 * index, 20.0, 0.0)
    bpy.ops.wm.save_as_mainfile(filepath=str(KIT / "ArcanePrototype.blend"))
    print("ARCANE_PRACTICE_MODELS: straw target, armored target, undead and Blood construct.")


if __name__ == "__main__":
    main()
