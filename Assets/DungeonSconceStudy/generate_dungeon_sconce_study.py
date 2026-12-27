"""Generate a single original late-medieval iron candle sconce and verify its FBX.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Mounting wall is X=0 and the fixture projects along +X. The mounting strap
bottom centre is the local origin. Geometry is authored in metres.
"""

from importlib.util import module_from_spec, spec_from_file_location
from math import cos, pi, sin
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
NAME = "SM_DungeonWroughtIronSconce"
SOURCE = ROOT / "DungeonSconceStudy.blend"
HELPERS_PATH = ROOT.parent / "DungeonDoorwayStudy" / "generate_dungeon_doorway_study.py"
HELPERS_SPEC = spec_from_file_location("doorway_study", HELPERS_PATH)
masonry = module_from_spec(HELPERS_SPEC)
sys.dont_write_bytecode = True
HELPERS_SPEC.loader.exec_module(masonry)

SOCKET_X = 0.168
SEGMENTS = 16


def strap(materials):
    # Punched strap with clipped ends and a slightly irregular forged outline.
    silhouette = [(-0.017, 0), (0.018, 0), (0.025, 0.015), (0.023, 0.202),
                  (0.021, 0.241), (0.013, 0.250), (-0.016, 0.249), (-0.024, 0.239),
                  (-0.023, 0.091), (-0.024, 0.017)]
    return masonry.loft("Hammered fixing strap", [[(x, y, z) for y, z in silhouette] for x in (0, 0.0069)],
                        materials, bevel_width=0.0012)


def box_bar(name, nodes, materials, bevel):
    rings = []
    for index, (x, y, z, half_width, half_height) in enumerate(nodes):
        first, last = nodes[max(index - 1, 0)], nodes[min(index + 1, len(nodes) - 1)]
        tangent = Vector((last[0] - first[0], 0, last[2] - first[2])).normalized()
        up = Vector((-tangent.z, 0, tangent.x))
        rings.append([tuple(Vector((x, y + side * half_width, z)) + up * height * half_height)
                      for side, height in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
    return masonry.loft(name, rings, materials, bevel_width=bevel)


def turned(name, profile, origin, materials, slot, axis="Z", sides=SEGMENTS, irregular=0.0):
    rings = []
    for index, (height, radius) in enumerate(profile):
        ring = []
        for step in range(sides):
            angle = step * 2 * pi / sides
            radius_offset = irregular * (0.57 * sin(5 * angle + 0.28 * index) + 0.43 * cos(3 * angle - 0.35 * index))
            r = radius * (1 + radius_offset)
            lateral_u, lateral_v = r * cos(angle), r * sin(angle)
            if axis == "X":
                point = (height, lateral_u, lateral_v)
            else:
                point = (lateral_u, lateral_v, height)
            ring.append(tuple(Vector(origin) + Vector(point)))
        rings.append(ring)
    result = masonry.loft(name, rings, materials)
    for face in result.data.polygons:
        face.material_index = slot
        face.use_smooth = face.index >= 2 and axis == "Z"
    return result


def trail(materials):
    rings = []
    for index, (z, offset, radius) in enumerate(((0.272, 0.0141, 0.0013), (0.275, 0.0157, 0.0025),
                                                 (0.281, 0.0155, 0.0032), (0.302, 0.015, 0.0026),
                                                 (0.325, 0.0145, 0.0031), (0.339, 0.014, 0.0023))):
        rings.append([(SOCKET_X + offset + radius * cos(angle),
                       -0.005 + index * 0.00042 + radius * sin(angle), z)
                      for angle in (step * 2 * pi / 8 for step in range(8))])
    result = masonry.loft("Hardened shallow wax drip", rings, materials)
    for face in result.data.polygons:
        face.material_index = 1
        face.use_smooth = True
    return result


def candle_profile(materials):
    # Lip rises around a shallow melt well. The wick is a separate mesh element.
    shape = ((0.201, 0.014), (0.208, 0.017), (0.243, 0.0166), (0.290, 0.0162),
             (0.327, 0.0166), (0.337, 0.0166), (0.341, 0.0156), (0.3415, 0.0127),
             (0.3367, 0.0108), (0.334, 0.0060), (0.334, 0.0027))
    obj = turned("Dipped beeswax candle", shape, (SOCKET_X, 0, 0), materials, 1, irregular=0.055)
    for vert in obj.data.vertices:
        top_blend = min(max((vert.co.z - 0.324) / 0.013, 0), 1)
        vert.co.x += (vert.co.z - 0.21) * 0.012
        vert.co.z += top_blend * 0.0016 * sin((vert.co.y + 0.012) * 345)
    return obj


def preview(scene, colors):
    wall = masonry.material("Neutral limewashed stone backdrop", (0.034, 0.036, 0.04), (0.10, 0.105, 0.107), 0.88, 35)
    bpy.ops.mesh.primitive_cube_add(size=2, location=(-0.055, 0, 0.32))
    wall_obj = bpy.context.object
    wall_obj.scale = (0.054, 0.85, 0.8)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    wall_obj.data.materials.append(wall)
    target = Vector((0.086, 0.0, 0.173))
    bpy.ops.object.camera_add(location=(0.76, -0.57, 0.464))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 0.445
    scene.camera = camera
    for location, power, width, color in colors:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, width, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Studio review environment")
    scene.world.color = (0.13, 0.14, 0.16)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 26
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 880, 1040
    scene.render.filepath = str(ROOT / "DungeonSconceStudy.png")
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    materials = [
        masonry.material("Sconce_WroughtIron", (0.035, 0.028, 0.023), (0.133, 0.114, 0.098), 0.61, 225),
        masonry.material("Sconce_Beeswax", (0.324, 0.204, 0.084), (0.638, 0.465, 0.232), 0.72, 75),
        masonry.material("Sconce_CharredWick", (0.014, 0.009, 0.006), (0.048, 0.033, 0.022), 0.93, 900),
    ]
    for mat, metalness, bump_distance in zip(materials, (0.79, 0.0, 0.0), (0.00045, 0.00022, 0.00008)):
        mat.node_tree.nodes.get("Principled BSDF").inputs["Metallic"].default_value = metalness
        next(node for node in mat.node_tree.nodes if node.type == "BUMP").inputs["Distance"].default_value = bump_distance

    parts = [strap(materials)]
    parts.append(box_bar("Upper cantilever", ((0.0065, 0, 0.177, 0.012, 0.007), (0.046, 0, 0.176, 0.011, 0.006),
                              (0.097, -0.0005, 0.177, 0.010, 0.006), (0.149, 0, 0.182, 0.011, 0.006),
                              (SOCKET_X, 0, 0.185, 0.014, 0.007)), materials, 0.0011))
    parts.append(box_bar("Diagonal iron stay", ((0.005, 0, 0.054, 0.011, 0.0055), (0.032, 0, 0.060, 0.0090, 0.0055),
                              (0.071, 0, 0.082, 0.0075, 0.005), (0.102, 0.0006, 0.109, 0.007, 0.005),
                              (0.127, 0, 0.141, 0.008, 0.0048), (0.156, 0, 0.182, 0.010, 0.0055)), materials, 0.001))
    for y, z in ((0.0011, 0.024), (-0.0017, 0.225), (0.0016, 0.058), (-0.0010, 0.175)):
        parts.append(turned("Hand-formed nail head", ((0.006, 0.0051), (0.0082, 0.0062), (0.0111, 0.0047)),
                            (0, y, z), materials, 0, axis="X", sides=8, irregular=0.10))
    dish = ((0.180, 0.012), (0.182, 0.019), (0.184, 0.033), (0.188, 0.049), (0.193, 0.052),
            (0.196, 0.0506), (0.194, 0.048), (0.191, 0.039), (0.187, 0.021), (0.188, 0.013))
    parts.append(turned("Shallow drip pan", dish, (SOCKET_X, 0, 0), materials, 0, sides=24, irregular=0.027))
    cuff = ((0.187, 0.0178), (0.190, 0.019), (0.196, 0.0194), (0.207, 0.0187),
            (0.212, 0.020), (0.214, 0.0181), (0.212, 0.0159), (0.206, 0.0157))
    parts.append(turned("Rolled candle socket", cuff, (SOCKET_X, 0, 0), materials, 0, irregular=0.025))
    parts.append(candle_profile(materials))
    parts.append(trail(materials))
    parts.append(turned("Unlit wick", ((0.333, 0.00118), (0.340, 0.00124), (0.347, 0.00102), (0.350, 0.00055)),
                        (SOCKET_X + 0.0014, 0, 0), materials, 2, sides=8, irregular=0.07))
    # The geometry helper provides independent packed islands in UV1. Convert
    # UV0 from the masonry tile to a 1 m detail tile for hand-sized surfaces.
    obj = masonry.finalize(NAME, parts)
    for uv in obj.data.uv_layers["UV0"].data:
        uv.uv = ((uv.uv.x - 0.5) * masonry.UV_PERIOD, (uv.uv.y - 0.07) * masonry.UV_PERIOD)
    obj["mount_datum"] = "X=0 wall, Z=0 lower screw strap tip, front +X"
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        preview(scene, [((0.43, -0.31, 0.58), 15, 0.39, (1.0, 0.92, 0.81)),
                        ((0.37, 0.38, 0.22), 10, 0.31, (0.76, 0.86, 1.0)),
                        ((0.20, 0.16, 0.60), 10, 0.26, (1.0, 0.86, 0.70))])
    return path


def verify(path):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert bpy.data.objects[NAME]["mount_datum"].startswith("X=0 wall")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1
    assert [mat.name for mat in obj.data.materials] == ["Sconce_WroughtIron", "Sconce_Beeswax", "Sconce_CharredWick"]
    assert set(face.material_index for face in obj.data.polygons) == {0, 1, 2}
    assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
    assert all(-1e-5 <= value <= 1.00001 for loop in obj.data.uv_layers["UV1"].data for value in loop.uv)
    assert obj.matrix_world.translation.length < 1e-5
    points = [obj.matrix_world @ vertex.co for vertex in obj.data.vertices]
    assert abs(min(point.x for point in points)) < 1e-5
    assert abs(min(point.z for point in points)) < 1e-5
    assert abs(max(point.z for point in points) - 0.350) < 1e-5
    obj.data.calc_loop_triangles()
    triangles = len(obj.data.loop_triangles)
    assert triangles < 2300, triangles
    print(f"VERIFIED Blender reopen and FBX round trip, {tuple(round(v, 4) for v in obj.dimensions)} m, {triangles} triangles")
    print("VERIFIED lower strap wall pivot, 3 used material slots, 1 m UV0 and packed UV1")


if __name__ == "__main__":
    verify(build())
