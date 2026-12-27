"""Create an original splayed medieval limestone window module and verify its FBX.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Exterior is -X. Interior is +X. The floor datum is the centre of the wall plane.
"""

from importlib.util import module_from_spec, spec_from_file_location
from math import cos, pi, sin
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parent
NAME = "SM_DungeonEmbrasureStudy"
SOURCE = ROOT / "DungeonEmbrasureStudy.blend"
HELPERS_PATH = ROOT.parent / "DungeonDoorwayStudy" / "generate_dungeon_doorway_study.py"
HELPERS_SPEC = spec_from_file_location("doorway_study", HELPERS_PATH)
masonry = module_from_spec(HELPERS_SPEC)
sys.dont_write_bytecode = True
HELPERS_SPEC.loader.exec_module(masonry)

THICKNESS = 0.45
COURSE = masonry.COURSE
SPRING = 1.948
SILL = 0.776
EXTERIOR_HALF_WIDTH = 0.283
INTERIOR_HALF_WIDTH = 0.477
RING_DEPTH = 0.188
SECTIONS = (-0.225, -0.211, 0.204, 0.225)


def interpolate(x, exterior, interior):
    return exterior + ((x + THICKNESS / 2) / THICKNESS) * (interior - exterior)


def half_width(x):
    return interpolate(x, EXTERIOR_HALF_WIDTH, INTERIOR_HALF_WIDTH)


def sill(materials):
    # The weather-side bed falls toward the daylight; its top is highest inside.
    x_sections = (-0.235, -0.197, 0.186, 0.230)
    rings = []
    for x in x_sections:
        z = interpolate(x, 0.723, SILL)
        rings.append([(x, -0.72, 0.610), (x, 0.72, 0.610), (x, 0.72, z),
                      (x, 0.26, z + 0.001), (x, -0.31, z - 0.001), (x, -0.72, z)])
    return masonry.loft("Sloped single-stone sill", rings, materials, bevel_width=0.0054)


def jamb(side, index, bottom, top, materials, mortar=False):
    # Alternating stagger on the outside edge keys into neighbouring flat masonry.
    chipped = side < 0 and index == 2 and not mortar
    end = 0.647 if mortar else (0.665, 0.724, 0.663, 0.696)[index]
    rings = []
    for x in ((-0.211, 0.204) if mortar else SECTIONS):
        low = bottom if index or mortar else interpolate(x, 0.723, SILL) + 0.003
        reveal = half_width(x) + (0.014 if mortar else 0.0)
        outline = [(reveal, low), (end, low), (end, top), (reveal, top)]
        if chipped:
            amount = interpolate(x, 0.003, 0.023)
            outline.extend([(reveal, top - 0.062), (reveal + amount, top - 0.096),
                            (reveal + 0.006, top - 0.122), (reveal, top - 0.146)])
        rings.append([(x, side * y, z) for y, z in outline])
    result = masonry.loft(f"Splayed jamb {side:+} course {index + 1}", rings, materials,
                          assign=lambda section, face: 1 if chipped and face in (4, 5, 6) else 0,
                          bevel_width=0.0 if mortar else 0.004 + (0.001 if index == 1 else 0))
    if mortar:
        for face in result.data.polygons:
            face.material_index = 2
    return result


def arch_wedge(first, last, index, materials, mortar=False):
    rings = []
    sections = (-0.198, 0.199) if mortar else SECTIONS
    for x in sections:
        half = half_width(x)
        rise = interpolate(x, 0.222, 0.279)
        lip = 0.004 if index % 4 == 0 else 0.0
        width = RING_DEPTH + lip
        angles = (first, (first + last) / 2, last)
        radii = ((half, rise), (half + width, rise + 0.158 + lip))
        if mortar:
            radii = ((half + 0.012, rise + 0.012), (half + width - 0.012, rise + 0.144))
        boundary = [(radii[0], theta) for theta in angles] + [(radii[1], theta) for theta in reversed(angles)]
        rings.append([(x, radius_y * cos(theta), SPRING + radius_z * sin(theta))
                      for (radius_y, radius_z), theta in boundary])
    return masonry.loft(f"{'Radial lime joint' if mortar else 'Splayed voussoir'} {index + 1}", rings, materials,
                        assign=(lambda _section, _face: 2) if mortar else None,
                        bevel_width=0.0 if mortar else 0.0042)


def reviewed_render(scene):
    bpy.ops.mesh.primitive_plane_add(size=100)
    floor = masonry.material("Review floor", (0.048, 0.053, 0.06), (0.048, 0.053, 0.06), 0.9)
    bpy.context.object.data.materials.append(floor)
    target = Vector((0.02, 0.0, 1.20))
    bpy.ops.object.camera_add(location=(4.0, -2.4, 2.63))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 3.02
    scene.camera = camera
    for location, energy, size, color in (
        ((2.1, -2.8, 3.25), 430, 2.6, (1.0, 0.89, 0.76)),
        ((2.3, 2.0, 2.55), 235, 1.8, (0.82, 0.88, 1.0)),
        ((-2.1, 0.71, 2.5), 420, 2.4, (0.72, 0.85, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = energy, size, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Window review environment")
    scene.world.color = (0.105, 0.11, 0.12)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 22
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 900, 960
    scene.render.filepath = str(ROOT / "DungeonEmbrasureStudy.png")
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    materials_match = (
        ("DoorwayStudy_Ashlar", (0.105, 0.110, 0.107), (0.30, 0.297, 0.274), 0.82, 33),
        ("DoorwayStudy_FreshFracture", (0.14, 0.141, 0.128), (0.385, 0.359, 0.304), 0.86, 53),
        ("DoorwayStudy_LimeJoint", (0.052, 0.053, 0.047), (0.163, 0.158, 0.131), 0.91, 62),
    )
    materials = [masonry.material(*entry) for entry in materials_match]
    pieces = [sill(materials)]
    plinth_outline = [(-0.225, -0.695), (0.225, -0.695), (0.225, 0.695), (-0.225, 0.695)]
    # Two rough backing courses carry the sill. A staggered central joint avoids a continuous seam.
    for course, cut in enumerate((-0.102, 0.184)):
        base, top = ((0, 0.291), (0.298, 0.606))[course]
        for start, finish in ((-0.695, cut - 0.003), (cut + 0.003, 0.695)):
            outline = [(x, start if y < 0 else finish) for x, y in plinth_outline]
            pieces.append(masonry.loft("Load-bearing sill course", [[(x, y, z) for x, y in outline]
                                         for z in (base, top)], materials, bevel_width=0.0055))
        for start, finish, low, high in ((cut - 0.0032, cut + 0.0032, base + 0.001, top - 0.001),
                                         (-0.680, 0.680, top - 0.0002, top + (0.0072 if course == 0 else 0.0042))):
            outline = [(-0.210, start), (0.209, start), (0.209, finish), (-0.210, finish)]
            joint = masonry.loft("Recessed sill bedding", [[(x, y, z) for x, y in outline]
                                 for z in (low, high)], materials)
            for face in joint.data.polygons:
                face.material_index = 2
            pieces.append(joint)
    jamb_bounds = ((0.78, 1.018), (1.025, 1.352), (1.358, 1.682), (1.688, SPRING - 0.004))
    for side in (-1, 1):
        for index, (bottom, top) in enumerate(jamb_bounds):
            pieces.append(jamb(side, index, bottom, top, materials))
            if index:
                pieces.append(jamb(side, index, jamb_bounds[index - 1][1] - 0.0001,
                                   bottom + 0.0001, materials, mortar=True))
    for index in range(9):
        first, last = pi * index / 9, pi * (index + 1) / 9
        pieces.append(arch_wedge(first + 0.008, last - 0.008, index, materials))
        if index:
            joint = arch_wedge(first - 0.0082, first + 0.0082, index, materials, mortar=True)
            for face in joint.data.polygons:
                face.material_index = 2
            pieces.append(joint)

    obj = masonry.finalize(NAME, pieces)
    obj["orientation"] = "-X weather face, +X splayed room face; floor datum at wall centre"
    obj["usable_opening"] = "550 x 1150 mm lower clear opening, approximately 950 mm interior width"
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        reviewed_render(scene)
    return path


def verify(path):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert "splayed room face" in bpy.data.objects[NAME]["orientation"]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1 and len(obj.data.materials) == 3
    assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
    assert all(-1e-5 <= value <= 1.00001 for loop in obj.data.uv_layers["UV1"].data for value in loop.uv)
    assert obj.matrix_world.translation.length < 1e-5
    vertices = [obj.matrix_world @ vertex.co for vertex in obj.data.vertices]
    assert abs(min(vertex.z for vertex in vertices)) < 1e-5
    assert abs(obj.dimensions.x - 0.465) < 1e-4
    tree = BVHTree.FromPolygons(vertices, [tuple(face.vertices) for face in obj.data.polygons])
    for ilat in range(-11, 12):
        for iz in range(24):
            y, z = ilat * 0.025, 0.783 + iz * 0.05
            assert tree.ray_cast((-0.55, y, z), (1, 0, 0), 1.1)[0] is None, (y, z)
    for x, expected in ((-0.212, 0.2886), (0.213, 0.4718)):
        for direction in (-1, 1):
            hit = tree.ray_cast((x, 0, 1.43), (0, direction, 0), 1.1)[0]
            assert hit is not None and abs(abs(hit.y) - expected) < 0.008, (x, hit)
    obj.data.calc_loop_triangles()
    triangles = len(obj.data.loop_triangles)
    assert triangles < 2800, triangles
    print(f"VERIFIED Blender reopen and FBX round trip, {tuple(round(v, 4) for v in obj.dimensions)} m, {triangles} triangles")
    print("VERIFIED 552 unobstructed aperture rays over 0.55 × 1.15 m, splayed jambs, floor pivot, three slots, UV0/UV1")


if __name__ == "__main__":
    verify(build())
