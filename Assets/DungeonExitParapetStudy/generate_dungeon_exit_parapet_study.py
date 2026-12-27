"""Build and verify a plain dressed limestone parapet end with weathered coping.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
X=0 is the joint to an adjoining wall, +X leads to the free end; Z=0 is the bed.
"""

from importlib.util import module_from_spec, spec_from_file_location
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "DungeonExitParapetStudy.blend"
NAME = "SM_DungeonExitLimestoneParapetEnd"
HELPERS_PATH = ROOT.parent / "DungeonDoorwayStudy" / "generate_dungeon_doorway_study.py"
HELPERS_SPEC = spec_from_file_location("doorway_study", HELPERS_PATH)
masonry = module_from_spec(HELPERS_SPEC)
sys.dont_write_bytecode = True
HELPERS_SPEC.loader.exec_module(masonry)

LENGTH = 1.20
WALL_WIDTH = 0.352
TERMINAL_WIDTH = 0.455
CAP_WIDTH = 0.512
BED_TOP = 0.660
CROWN = 0.764


def prism(name, span, breadth, zspan, materials, bevel=0.004, slot=0):
    lower, upper = zspan
    rings = [[(x, y, z) for y, z in ((-breadth / 2, lower), (breadth / 2, lower),
                                     (breadth / 2, upper), (-breadth / 2, upper))] for x in span]
    obj = masonry.loft(name, rings, materials, bevel_width=bevel)
    for face in obj.data.polygons:
        face.material_index = slot
    return obj


def coping(name, samples, breadth, materials, bedding=False):
    # Water sheds from the crown to the outside shoulder. Narrow breaks in the
    # underside let water fall clear of the wall face instead of running beneath.
    half = breadth / 2
    profile = [(-half, BED_TOP), (-half + 0.007, BED_TOP), (-half + 0.009, BED_TOP + 0.007),
               (-half + 0.016, BED_TOP + 0.008), (-half + 0.019, BED_TOP), (half - 0.019, BED_TOP),
               (half - 0.016, BED_TOP + 0.008), (half - 0.009, BED_TOP + 0.007), (half - 0.007, BED_TOP),
               (half, BED_TOP), (half, BED_TOP + 0.026), (half - 0.014, BED_TOP + 0.043),
               (0.076, CROWN - 0.014), (0, CROWN), (-0.076, CROWN - 0.014),
               (-half + 0.014, BED_TOP + 0.043), (-half, BED_TOP + 0.026)]
    rings = []
    for x, loss, fall in samples:
        ring = []
        for index, (y, z) in enumerate(profile):
            if index >= 10:
                z -= fall
            if index in (10, 11):
                z -= loss * (0.013 if index == 11 else 0.006)
                y -= loss * (0.015 if index == 11 else 0.004)
            if bedding:
                y *= 0.962
                z = BED_TOP + (z - BED_TOP) * 0.91
            ring.append((x, y, z))
        rings.append(ring)
    result = masonry.loft(name, rings, materials,
                          assign=lambda row, side: 1 if not bedding and side in (10, 11) and
                          (samples[row][1] or samples[row + 1][1]) else 0,
                          bevel_width=0 if bedding else 0.0027)
    if bedding:
        for face in result.data.polygons:
            face.material_index = 2
    return result


def render(scene):
    bpy.ops.mesh.primitive_plane_add(size=30)
    ground = masonry.material("Review stone floor", (0.058, 0.060, 0.058), (0.091, 0.096, 0.098), 0.89, 22)
    bpy.context.object.data.materials.append(ground)
    target = Vector((0.58, 0.018, 0.37))
    bpy.ops.object.camera_add(location=(2.065, 2.196, 1.388))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 1.54
    scene.camera = camera
    for location, energy, size, color in (
        ((0.23, 1.65, 1.77), 162, 1.07, (1.0, 0.90, 0.78)),
        ((1.83, -0.99, 1.45), 119, 1.04, (0.75, 0.87, 1.0)),
        ((-0.91, 0.24, 1.12), 54, 0.87, (0.90, 0.95, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = energy, size, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Parapet review environment")
    scene.world.color = (0.11, 0.12, 0.13)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1010, 860
    scene.render.filepath = str(ROOT / "DungeonExitParapetStudy.png")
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
        masonry.material("DoorwayStudy_LimeJoint", (0.052, 0.053, 0.047), (0.163, 0.158, 0.131), 0.91, 62),
    ]
    pieces = []
    wall_rows = ((0.0, 0.213, 0.39, 0.851), (0.221, 0.431, 0.47, 0.800), (0.439, 0.652, 0.31, 0.855))
    for index, (low, high, seam, quoin) in enumerate(wall_rows):
        pieces.append(prism(f"Wall ashlar course {index + 1} / start", (0, seam - 0.004), WALL_WIDTH, (low, high), materials))
        pieces.append(prism(f"Wall ashlar course {index + 1} / stretcher", (seam + 0.004, quoin - 0.004), WALL_WIDTH,
                           (low, high), materials, bevel=0.0048))
        pieces.append(prism(f"Solid end block course {index + 1}", (quoin + 0.004, 1.163), TERMINAL_WIDTH, (low, high),
                           materials, bevel=0.0051))
        for cut in (seam, quoin):
            pieces.append(prism("Recessed vertical mortar joint", (cut - 0.0041, cut + 0.0041),
                               WALL_WIDTH - 0.022, (low, high), materials, bevel=0, slot=2))
        next_grade = wall_rows[index + 1][0] if index + 1 < len(wall_rows) else BED_TOP
        pieces.append(prism("Recessed horizontal lime bed", (0.012, 0.911), WALL_WIDTH - 0.022,
                           (high - 0.0001, next_grade + 0.0001), materials, bevel=0, slot=2))
        pieces.append(prism("Recessed terminal lime bed", (0.916, 1.152), TERMINAL_WIDTH - 0.020,
                           (high - 0.0001, next_grade + 0.0001), materials, bevel=0, slot=2))
    pieces.append(coping("Long two-sided coping with drip edges", ((0.0, 0.0, 0.0), (0.816, 0.0, 0.0)), 0.409, materials))
    pieces.append(coping("Recessed coping bed joint", ((0.8159, 0.0, 0.0), (0.8241, 0.0, 0.0)), 0.409, materials, bedding=True))
    pieces.append(coping("Wide rain-shedding end cap", ((0.824, 0.0, 0.0), (0.992, 0.0, 0.0), (1.029, 0.78, 0.0),
                         (1.066, 0.30, 0.0), (1.088, 0.0, 0.002), (1.151, 0.0, 0.006), (LENGTH, 0.0, 0.023)),
                         CAP_WIDTH, materials))
    obj = masonry.finalize(NAME, pieces)
    obj["mount_datum"] = "X=0 join face; +X free terminal; z=0 floor or bedding; 352 mm joining wall core"
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        render(scene)
    return path


def verify(path):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert bpy.data.objects[NAME]["mount_datum"].startswith("X=0 join face")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1 and len(obj.data.materials) == 3
    assert {polygon.material_index for polygon in obj.data.polygons} == {0, 1, 2}
    assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
    assert all(-1e-5 <= value <= 1.00001 for loop in obj.data.uv_layers["UV1"].data for value in loop.uv)
    assert obj.matrix_world.translation.length < 1e-5
    points = [obj.matrix_world @ v.co for v in obj.data.vertices]
    assert abs(min(point.x for point in points)) < 1e-5 and abs(min(point.z for point in points)) < 1e-5
    assert all(abs(actual - wanted) < 0.001 for actual, wanted in zip(obj.dimensions, (LENGTH, CAP_WIDTH, CROWN)))
    tree = BVHTree.FromPolygons(points, [tuple(polygon.vertices) for polygon in obj.data.polygons])
    for x in (0.039, 0.164, 0.519, 0.665, 0.967, 1.112):
        hit = tree.ray_cast((x, 0, 0.886), (0, 0, -1), 0.8)[0]
        assert hit is not None
        for y in (-0.167, 0.167):
            shoulder = tree.ray_cast((x, y, 0.886), (0, 0, -1), 0.8)[0]
            assert shoulder is not None and hit.z - shoulder.z > 0.018
    for y in (-0.149, 0, 0.149):
        for z in (0.09, 0.33, 0.52, 0.692):
            starter = tree.ray_cast((-0.06, y, z), (1, 0, 0), 0.2)[0]
            assert starter is not None and abs(starter.x) < 0.0041
    obj.data.calc_loop_triangles()
    triangles = len(obj.data.loop_triangles)
    assert triangles < 1600, triangles
    print(f"VERIFIED Blender reopen and FBX round trip at {tuple(round(v, 4) for v in obj.dimensions)} m, {triangles} triangles")
    print("VERIFIED seated join face, raised coping crown and shoulders, bedding pivot, three slots, 2.4 m/tile UV0 and packed UV1")


if __name__ == "__main__":
    verify(build())
