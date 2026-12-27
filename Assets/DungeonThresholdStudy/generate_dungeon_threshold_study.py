"""Generate the original reversible WarlockStory dungeon threshold variants.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Travel is along +X, with sill width along Y. The pivot marks the centre at
the base of the bedding face. Both versions share the same seating footprint.
"""

from importlib.util import module_from_spec, spec_from_file_location
from math import exp, sin
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "DungeonThresholdStudy.blend"
NAMES = ("SM_DungeonThreshold_Worn", "SM_DungeonThreshold_Chipped")
HELPERS_PATH = ROOT.parent / "DungeonDoorwayStudy" / "generate_dungeon_doorway_study.py"
HELPERS_SPEC = spec_from_file_location("doorway_study", HELPERS_PATH)
masonry = module_from_spec(HELPERS_SPEC)
sys.dont_write_bytecode = True
HELPERS_SPEC.loader.exec_module(masonry)

DEPTH = 0.518
WIDTH = 1.39
THICKNESS = 0.106
ROWS = (-0.259, -0.243, -0.200, -0.125, 0.0, 0.125, 0.210, 0.251, 0.259)
COLUMNS = (-0.695, -0.660, -0.47, -0.35, -0.27, -0.12, 0.04, 0.14, 0.26,
           0.34, 0.376, 0.408, 0.47, 0.62, 0.66, 0.695)


def depression(x, y):
    repeated_footfall = exp(-((y + 0.06 + 0.34 * x) / 0.295) ** 2)
    softer_patch = exp(-((y - 0.18 + 0.2 * x) / 0.205) ** 2)
    end_rounding = (abs(x) / (DEPTH / 2)) ** 5
    return (0.015 * repeated_footfall + 0.004 * softer_patch) * (0.78 + 0.22 * end_rounding) + 0.007 * end_rounding


def threshold(name, chipped, materials):
    """Keep the bed square and concentrate all breakage on the exposed nosing."""
    vertices = []
    faces = []
    groups = []
    row_width = len(COLUMNS)
    for row, x in enumerate(ROWS):
        for col, y in enumerate(COLUMNS):
            relief = THICKNESS - depression(x, y) + 0.0012 * sin(59 * x + 29 * y)
            # A single compact nose fracture recedes and lowers the weather face.
            dent = (0.012, 0.025, 0.020) if chipped and col == 10 else (0.007, 0.016, 0.014)
            affected = chipped and col in (9, 10, 11) and row < 3
            if affected:
                x_offset = dent[0] if row == 0 else (dent[0] * 0.42 if row == 1 else 0.0)
                relief -= dent[1] if row == 0 else (dent[2] if row == 1 else 0.003)
                vertices.append((x + x_offset, y, relief))
            else:
                vertices.append((x, y, relief))

    def face(indices, material):
        faces.append(indices)
        groups.append(material)

    for row in range(len(ROWS) - 1):
        for col in range(row_width - 1):
            a = row * row_width + col
            b = a + row_width
            cracked = chipped and row < 2 and 8 <= col <= 11
            # Choose the triangulation here so the split stays stable in Unreal.
            face((a, b, b + 1), int(cracked and col != 8))
            face((a, b + 1, a + 1), int(cracked and col == 10))

    boundary = list(range(row_width))
    boundary.extend(row * row_width + row_width - 1 for row in range(1, len(ROWS)))
    boundary.extend((len(ROWS) - 1) * row_width + col for col in range(row_width - 2, -1, -1))
    boundary.extend(row * row_width for row in range(len(ROWS) - 2, 0, -1))
    first_mid = len(vertices)
    for index in boundary:
        row, col = divmod(index, row_width)
        x, y = ROWS[row], COLUMNS[col]
        offset = vertices[index][0] - x
        vertices.append((x + offset * 0.35, y, min(0.029, vertices[index][2] - 0.022)))
    first_bottom = len(vertices)
    vertices.extend((ROWS[index // row_width], COLUMNS[index % row_width], 0) for index in boundary)
    for index, upper in enumerate(boundary):
        following = (index + 1) % len(boundary)
        neighbor = boundary[following]
        face((upper, neighbor, first_mid + following, first_mid + index),
             int(chipped and 8 <= upper <= 11 and 9 <= neighbor <= 12))
        face((first_mid + index, first_mid + following, first_bottom + following, first_bottom + index), 0)
    face(tuple(range(first_bottom, len(vertices))), 0)

    obj = masonry.mesh(name, vertices, faces, materials, groups)
    bpy.context.view_layer.objects.active = obj
    bevel = obj.modifiers.new("Worn dressed edges", "BEVEL")
    bevel.width = 0.0029
    bevel.segments = 1
    bevel.limit_method = "ANGLE"
    bevel.angle_limit = 0.58
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    obj = masonry.finalize(name, [obj])
    for polygon in obj.data.polygons:
        polygon.use_smooth = polygon.normal.z > 0.86 and polygon.material_index == 0
    obj["installation"] = "Seat 0.106 m below adjacent finish floor; +X crossing; 1.39 m span fits beneath a 1.32 m clear doorway"
    return obj


def preview(scene):
    bpy.ops.mesh.primitive_plane_add(size=20)
    floor = masonry.material("Review background", (0.052, 0.058, 0.064), (0.052, 0.058, 0.064), 0.90)
    bpy.context.object.data.materials.append(floor)
    target = Vector((-0.03, 0.0, 0.05))
    bpy.ops.object.camera_add(location=(-2.2, -2.05, 1.82))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 2.05
    scene.camera = camera
    for location, power, width, color in (
        ((-0.79, -1.0, 1.03), 104, 0.6, (1.0, 0.90, 0.77)),
        ((0.96, 1.2, 0.73), 115, 0.8, (0.75, 0.86, 1.0)),
        ((-0.31, 0.96, 1.14), 52, 0.75, (0.91, 0.95, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, width, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Threshold review environment")
    scene.world.color = (0.10, 0.11, 0.12)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 23
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1040, 810
    scene.render.filepath = str(ROOT / "DungeonThresholdStudy.png")
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    ashlar = masonry.material("DoorwayStudy_Ashlar", (0.105, 0.110, 0.107), (0.30, 0.297, 0.274), 0.82, 33)
    fracture = masonry.material("DoorwayStudy_FreshFracture", (0.14, 0.141, 0.128), (0.385, 0.359, 0.304), 0.86, 53)
    collection = bpy.data.collections.new("Interchangeable limestone thresholds")
    scene.collection.children.link(collection)
    variants = [threshold(NAMES[0], False, [ashlar]), threshold(NAMES[1], True, [ashlar, fracture])]
    for obj, position in zip(variants, (0.386, -0.386)):
        for owner in tuple(obj.users_collection):
            owner.objects.unlink(obj)
        collection.objects.link(obj)
        obj.location.x = position
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    paths = []
    for obj in variants:
        placement = obj.location.x
        bpy.ops.object.select_all(action="DESELECT")
        obj.location.x = 0
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        path = ROOT / f"{obj.name}.fbx"
        bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                                 apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                                 axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
        obj.location.x = placement
        paths.append(path)
    if "--preview" in sys.argv:
        preview(scene)
    return paths


def verify(paths):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert len(bpy.data.collections["Interchangeable limestone thresholds"].objects) == 2
    for path, slot_count in zip(paths, (1, 2)):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(path))
        obj = bpy.data.objects[path.stem]
        assert len(bpy.context.scene.objects) == 1
        assert len(obj.data.materials) == slot_count
        assert {face.material_index for face in obj.data.polygons} == set(range(slot_count))
        assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
        assert all(-1e-5 <= value <= 1.00001 for loop in obj.data.uv_layers["UV1"].data for value in loop.uv)
        assert obj.matrix_world.translation.length < 1e-5
        points = [obj.matrix_world @ vertex.co for vertex in obj.data.vertices]
        assert abs(min(point.z for point in points)) < 1e-5
        assert abs(obj.dimensions.x - DEPTH) < 0.0002 and abs(obj.dimensions.y - WIDTH) < 0.0002
        assert 0.104 <= obj.dimensions.z <= 0.109
        worn = max(point.z for point in points if abs(point.y) < 0.14 and abs(point.x) < 0.16)
        assert obj.dimensions.z - worn > 0.009
        obj.data.calc_loop_triangles()
        count = len(obj.data.loop_triangles)
        assert count < 800, count
        print(f"VERIFIED {path.name}: {tuple(round(v, 4) for v in obj.dimensions)} m; {count} triangles; worn bed, base pivot, UV0/UV1, {slot_count} material slots")


if __name__ == "__main__":
    verify(build())
