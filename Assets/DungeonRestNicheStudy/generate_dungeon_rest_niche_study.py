"""Build a plain recessed limestone shelf and validate its geometry through FBX.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Pivot is centred in the wall face at the underside of the sill. Room is -X.
"""

from importlib.util import module_from_spec, spec_from_file_location
from math import cos, pi, sin
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "DungeonRestNicheStudy.blend"
NAME = "SM_DungeonLimestoneRestNiche"
HELPERS_PATH = ROOT.parent / "DungeonDoorwayStudy" / "generate_dungeon_doorway_study.py"
HELPERS_SPEC = spec_from_file_location("doorway_study", HELPERS_PATH)
masonry = module_from_spec(HELPERS_SPEC)
sys.dont_write_bytecode = True
HELPERS_SPEC.loader.exec_module(masonry)

BACK_FACE = 0.278
BACK_DEPTH = 0.386
INNER = 0.346
SPRING = 0.667
RISE = 0.111


def ashlar_prism(name, profile, x_values, materials, bevel, slot=0):
    result = masonry.loft(name, [[(x, y, z) for y, z in profile] for x in x_values], materials, bevel_width=bevel)
    for face in result.data.polygons:
        face.material_index = slot
    return result


def shelf(materials):
    left, right = -0.549, 0.549
    cross_sections = ((-0.549, -0.116, 0.109), (-0.41, -0.118, 0.111), (-0.25, -0.118, 0.107),
                      (-0.11, -0.117, 0.104), (0.06, -0.116, 0.103), (0.221, -0.106, 0.100),
                      (0.255, -0.095, 0.091), (0.286, -0.105, 0.099), (0.321, -0.117, 0.107),
                      (0.43, -0.118, 0.11), (0.549, -0.116, 0.110))
    rings = []
    for y, nose, top in cross_sections:
        rings.append([(nose + 0.005, y, 0), (BACK_DEPTH, y, 0), (BACK_DEPTH, y, 0.113),
                      (0.077, y, 0.114), (nose + 0.018, y, top), (nose, y, top - 0.008),
                      (nose, y, 0.025), (nose + 0.010, y, 0.009)])
    assert cross_sections[0][0] == left and cross_sections[-1][0] == right
    return masonry.loft("Single flat storage sill with worn nosing", rings, materials,
                        assign=lambda row, side: 1 if row in (5, 6) and side in (4, 5) else 0,
                        bevel_width=0.0035)


def side_courses(materials):
    pieces = []
    bounds = ((0.118, 0.306, 0.512), (0.313, 0.488, 0.522), (0.495, SPRING - 0.004, 0.514))
    for side in (-1, 1):
        for index, (low, high, far) in enumerate(bounds):
            chipped = side == -1 and index == 1
            rings = []
            for x in (-0.016, 0.011, 0.172, 0.286):
                wall = INNER if x > 0.03 else INNER + 0.011
                outline = [(wall, low), (far, low), (far, high), (wall, high)]
                if chipped:
                    loss = 0.012 if x < 0.03 else 0.004
                    outline.extend(((wall, high - 0.032), (wall + loss, high - 0.066), (wall, high - 0.083)))
                rings.append([(x, side * y, z) for y, z in outline])
            pieces.append(masonry.loft(f"Side ashlar {side:+} / course {index + 1}", rings, materials,
                          assign=lambda row, edge: 1 if chipped and row < 2 and edge in (4, 5) else 0,
                          bevel_width=0.0039))
            if index:
                prior_top = bounds[index - 1][1]
                bed = [(side * y, z) for y, z in ((INNER + 0.012, prior_top - 0.0001), (0.502, prior_top - 0.0001),
                                                   (0.502, low + 0.0001), (INNER + 0.012, low + 0.0001))]
                pieces.append(ashlar_prism("Recessed side course joint", bed, (0.015, 0.282), materials, 0, 2))
    return pieces


def arch(face_a, face_b, index, materials, mortar=False):
    inner = INNER + (0.009 if mortar else 0)
    outer = 0.506 - (0.011 if mortar else 0)
    rise_in = RISE + (0.009 if mortar else 0)
    rise_out = 0.230 - (0.009 if mortar else 0)
    arc = (face_a, 0.5 * (face_a + face_b), face_b)
    profile = [(inner * cos(angle), SPRING + rise_in * sin(angle)) for angle in arc]
    profile.extend((outer * cos(angle), SPRING + rise_out * sin(angle)) for angle in reversed(arc))
    return ashlar_prism(f"{'Radial lime joint' if mortar else 'Segmental voussoir'} {index + 1}", profile,
                        (0.012, 0.286) if mortar else (-0.019, 0.012, 0.180, 0.299), materials,
                        0 if mortar else 0.0038, 2 if mortar else 0)


def back_courses(materials):
    pieces = []
    for index, (base, top, cut) in enumerate(((0.108, 0.317, -0.084), (0.324, 0.535, 0.109), (0.542, 0.669, -0.049))):
        for start, stop in ((-0.512, cut - 0.003), (cut + 0.003, 0.512)):
            pieces.append(ashlar_prism(f"Backing ashlar {index + 1}", [(start, base), (stop, base), (stop, top), (start, top)],
                                        (BACK_FACE, BACK_DEPTH), materials, 0.0022))
        for start, stop, low, high in ((cut - 0.0032, cut + 0.0032, base, top), (-0.506, 0.506, top, top + 0.0072)):
            joint = [(start, low), (stop, low), (stop, high), (start, high)]
            pieces.append(ashlar_prism("Recessed backing joint", joint, (BACK_FACE + 0.004, BACK_DEPTH), materials, 0, 2))
    cap = [(-0.506, 0.676), (0.506, 0.676), (0.395, 0.793), (0.195, 0.864), (0, 0.892),
           (-0.195, 0.864), (-0.395, 0.793)]
    pieces.append(ashlar_prism("Upper backing infill", cap, (BACK_FACE, BACK_DEPTH), materials, 0.0023))
    return pieces


def preview(scene):
    material = masonry.material("Review plaster background", (0.043, 0.048, 0.052), (0.097, 0.106, 0.115), 0.89, 24)
    bpy.ops.mesh.primitive_cube_add(size=2, location=(0.49, 0, 0.45))
    wall = bpy.context.object
    wall.scale = (0.102, 1.25, 1.35)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    wall.data.materials.append(material)
    target = Vector((0.075, 0, 0.43))
    bpy.ops.object.camera_add(location=(-2.19, -1.09, 1.24))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 1.42
    scene.camera = camera
    for placement, power, width, color in (
        ((-1.29, -0.81, 1.31), 137, 0.76, (1.0, 0.87, 0.71)),
        ((-0.93, 1.1, 0.85), 92, 0.91, (0.76, 0.87, 1.0)),
        ((-0.34, 0.13, 1.62), 46, 0.63, (0.94, 0.97, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=placement)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, width, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Niche review environment")
    scene.world.color = (0.10, 0.11, 0.12)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 980, 900
    scene.render.filepath = str(ROOT / "DungeonRestNicheStudy.png")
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
    parts = [shelf(materials)] + side_courses(materials) + back_courses(materials)
    for index in range(7):
        first, last = pi * index / 7, pi * (index + 1) / 7
        parts.append(arch(first + 0.007, last - 0.007, index, materials))
        if index:
            parts.append(arch(first - 0.0072, first + 0.0072, index, materials, mortar=True))
    niche = masonry.finalize(NAME, parts)
    niche["mount_datum"] = "Room-facing -X, origin at wall plane, Z=0 underside of the shelf. Mount relative to target shelf height."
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
    assert bpy.data.objects[NAME]["mount_datum"].startswith("Room-facing -X")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1 and len(obj.data.materials) == 3
    assert {face.material_index for face in obj.data.polygons} == {0, 1, 2}
    assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
    assert all(-1e-5 <= value <= 1.00001 for loop in obj.data.uv_layers["UV1"].data for value in loop.uv)
    assert obj.matrix_world.translation.length < 1e-5
    points = [obj.matrix_world @ vertex.co for vertex in obj.data.vertices]
    assert abs(min(point.z for point in points)) < 1e-5
    assert all(abs(actual - wanted) < 0.004 for actual, wanted in zip(obj.dimensions, (0.504, 1.098, 0.897)))
    tree = BVHTree.FromPolygons(points, [tuple(face.vertices) for face in obj.data.polygons])
    for y in (-0.32, -0.23, -0.10, 0.0, 0.15, 0.245, 0.32):
        for z in (0.13, 0.25, 0.42, 0.52, 0.61, 0.66):
            hit = tree.ray_cast((-0.20, y, z), (1, 0, 0), 0.8)[0]
            assert hit is not None and BACK_FACE - 0.003 <= hit.x <= BACK_FACE + 0.008, (y, z, hit)
    for x in (-0.085, 0.005, 0.125, 0.231):
        for y in (-0.28, -0.1, 0.0, 0.21, 0.32):
            hit = tree.ray_cast((x, y, 0.38), (0, 0, -1), 0.38)[0]
            assert hit is not None and 0.097 < hit.z < 0.116, (x, y, hit)
    obj.data.calc_loop_triangles()
    triangles = len(obj.data.loop_triangles)
    assert triangles < 3000, triangles
    print(f"VERIFIED Blender reopen and FBX round trip, {tuple(round(v, 4) for v in obj.dimensions)} m, {triangles} triangles")
    print("VERIFIED 42 recess and closed-back checks, 20 shelf intersections, wall-base pivot, three slots, UV0/UV1")


if __name__ == "__main__":
    verify(build())
