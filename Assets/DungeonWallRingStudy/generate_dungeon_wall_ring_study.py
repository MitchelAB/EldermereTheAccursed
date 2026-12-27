"""Build an original static forged wall ring and validate its exported mesh.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
The X=0 plane lies against masonry. The pivot is the middle of the anchor
plate, with the hanging ring and staple extending into the room along +X.
"""

from importlib.util import module_from_spec, spec_from_file_location
from math import cos, pi, sin
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "DungeonWallRingStudy.blend"
NAME = "SM_DungeonForgedWallRing"
HELPERS_PATH = ROOT.parent / "DungeonDoorwayStudy" / "generate_dungeon_doorway_study.py"
HELPERS_SPEC = spec_from_file_location("doorway_study", HELPERS_PATH)
masonry = module_from_spec(HELPERS_SPEC)
sys.dont_write_bytecode = True
HELPERS_SPEC.loader.exec_module(masonry)

RING_CENTRE_Z = -0.044
RING_RADIUS = 0.084


def plate(materials):
    shape = [(-0.038, -0.113), (0.036, -0.114), (0.051, -0.099), (0.052, 0.098),
             (0.039, 0.115), (-0.037, 0.113), (-0.051, 0.101), (-0.052, -0.101)]
    rings = [[(x, y, z) for y, z in shape] for x in (0, 0.0081)]
    return masonry.loft("Forged anchor plate", rings, materials, bevel_width=0.0015)


def ring(materials):
    vertices, faces = [], []
    major, minor = 48, 12
    for sample in range(major):
        angle = 2 * pi * sample / major
        # A forge-welded ring is near-round, with small unevenness through its lap.
        weld = max(0.0, cos(angle + 1.11)) ** 48
        major_radius = RING_RADIUS + 0.0009 * sin(5 * angle + 0.7) + 0.0008 * cos(3 * angle)
        thickness = 0.0075 + 0.00035 * sin(7 * angle) + 0.0009 * weld
        z = RING_CENTRE_Z + major_radius * sin(angle)
        y = major_radius * cos(angle)
        x = 0.049 - 0.011 * sin(angle) + 0.001 * sin(4 * angle)
        for section in range(minor):
            cross_angle = 2 * pi * section / minor
            radial = thickness * cos(cross_angle)
            across = thickness * 0.87 * sin(cross_angle)
            vertices.append((x + across, y + radial * cos(angle), z + radial * sin(angle)))
    for sample in range(major):
        ahead = (sample + 1) % major
        for section in range(minor):
            neighbor = (section + 1) % minor
            faces.append((sample * minor + section, ahead * minor + section,
                          ahead * minor + neighbor, sample * minor + neighbor))
    obj = masonry.mesh("Forged hanging ring", vertices, faces, materials, [0] * len(faces))
    for face in obj.data.polygons:
        face.use_smooth = True
    return obj


def staple(materials):
    staple_axis = [(0.005, 0.065), (0.017, 0.064), (0.028, 0.062), (0.040, 0.057),
                   (0.048, 0.050), (0.051, 0.040), (0.048, 0.030), (0.040, 0.023),
                   (0.028, 0.020), (0.017, 0.019), (0.005, 0.018)]
    rings = []
    for index, (x, z) in enumerate(staple_axis):
        first = staple_axis[max(index - 1, 0)]
        last = staple_axis[min(index + 1, len(staple_axis) - 1)]
        t = Vector((last[0] - first[0], 0, last[1] - first[1])).normalized()
        n = Vector((-t.z, 0, t.x))
        radius = 0.0074 if 0 < index < len(staple_axis) - 1 else 0.0082
        rings.append([tuple(Vector((x, radius * sin(angle) * 0.90, z)) + n * radius * cos(angle))
                      for angle in (2 * pi * step / 10 for step in range(10))])
    obj = masonry.loft("Closed masonry staple", rings, materials)
    for face in obj.data.polygons:
        face.use_smooth = face.index > 1
    return obj


def anchor(y, z, twist, materials):
    rings = []
    for x, radius in ((0.0060, 0.0060), (0.0107, 0.0080), (0.0136, 0.0064), (0.0152, 0.0037)):
        rings.append([(x, y + radius * (1 + 0.11 * sin(step * 1.9)) * cos(angle), z + radius * sin(angle))
                      for step, angle in enumerate(twist + 2 * pi * step / 8 for step in range(8))])
    return masonry.loft("Peened masonry spike", rings, materials)


def preview(scene):
    wall = masonry.material("Review limestone wall", (0.077, 0.079, 0.077), (0.216, 0.207, 0.188), 0.86, 29)
    bpy.ops.mesh.primitive_cube_add(size=2, location=(-0.091, 0, 0))
    backdrop = bpy.context.object
    backdrop.scale = (0.09, 0.7, 0.7)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    backdrop.data.materials.append(wall)
    target = Vector((0.023, 0.0, -0.010))
    bpy.ops.object.camera_add(location=(0.515, -0.275, 0.129))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 0.336
    scene.camera = camera
    for location, power, width, color in (
        ((0.32, -0.23, 0.31), 14.5, 0.29, (1.0, 0.88, 0.74)),
        ((0.24, 0.29, 0.055), 8.0, 0.22, (0.75, 0.86, 1.0)),
        ((0.08, 0.05, -0.25), 4.0, 0.21, (0.91, 0.94, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, width, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Wall ring review environment")
    scene.world.color = (0.11, 0.12, 0.13)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 860, 930
    scene.render.filepath = str(ROOT / "DungeonWallRingStudy.png")
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    iron = masonry.material("WallRing_ForgedIron", (0.022, 0.018, 0.016), (0.101, 0.082, 0.068), 0.52, 255)
    iron.node_tree.nodes.get("Principled BSDF").inputs["Metallic"].default_value = 0.82
    next(node for node in iron.node_tree.nodes if node.type == "BUMP").inputs["Distance"].default_value = 0.00022
    materials = [iron]
    pieces = [plate(materials), staple(materials), ring(materials)]
    for y, z, angle in ((-0.031, -0.087, 0.31), (0.032, -0.089, 0.07), (-0.033, 0.087, 0.28), (0.031, 0.086, 0.39)):
        pieces.append(anchor(y, z, angle, materials))
    obj = masonry.finalize(NAME, pieces)
    for uv in obj.data.uv_layers["UV0"].data:
        uv.uv = ((uv.uv.x - 0.5) * masonry.UV_PERIOD, (uv.uv.y - 0.07) * masonry.UV_PERIOD)
    obj["mount_datum"] = "X=0 masonry face, centred on anchor plate, +X into room"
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
    assert bpy.data.objects[NAME]["mount_datum"].startswith("X=0 masonry face")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1
    assert [mat.name for mat in obj.data.materials] == ["WallRing_ForgedIron"]
    assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
    assert all(-1e-5 <= value <= 1.00001 for loop in obj.data.uv_layers["UV1"].data for value in loop.uv)
    assert obj.matrix_world.translation.length < 1e-5
    points = [obj.matrix_world @ v.co for v in obj.data.vertices]
    assert abs(min(point.x for point in points)) < 1e-5
    assert 0.176 < obj.dimensions.y < 0.185
    tree = BVHTree.FromPolygons(points, [tuple(polygon.vertices) for polygon in obj.data.polygons])
    for y in (-0.05, -0.03, 0, 0.03, 0.05):
        for z in (-0.085, -0.060, -0.035, -0.010, 0.010):
            hit = tree.ray_cast((0.112, y, z), (-1, 0, 0), 0.091)[0]
            assert hit is None, (y, z, hit)
    for y in (-0.084, 0.084):
        assert tree.ray_cast((0.112, y, RING_CENTRE_Z), (-1, 0, 0), 0.091)[0] is not None
    obj.data.calc_loop_triangles()
    triangles = len(obj.data.loop_triangles)
    assert triangles < 1950, triangles
    print(f"VERIFIED Blender reopen and FBX round trip at {tuple(round(v, 4) for v in obj.dimensions)} m, {triangles} triangles")
    print("VERIFIED ring opening and real edges, masonry-centred pivot, one forged-iron slot, 1 m tile UV0 and packed UV1")


if __name__ == "__main__":
    verify(build())
