"""Generate the original WarlockStory limestone wall-base drain module.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Pivot is at the start of the 1.2 m run, on the wall plane and bedding datum.
Travel or water flow follows +X. +Y extends away from the mounting wall.
"""

from importlib.util import module_from_spec, spec_from_file_location
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "DungeonDrainStudy.blend"
NAME = "SM_DungeonLimestoneWallDrain"
HELPERS_PATH = ROOT.parent / "DungeonDoorwayStudy" / "generate_dungeon_doorway_study.py"
HELPERS_SPEC = spec_from_file_location("doorway_study", HELPERS_PATH)
masonry = module_from_spec(HELPERS_SPEC)
sys.dont_write_bytecode = True
HELPERS_SPEC.loader.exec_module(masonry)

LENGTH = 1.2
WIDTH = 0.396
HEIGHT = 0.179
PROFILE = [(0, 0), (WIDTH, 0), (WIDTH, 0.047), (0.396, 0.080), (0.390, 0.103),
           (0.379, 0.111), (0.326, 0.109), (0.310, 0.103), (0.286, 0.077),
           (0.263, 0.066), (0.194, 0.065), (0.177, 0.071), (0.148, 0.093),
           (0.136, 0.115), (0.106, 0.120), (0.085, 0.140), (0.078, 0.169),
           (0.064, HEIGHT), (0, HEIGHT)]


def stone_profile(x, damage, mortar):
    result = []
    for index, (y, z) in enumerate(PROFILE):
        if 3 <= index <= 7:
            # A small loss across the room-side arris, clear of the damp groove.
            z -= damage * (0.017 if index in (4, 5) else 0.008)
            y -= damage * (0.012 if index in (4, 5) else 0.003)
        if mortar:
            y = 0.005 + y * 0.976
            z = max(0.001, z - 0.0033)
        result.append((x, y, z))
    return result


def ashlar_run(name, positions, materials, mortar=False):
    rings = [stone_profile(x, damage, mortar) for x, damage in positions]
    faces = [tuple(reversed(range(len(PROFILE)))), tuple(range(len(PROFILE) * (len(rings) - 1), len(PROFILE) * len(rings)))]
    groups = [2 if mortar else 0] * 2
    for row in range(len(rings) - 1):
        damage = positions[row][1] > 0 or positions[row + 1][1] > 0
        for side in range(len(PROFILE)):
            following = (side + 1) % len(PROFILE)
            a, b = row * len(PROFILE) + side, row * len(PROFILE) + following
            c, d = b + len(PROFILE), a + len(PROFILE)
            if damage and 3 <= side <= 6:
                faces.extend(((a, b, c), (a, c, d)))
                groups.extend((1, 1 if side in (4, 5) else 0))
            else:
                faces.append((a, b, c, d))
                groups.append(2 if mortar else 0)
    obj = masonry.mesh(name, [point for ring in rings for point in ring], faces, materials, groups)
    if not mortar:
        bpy.context.view_layer.objects.active = obj
        bevel = obj.modifiers.new("Restrained limestone edge wear", "BEVEL")
        bevel.width = 0.0025
        bevel.segments = 1
        bevel.limit_method = "ANGLE"
        bevel.angle_limit = 0.69
        bpy.ops.object.modifier_apply(modifier=bevel.name)
    return obj


def preview(scene):
    material = masonry.material("Review backing stone", (0.047, 0.050, 0.053), (0.114, 0.118, 0.119), 0.89, 28)
    bpy.ops.mesh.primitive_plane_add(size=20)
    bpy.context.object.data.materials.append(material)
    bpy.ops.mesh.primitive_cube_add(size=2, location=(0.60, -0.112, 0.392))
    wall = bpy.context.object
    wall.scale = (0.646, 0.111, 0.391)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    wall.data.materials.append(material)
    target = Vector((0.59, 0.102, 0.165))
    bpy.ops.object.camera_add(location=(1.5, 1.82, 1.29))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 1.47
    scene.camera = camera
    for location, power, width, color in (
        ((0.03, 0.79, 1.04), 80, 0.65, (1.0, 0.87, 0.73)),
        ((1.55, 0.62, 0.55), 66, 0.7, (0.76, 0.87, 1.0)),
        ((0.58, 0.08, 1.13), 28, 0.47, (0.91, 0.95, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, width, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Wall drain review environment")
    scene.world.color = (0.11, 0.12, 0.13)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1100, 780
    scene.render.filepath = str(ROOT / "DungeonDrainStudy.png")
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
    parts = [
        ashlar_run("Runnel block A", [(0.0, 0.0), (0.396, 0.0)], materials),
        ashlar_run("Runnel block B with a chipped lip", [(0.403, 0.0), (0.548, 0.0), (0.573, 0.48),
                   (0.602, 1.0), (0.642, 0.33), (0.668, 0.0), (0.797, 0.0)], materials),
        ashlar_run("Runnel block C", [(0.804, 0.0), (LENGTH, 0.0)], materials),
    ]
    for start, finish in ((0.3959, 0.4031), (0.7969, 0.8041)):
        parts.append(ashlar_run("Recessed lime bed joint", [(start, 0.0), (finish, 0.0)], materials, mortar=True))
    obj = masonry.finalize(NAME, parts)
    obj["installation"] = "Pivot on wall plane and at bedding grade, advance +X in 1.2 m steps; modelled level, grade when laying out the drain"
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        preview(scene)
    return path


def verify(path):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert "1.2 m steps" in bpy.data.objects[NAME]["installation"]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1 and len(obj.data.materials) == 3
    assert {face.material_index for face in obj.data.polygons} == {0, 1, 2}
    assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
    assert all(-1e-5 <= value <= 1.00001 for loop in obj.data.uv_layers["UV1"].data for value in loop.uv)
    assert obj.matrix_world.translation.length < 1e-5
    points = [obj.matrix_world @ vertex.co for vertex in obj.data.vertices]
    assert all(abs(min(point[axis] for point in points)) < 1e-5 for axis in range(3))
    assert all(abs(actual - wanted) < 0.0005 for actual, wanted in zip(obj.dimensions, (LENGTH, WIDTH, HEIGHT)))
    tree = BVHTree.FromPolygons(points, [tuple(face.vertices) for face in obj.data.polygons])

    def top_at(x, y):
        hit = tree.ray_cast((x, y, 0.31), (0, 0, -1), 0.31)[0]
        assert hit is not None, (x, y)
        return hit.z

    for y in (0.025, 0.105, 0.16, 0.22, 0.27, 0.35):
        assert abs(top_at(0.012, y) - top_at(1.188, y)) < 1e-5
    for x in (0.012, 0.195, 0.40, 0.58, 0.60, 0.80, 1.188):
        assert 0.060 <= top_at(x, 0.22) <= 0.070
        assert top_at(x, 0.345) - top_at(x, 0.22) > 0.032
    assert top_at(0.18, 0.375) - top_at(0.602, 0.375) > 0.007
    obj.data.calc_loop_triangles()
    triangles = len(obj.data.loop_triangles)
    assert triangles < 1100, triangles
    print(f"VERIFIED Blender reopen and FBX round trip, {tuple(round(v, 4) for v in obj.dimensions)} m, {triangles} triangles")
    print("VERIFIED matching end profiles, continuous shallow runnel, local chip, wall/base pivot, 3 assigned slots, UV0/UV1")


if __name__ == "__main__":
    verify(build())
