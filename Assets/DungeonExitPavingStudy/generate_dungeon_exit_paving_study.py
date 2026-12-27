"""Build one reusable original limestone exit landing and verify its FBX.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Snap at 1.20 m along X and 1.80 m along Y. Pivot at centre of the bedding face.
"""

from importlib.util import module_from_spec, spec_from_file_location
from pathlib import Path
from random import Random
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parent
NAME = "SM_DungeonExitLimestonePaving"
SOURCE = ROOT / "DungeonExitPavingStudy.blend"
HELPERS_PATH = ROOT.parent / "DungeonDoorwayStudy" / "generate_dungeon_doorway_study.py"
HELPERS_SPEC = spec_from_file_location("doorway_study", HELPERS_PATH)
masonry = module_from_spec(HELPERS_SPEC)
sys.dont_write_bytecode = True
HELPERS_SPEC.loader.exec_module(masonry)

LENGTH = 1.20
WIDTH = 1.80
BED_TOP = 0.075
TOP = 0.091


def ashlar(name, near, far, left, right, variant, rng, materials, chipped):
    middle_x, middle_y = (near + far) / 2, (left + right) / 2
    outline = [(near, left), (middle_x, left), (far, left), (far, middle_y),
               (far, right), (middle_x, right), (near, right), (near, middle_y)]
    rings = []
    for z, setback in ((0.051, 0.001), (TOP - 0.008, 0.001), (TOP, 0.004)):
        ring = []
        for index, (x, y) in enumerate(outline):
            inside_x = 1 if x < middle_x else (-1 if x > middle_x else 0)
            inside_y = 1 if y < middle_y else (-1 if y > middle_y else 0)
            loss = 0.0
            if z == TOP and chipped and index == 7:
                loss = 0.011
            height = z if z < TOP else z + rng.uniform(-0.0026, 0.0030) - loss * 0.45
            ring.append((x + inside_x * (setback + loss), y + inside_y * setback, height))
        rings.append(ring)
    vertices = [point for ring in rings for point in ring]
    # A shallow broad dish breaks up reflections on the tread without producing
    # a visible radial crown. The worn centre remains free of steps and catches.
    vertices.append((middle_x, middle_y, TOP - 0.0017 - (0.0008 if variant else 0)))
    count = len(outline)
    faces = [tuple(reversed(range(count)))]
    groups = [variant]
    for index in range(count):
        nxt = (index + 1) % count
        faces.extend(((index, nxt, count + nxt, count + index),
                      (count + index, count + nxt, 2 * count + nxt, 2 * count + index),
                      (2 * count + index, 2 * count + nxt, 3 * count)))
        groups.extend((variant, 2 if chipped and index in (6, 7) else variant, variant))
    obj = masonry.mesh(name, vertices, faces, materials, groups)
    bpy.context.view_layer.objects.active = obj
    bevel = obj.modifiers.new("Softened dressed edges", "BEVEL")
    bevel.width = 0.0019
    bevel.segments = 1
    bevel.limit_method = "ANGLE"
    bevel.angle_limit = 0.82
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    return obj


def review(scene, panel):
    repeated = panel.copy()
    repeated.name = "Review only: second module at 1.2 m pitch"
    bpy.context.collection.objects.link(repeated)
    repeated.location.x = LENGTH

    color = (0.046, 0.047, 0.042)
    ground = masonry.material("Review ground", color, (0.085, 0.082, 0.071), 0.92, 17)
    bpy.ops.mesh.primitive_plane_add(size=20)
    bpy.context.object.data.materials.append(ground)
    target = Vector((0.56, -0.04, 0.055))
    bpy.ops.object.camera_add(location=(2.75, -2.35, 2.25))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 3.38
    scene.camera = camera
    for placement, power, width, color in (
        ((-0.82, -1.77, 1.26), 183, 1.02, (1.0, 0.89, 0.75)),
        ((2.15, 1.6, 2.14), 230, 1.7, (0.78, 0.88, 1.0)),
        ((1.7, -0.74, 2.61), 102, 1.45, (0.95, 0.98, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=placement)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, width, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Paving review environment")
    scene.world.color = (0.11, 0.12, 0.13)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1100, 826
    scene.render.filepath = str(ROOT / "DungeonExitPavingStudy.png")
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    materials = [
        masonry.material("DoorwayStudy_Ashlar", (0.105, 0.110, 0.107), (0.30, 0.297, 0.274), 0.82, 33),
        masonry.material("Paving_MottledLimestone", (0.089, 0.091, 0.082), (0.259, 0.250, 0.218), 0.85, 30),
        masonry.material("DoorwayStudy_FreshFracture", (0.14, 0.141, 0.128), (0.385, 0.359, 0.304), 0.86, 53),
        masonry.material("Paving_MineralBedding", (0.059, 0.051, 0.041), (0.128, 0.111, 0.085), 0.92, 61),
    ]
    edge = [(-WIDTH / 2, 0), (WIDTH / 2, 0), (WIDTH / 2, BED_TOP), (-WIDTH / 2, BED_TOP)]
    base = masonry.loft("Mineral bed with recessed joints", [[(x, y, z) for y, z in edge] for x in (-LENGTH / 2, LENGTH / 2)], materials)
    for face in base.data.polygons:
        face.material_index = 3
    pieces = [base]
    rng = Random(7341)
    courses = (-0.60, -0.194, 0.201, 0.60)
    spans = ((-0.90, -0.61, -0.052, 0.49, 0.90), (-0.90, -0.43, 0.102, 0.613, 0.90),
             (-0.90, -0.65, -0.21, 0.27, 0.69, 0.90))
    for row, (near, far) in enumerate(zip(courses, courses[1:])):
        for index, (left, right) in enumerate(zip(spans[row], spans[row][1:])):
            chipped = (row, index) in ((0, 2), (2, 1))
            pieces.append(ashlar(f"Dressed paving / course {row + 1}, stone {index + 1}", near + 0.0039,
                                 far - 0.0039, left + 0.0042, right - 0.0042, int((row * 3 + index * 2) % 5 <= 1),
                                 rng, materials, chipped))
    panel = masonry.finalize(NAME, pieces)
    panel["placement"] = "Repeat every 1200 mm (X) and 1800 mm (Y); floor-base pivot; tread approx. 90 mm high"
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        review(scene, panel)
    return path


def verify(path):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert bpy.data.objects[NAME]["placement"].startswith("Repeat every 1200 mm")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1 and len(obj.data.materials) == 4
    assert {face.material_index for face in obj.data.polygons} == {0, 1, 2, 3}
    assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
    assert all(-1e-5 <= value <= 1.00001 for loop in obj.data.uv_layers["UV1"].data for value in loop.uv)
    assert obj.matrix_world.translation.length < 1e-5
    points = [obj.matrix_world @ v.co for v in obj.data.vertices]
    assert abs(min(point.z for point in points)) < 1e-5
    assert abs(obj.dimensions.x - LENGTH) < 1e-5 and abs(obj.dimensions.y - WIDTH) < 1e-5
    tree = BVHTree.FromPolygons(points, [tuple(polygon.vertices) for polygon in obj.data.polygons])

    def grade(x, y):
        hit = tree.ray_cast((x, y, 0.19), (0, 0, -1), 0.19)[0]
        assert hit is not None, (x, y)
        return hit.z

    for row in range(-9, 10):
        for col in range(-12, 13):
            assert BED_TOP - 0.0001 <= grade(row * 0.061, col * 0.071) < 0.095
    for y in (-0.86, -0.52, -0.124, 0.277, 0.73, 0.861):
        assert abs(grade(-0.5985, y) - grade(0.5985, y)) < 1e-5
    for x in (-0.57, -0.275, 0.151, 0.39, 0.55):
        assert abs(grade(x, -0.898) - grade(x, 0.898)) < 1e-5
    obj.data.calc_loop_triangles()
    triangles = len(obj.data.loop_triangles)
    assert triangles < 1500, triangles
    print(f"VERIFIED Blender reopen and FBX round trip at {tuple(round(v, 4) for v in obj.dimensions)} m, {triangles} triangles")
    print("VERIFIED seamless mineral bedding on both snap axes, 475 supported floor samples, 4 material slots, base pivot and UV0/UV1")


if __name__ == "__main__":
    verify(build())
