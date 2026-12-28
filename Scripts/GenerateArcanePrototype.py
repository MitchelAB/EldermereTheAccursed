"""Build source geometry and per-module FBXs with Blender's background Python."""

from math import cos, pi, sin, tau
from pathlib import Path
import sys

import bpy
from mathutils import Vector


def material(name, color):
    result = bpy.data.materials.new(name)
    result.diffuse_color = (*color, 1.0)
    return result


def bevel(obj, width):
    modifier = obj.modifiers.new("Hand-cut edges", "BEVEL")
    modifier.width = width
    modifier.segments = 2
    bpy.ops.object.modifier_apply(modifier=modifier.name)


def box(center, size, surface, edge=0.035):
    bpy.ops.mesh.primitive_cube_add(size=1, location=center)
    obj = bpy.context.object
    obj.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if edge > 0:
        bevel(obj, edge)
    obj.data.materials.append(surface)
    return obj


def link_mesh(name, vertices, faces, surface):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(surface)
    return obj


def combine(name, parts):
    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = name
    obj.data.name = f"{name}_Mesh"
    bpy.context.scene.cursor.location = (0, 0, 0)
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    return obj


def masonry(name, rows, stone, mortar):
    parts = []
    for row, count in enumerate(rows):
        offset = 0.0 if row % 2 == 0 else 0.16
        for index in range(count):
            x = -1.5 + index + offset
            parts.append(box((x, 0, 0.25 + 0.5 * row), (0.98, 0.55, 0.49),
                             stone if (row + index) % 4 else mortar))
    return combine(name, parts)


def arch(stone, trim):
    parts = []
    for side in (-1, 1):
        for row in range(5):
            width = 0.68 if row in (0, 4) else 0.52
            parts.append(box((side * 1.50, 0, 0.25 + row * 0.5), (width, 0.72, 0.49), trim if row in (0, 4) else stone))
    # An ogive uses two arcs centred on opposite springing points.
    for side in (-1, 1):
        for number in range(6):
            start = number * pi / 18 + 0.008
            end = (number + 1) * pi / 18 - 0.008
            points = [
                (side * (radius * cos(angle) - 1.5), 2.5 + radius * sin(angle))
                for radius, angle in ((2.73, start), (3.26, start), (3.26, end), (2.73, end))
            ]
            vertices = [(x, y, z) for y in (-0.37, 0.37) for x, z in points]
            faces = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
            if side == -1:
                faces = [tuple(reversed(face)) for face in faces]
            parts.append(link_mesh("Voussoir", vertices, faces, trim if number in (0, 5) else stone))
    return combine("SM_ArcaneOgive", parts)


def crystal(name, surface, height, radius):
    vertices = [(0.0, 0.0, -height * 0.45)]
    for index in range(6):
        angle = tau * index / 6
        vertices.append((radius * cos(angle), radius * sin(angle), height * (0.02 if index % 2 else -0.12)))
    vertices.append((radius * 0.26, 0.0, height * 0.55))
    faces = [(0, 1 + (i + 1) % 6, i + 1) for i in range(6)]
    faces += [(7, i + 1, 1 + (i + 1) % 6) for i in range(6)]
    return link_mesh(name, vertices, faces, surface)


def generate(output):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    stone = material("Basalt", (0.13, 0.15, 0.18))
    dark = material("Weathered", (0.08, 0.09, 0.105))
    trim = material("Trim", (0.21, 0.18, 0.16))
    metal = material("Iron", (0.18, 0.13, 0.10))
    rune = material("Rune", (0.40, 0.16, 0.57))

    modules = [
        masonry("SM_ArcaneWall", [4] * 7, stone, dark),
        masonry("SM_ArcaneRuinedWall", [4, 4, 4, 4, 3, 2, 1], stone, dark),
        combine("SM_ArcaneFloor", [
            box((x - 1.5, y - 1.5, -0.10), (0.995, 0.995, 0.20), stone if (x * 3 + y) % 5 else dark, 0.014)
            for x in range(4) for y in range(4)
        ]),
        combine("SM_ArcanePillar", [
            box((0, 0, z), (width, width, height), surface)
            for z, width, height, surface in ((0.15, 0.96, 0.30, trim), (0.35, 0.72, 0.18, stone),
                (1.77, 0.52, 2.70, stone), (3.20, 0.76, 0.18, dark), (3.39, 0.94, 0.20, trim))
        ]),
        arch(stone, trim),
        combine("SM_ArcaneAltar", [
            box((0, 0, 0.11), (1.64, 1.03, 0.22), trim),
            box((0, 0, 0.47), (1.30, 0.72, 0.52), stone),
            box((0, 0, 0.80), (1.75, 1.10, 0.17), trim),
            box((0, 0, 0.89), (0.78, 0.09, 0.022), rune, 0.008),
            box((0, 0, 0.89), (0.09, 0.73, 0.022), rune, 0.008),
        ]),
        combine("SM_ArcaneTrainingDummy", [
            box((0, 0, 0.10), (0.92, 0.76, 0.20), stone),
            box((0, 0, 0.70), (0.13, 0.13, 1.22), metal),
            box((0, 0, 1.03), (0.93, 0.16, 0.17), metal),
            box((0, 0, 1.16), (0.54, 0.27, 0.49), trim, 0.078),
            box((0, 0, 1.54), (0.27, 0.22, 0.25), metal, 0.055),
        ]),
        crystal("SM_ArcaneDebris", dark, 0.70, 0.34),
        crystal("SM_ArcaneProjectile", rune, 0.38, 0.11),
    ]

    fbx_folder = output / "FBX"
    fbx_folder.mkdir(parents=True, exist_ok=True)
    for obj in modules:
        # Blender's FBX path exports a separate, correctly oriented module from world origin.
        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.export_scene.fbx(
            filepath=str(fbx_folder / f"{obj.name}.fbx"), use_selection=True, object_types={"MESH"},
            apply_unit_scale=True, axis_forward="-Y", axis_up="Z", add_leaf_bones=False,
        )

    # Arrange the editable modules apart in the saved source scene.
    for index, obj in enumerate(modules):
        obj.location = Vector(((index % 3) * 6.0, (index // 3) * 6.0, 0.0))
    bpy.ops.wm.save_as_mainfile(filepath=str(output / "ArcanePrototype.blend"))
    print(f"ARCANE_EXPORT: {len(modules)} Blender modules and the source scene saved.")


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    generate(Path(args[0]).resolve() if args else Path(__file__).resolve().parents[1] / "Assets" / "ArcanePrototype")
