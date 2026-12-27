"""Build and verify the reversible, bonded WarlockStory dungeon wall return.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
The floor pivot is the exterior corner. The two limbs extend along +X and +Y.
The masonry and UV helpers come from the adjoining doorway study in this repo.
"""

from importlib.util import module_from_spec, spec_from_file_location
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parent
NAME = "SM_DungeonAshlarWallReturn"
SOURCE = ROOT / "DungeonWallEndStudy.blend"
HELPERS_PATH = ROOT.parent / "DungeonDoorwayStudy" / "generate_dungeon_doorway_study.py"
HELPERS_SPEC = spec_from_file_location("doorway_study", HELPERS_PATH)
doorway = module_from_spec(HELPERS_SPEC)
sys.dont_write_bytecode = True
HELPERS_SPEC.loader.exec_module(doorway)

COURSE = doorway.COURSE
COURSES = 7
LENGTH_X = 1.44
LENGTH_Y = 0.96
THICKNESS = 0.40
JOINT = 0.008


def stone(name, bounds, base, top, materials, chip=False, mortar=False):
    x0, x1, y0, y1 = bounds
    outline = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    if chip:
        # Small planar losses at an exposed quoin arris. The bed faces retain a
        # useful bearing area, with fracture faces distinct from dressed stone.
        outline = [(x0 + 0.038, y0), (x1, y0), (x1, y1), (x0, y1), (x0, y0 + 0.035)]
    rings = [[(x, y, z) for x, y in outline] for z in (base, top)]
    result = doorway.loft(name, rings, materials,
                          assign=lambda ring, side: 1 if chip and side == 4 else 0,
                          bevel_width=0 if mortar else (0.007 if chip else 0.0047))
    if mortar:
        for face in result.data.polygons:
            face.material_index = 2
    return result


def bond_course(course, materials):
    base = course * COURSE + (JOINT / 2 if course else 0.0)
    top = (course + 1) * COURSE - JOINT / 2
    # Alternate a long stretcher through the external quoin in each direction.
    # The perpendicular limb then starts against its flank and the joint is
    # covered by a full quoin on the next course.
    if course % 2:
        x_limits, y_limits = [THICKNESS, 0.79, 1.13, LENGTH_X], [0.0, 0.54, LENGTH_Y]
    else:
        x_limits, y_limits = [0.0, 0.57, 1.02, LENGTH_X], [THICKNESS, 0.69, LENGTH_Y]
    stones = []
    for direction, limits, extent in (("X", x_limits, LENGTH_X), ("Y", y_limits, LENGTH_Y)):
        for index, (start, end) in enumerate(zip(limits, limits[1:])):
            along = (start + (JOINT / 2 if start > 0 else 0), end - (JOINT / 2 if end < extent else 0))
            breadth = THICKNESS - (JOINT / 2 if index == 0 and start == 0 else 0)
            bounds = (*along, 0, breadth) if direction == "X" else (0, breadth, *along)
            stones.append(stone(f"Course {course + 1:02} / {direction} stone {index + 1}",
                                bounds, base, top, materials, chip=start == 0 and course in (1, 4)))

        # Recessed perpend mortar. Limit it to the intersection of the two
        # masonry edges, so it never projects through the dressed faces.
        for joint in limits[:-1]:
            if joint == 0:
                continue
            near, far = joint - JOINT * 0.51, joint + JOINT * 0.51
            bounds = (near, far, 0.018, THICKNESS - 0.018) if direction == "X" else (0.018, THICKNESS - 0.018, near, far)
            stones.append(stone("Recessed perpend", bounds, base, top, materials, mortar=True))

    if course:
        d = 0.014
        outline = [(d, d), (LENGTH_X - d, d), (LENGTH_X - d, THICKNESS - d),
                   (THICKNESS - d, THICKNESS - d), (THICKNESS - d, LENGTH_Y - d), (d, LENGTH_Y - d)]
        bed = doorway.loft("Recessed L-shaped lime bed",
                           [[(x, y, z) for x, y in outline] for z in (base - JOINT * 1.02, base + 0.0002)], materials)
        for face in bed.data.polygons:
            face.material_index = 2
        stones.append(bed)
    return stones


def preview(scene):
    bpy.ops.mesh.primitive_plane_add(size=160)
    floor = doorway.material("Review floor", (0.052, 0.060, 0.067), (0.052, 0.060, 0.067), 0.87)
    bpy.context.object.data.materials.append(floor)
    target = Vector((0.61, 0.32, 1.19))
    bpy.ops.object.camera_add(location=(-4.0, -5.7, 3.65))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 3.56
    scene.camera = camera
    for location, energy, size, color in (
        ((3.7, 0.1, 4.5), 540, 3.0, (1.0, 0.88, 0.75)),
        ((0.1, 4.2, 3.3), 380, 3.1, (0.75, 0.86, 1.0)),
        ((-2.0, -1.4, 4.0), 590, 2.6, (0.85, 0.92, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = energy, size, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Material review environment")
    scene.world.color = (0.11, 0.12, 0.14)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 22
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 920, 960
    output = ROOT.parents[1] / "Saved" / "Artifacts" / "DungeonWallEndStudy.png"
    output.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(output)
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    # Mirror the doorway names so future review can use the same materials.
    materials = [
        doorway.material("DoorwayStudy_Ashlar", (0.105, 0.110, 0.107), (0.30, 0.297, 0.274), 0.82, 33),
        doorway.material("DoorwayStudy_FreshFracture", (0.14, 0.141, 0.128), (0.385, 0.359, 0.304), 0.86, 53),
        doorway.material("DoorwayStudy_LimeJoint", (0.052, 0.053, 0.047), (0.163, 0.158, 0.131), 0.91, 62),
    ]
    model = doorway.finalize(NAME, [stone for course in range(COURSES) for stone in bond_course(course, materials)])
    model["masonry_bond"] = "Alternating long quoins, 364 mm course, 400 mm nominal wall thickness"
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
    assert bpy.data.objects[NAME]["masonry_bond"].startswith("Alternating")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1 and len(obj.data.materials) == 3
    assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
    assert all(-1e-5 <= component <= 1.00001 for loop in obj.data.uv_layers["UV1"].data for component in loop.uv)
    assert obj.matrix_world.translation.length < 1e-5
    vertices = [obj.matrix_world @ vertex.co for vertex in obj.data.vertices]
    for axis in range(3):
        assert abs(min(vertex[axis] for vertex in vertices)) < 1e-4
    expected = (LENGTH_X, LENGTH_Y, COURSES * COURSE - JOINT / 2)
    assert all(abs(actual - wanted) < 1e-4 for actual, wanted in zip(obj.dimensions, expected))
    tree = BVHTree.FromPolygons(vertices, [tuple(face.vertices) for face in obj.data.polygons])
    for position in ((0.2, 0.2), (1.22, 0.2), (0.2, 0.89), (0.85, 0.67)):
        x, y = position
        hit = tree.ray_cast((x, y, 3.0), (0, 0, -1), 3.1)[0]
        assert (hit is None) == (x > THICKNESS and y > THICKNESS)
    obj.data.calc_loop_triangles()
    triangles = len(obj.data.loop_triangles)
    assert triangles < 2200, triangles
    print(f"VERIFIED source reopen and FBX return, {tuple(round(v, 4) for v in obj.dimensions)} m, {triangles} triangles")
    print("VERIFIED both wall limbs, an unobstructed inside corner, floor pivot, three slots and UV0/UV1")


if __name__ == "__main__":
    verify(build())
