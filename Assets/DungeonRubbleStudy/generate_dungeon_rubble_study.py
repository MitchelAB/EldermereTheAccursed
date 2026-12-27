"""Create three original ashlar rubble fragments and verify their static FBXs.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Each fragment has its own export and a floor-height pivot at the footprint centre.
"""

from importlib.util import module_from_spec, spec_from_file_location
from mathutils import Vector
from pathlib import Path
import sys

import bpy


ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "DungeonRubbleStudy.blend"
HELPERS_PATH = ROOT.parent / "DungeonDoorwayStudy" / "generate_dungeon_doorway_study.py"
HELPERS_SPEC = spec_from_file_location("doorway_study", HELPERS_PATH)
masonry = module_from_spec(HELPERS_SPEC)
sys.dont_write_bytecode = True
HELPERS_SPEC.loader.exec_module(masonry)

SPECS = (
    ("SM_DungeonAshlarRubble_Corner", (0.56, 0.36, 0.223), (0.0, 0.0, 0.0), (
        [(-0.275, -0.174, 0.0), (0.253, -0.176, 0.0), (0.277, -0.084, 0.018),
         (0.189, 0.005, 0.010), (0.202, 0.116, 0.006), (0.088, 0.181, 0.0), (-0.273, 0.179, 0.0)],
        [(-0.281, -0.177, 0.108), (0.27, -0.177, 0.114), (0.251, -0.079, 0.123),
         (0.232, 0.021, 0.087), (0.176, 0.134, 0.126), (0.061, 0.185, 0.123), (-0.279, 0.182, 0.101)],
        [(-0.28, -0.173, 0.221), (0.248, -0.176, 0.223), (0.215, -0.061, 0.187),
         (0.185, -0.003, 0.223), (0.126, 0.118, 0.205), (0.042, 0.184, 0.219), (-0.274, 0.183, 0.221)],
    ), (1, 2, 3, 4)),
    ("SM_DungeonAshlarRubble_Spall", (0.35, 0.247, 0.163), (0.37, -0.25, -0.40), (
        [(-0.179, -0.075, 0.012), (-0.086, -0.128, 0.0), (0.168, -0.117, 0.0),
         (0.158, 0.044, 0.0), (0.047, 0.117, 0.004), (-0.135, 0.078, 0.002)],
        [(-0.159, -0.086, 0.076), (-0.103, -0.125, 0.064), (0.167, -0.117, 0.093),
         (0.163, 0.037, 0.091), (0.061, 0.094, 0.085), (-0.119, 0.075, 0.041)],
        [(-0.122, -0.050, 0.139), (-0.086, -0.116, 0.155), (0.169, -0.113, 0.162),
         (0.162, 0.039, 0.148), (0.080, 0.055, 0.118), (-0.070, 0.058, 0.118)],
    ), (0, 3, 4, 5)),
    ("SM_DungeonAshlarRubble_Chip", (0.236, 0.169, 0.079), (-0.31, -0.23, 0.55), (
        [(-0.108, -0.080, 0.0), (0.098, -0.078, 0.0), (0.112, -0.004, 0.006),
         (0.049, 0.082, 0.008), (-0.089, 0.061, 0.0)],
        [(-0.115, -0.084, 0.036), (0.093, -0.083, 0.047), (0.120, -0.011, 0.036),
         (0.051, 0.075, 0.029), (-0.106, 0.065, 0.032)],
        [(-0.110, -0.081, 0.077), (0.071, -0.080, 0.078), (0.093, -0.020, 0.068),
         (0.034, 0.052, 0.036), (-0.101, 0.046, 0.064)],
    ), (1, 2, 3)),
)


def stone(name, rings, broken_edges, materials, rounding):
    """Retain broad dressed bedding faces and localize diagonals to rough breaks."""
    count = len(rings[0])
    faces = [tuple(reversed(range(count))), tuple(range(count * 2, count * 3))]
    groups = [0, 0]
    for row in range(len(rings) - 1):
        for index in range(count):
            next_index = (index + 1) % count
            face = (row * count + index, row * count + next_index,
                    (row + 1) * count + next_index, (row + 1) * count + index)
            if index in broken_edges:
                a, b, c, d = face
                facets = ((a, b, d), (b, c, d)) if (row + index) % 2 else ((a, b, c), (a, c, d))
                faces.extend(facets)
                groups.extend((1, 1))
            else:
                faces.append(face)
                groups.append(0)
    raw_vertices = [point for ring in rings for point in ring]
    # The input outlines are asymmetric. Centring on the bounding rectangle
    # makes the floor pivot predictable when the fragment is rotated in Unreal.
    centre = [(max(point[i] for point in raw_vertices) + min(point[i] for point in raw_vertices)) / 2
              for i in range(2)]
    obj = masonry.mesh(name, [(x - centre[0], y - centre[1], z) for x, y, z in raw_vertices], faces, materials, groups)
    bpy.context.view_layer.objects.active = obj
    bevel = obj.modifiers.new("Millimetre-scale weathered edge", "BEVEL")
    bevel.width = rounding
    bevel.segments = 1
    bevel.limit_method = "ANGLE"
    bevel.angle_limit = 0.62
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    obj = masonry.finalize(name, [obj])
    obj["use"] = "Standalone ashlar breakdown fragment; centre of footprint at grade"
    return obj


def preview(scene):
    bpy.ops.mesh.primitive_plane_add(size=12)
    floor = masonry.material("Review floor", (0.043, 0.042, 0.038), (0.076, 0.078, 0.079), 0.89, 15)
    bpy.context.object.data.materials.append(floor)
    target = Vector((0.02, -0.075, 0.10))
    bpy.ops.object.camera_add(location=(1.64, -1.54, 0.94))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 1.22
    scene.camera = camera
    for location, power, width, color in (
        ((0.52, -0.74, 0.96), 76, 0.68, (1.0, 0.89, 0.75)),
        ((0.54, 0.71, 0.73), 54, 0.68, (0.74, 0.85, 1.0)),
        ((-0.61, -0.44, 0.46), 20, 0.46, (0.92, 0.93, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, width, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Stone review environment")
    scene.world.color = (0.11, 0.12, 0.13)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1050, 750
    scene.render.filepath = str(ROOT / "DungeonRubbleStudy.png")
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    materials = [
        masonry.material("DoorwayStudy_Ashlar", (0.105, 0.110, 0.107), (0.30, 0.297, 0.274), 0.82, 33),
        masonry.material("DoorwayStudy_FreshFracture", (0.14, 0.141, 0.128), (0.385, 0.359, 0.304), 0.86, 53),
    ]
    collection = bpy.data.collections.new("Original ashlar rubble study")
    scene.collection.children.link(collection)
    placements = []
    for (name, _dimensions, placement, rings, broken), bevel in zip(SPECS, (0.0042, 0.0031, 0.0022)):
        obj = stone(name, rings, broken, materials, bevel)
        for owner in tuple(obj.users_collection):
            owner.objects.unlink(obj)
        collection.objects.link(obj)
        obj.location.x, obj.location.y, obj.rotation_euler.z = placement
        placements.append((obj, placement))
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    paths = []
    for obj, placement in placements:
        bpy.ops.object.select_all(action="DESELECT")
        obj.location.x = obj.location.y = obj.rotation_euler.z = 0.0
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        path = ROOT / f"{obj.name}.fbx"
        bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                                 apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                                 axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
        obj.location.x, obj.location.y, obj.rotation_euler.z = placement
        paths.append(path)
    if "--preview" in sys.argv:
        preview(scene)
    return paths


def verify(paths):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert len(bpy.data.collections["Original ashlar rubble study"].objects) == 3
    for path, (_, expected, *_rest) in zip(paths, SPECS):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(path))
        obj = bpy.data.objects[path.stem]
        assert len(bpy.context.scene.objects) == 1
        assert [mat.name for mat in obj.data.materials] == ["DoorwayStudy_Ashlar", "DoorwayStudy_FreshFracture"]
        assert {face.material_index for face in obj.data.polygons} == {0, 1}
        assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
        assert all(-1e-5 <= value <= 1.00001 for loop in obj.data.uv_layers["UV1"].data for value in loop.uv)
        assert obj.matrix_world.translation.length < 1e-5
        points = [obj.matrix_world @ vertex.co for vertex in obj.data.vertices]
        assert abs(min(point.z for point in points)) < 0.001
        assert all(abs((min(point[i] for point in points) + max(point[i] for point in points)) / 2) < 0.003
                   for i in range(2))
        assert all(abs(actual - wanted) < 0.006 for actual, wanted in zip(obj.dimensions, expected)), obj.dimensions[:]
        obj.data.calc_loop_triangles()
        triangles = len(obj.data.loop_triangles)
        assert triangles < 220, triangles
        print(f"VERIFIED {path.name}: {tuple(round(v, 4) for v in obj.dimensions)} m, {triangles} triangles, floor pivot, 2 slots, UV0/UV1")


if __name__ == "__main__":
    verify(build())
