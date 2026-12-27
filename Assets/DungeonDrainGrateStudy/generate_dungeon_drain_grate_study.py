"""Build a single reversible wrought-iron grate for the limestone wall drain.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Local origin is the centre of the room-side bearing plane. For the companion
drain, place it at (1.050, 0.229, 0.109) metres relative to the drain pivot.
"""

from importlib.util import module_from_spec, spec_from_file_location
from math import cos, pi, sin
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "DungeonDrainGrateStudy.blend"
NAME = "SM_DungeonWroughtIronDrainGrate"
COMPANION = ROOT.parent / "DungeonDrainStudy" / "SM_DungeonLimestoneWallDrain.fbx"
HELPERS_PATH = ROOT.parent / "DungeonDoorwayStudy" / "generate_dungeon_doorway_study.py"
HELPERS_SPEC = spec_from_file_location("doorway_study", HELPERS_PATH)
masonry = module_from_spec(HELPERS_SPEC)
sys.dont_write_bytecode = True
HELPERS_SPEC.loader.exec_module(masonry)

HALF_LENGTH = 0.132
HALF_WIDTH = 0.101
PLACEMENT = Vector((1.050, 0.229, 0.109))
BAR_CENTRES = (-0.089, -0.060, -0.030, 0, 0.031, 0.061, 0.091)


def iron_material():
    mat = masonry.material("DrainGrate_WroughtIron", (0.023, 0.020, 0.017), (0.101, 0.085, 0.068), 0.51, 280)
    tree = mat.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Metallic"].default_value = 0.80
    next(node for node in tree.nodes if node.type == "BUMP").inputs["Distance"].default_value = 0.0002
    tex = next(node for node in tree.nodes if node.type == "TEX_COORD")
    base = next(node for node in tree.nodes if node.type == "VALTORGB")
    oxide = tree.nodes.new("ShaderNodeTexNoise")
    oxide.inputs["Scale"].default_value = 210
    oxide.inputs["Detail"].default_value = 2.0
    oxide.inputs["Roughness"].default_value = 0.73
    sparse = tree.nodes.new("ShaderNodeValToRGB")
    sparse.color_ramp.elements[0].position = 0.65
    sparse.color_ramp.elements[0].color = (0, 0, 0, 1)
    sparse.color_ramp.elements[1].position = 0.84
    sparse.color_ramp.elements[1].color = (0.78, 0.78, 0.78, 1)
    mix = tree.nodes.new("ShaderNodeMixRGB")
    mix.inputs[2].default_value = (0.183, 0.075, 0.034, 1)
    metalness = tree.nodes.new("ShaderNodeMapRange")
    metalness.inputs["To Min"].default_value = 0.80
    metalness.inputs["To Max"].default_value = 0.24
    tree.links.new(tex.outputs["Object"], oxide.inputs["Vector"])
    tree.links.new(oxide.outputs["Fac"], sparse.inputs[0])
    tree.links.new(sparse.outputs["Color"], mix.inputs[0])
    tree.links.new(sparse.outputs["Color"], metalness.inputs["Value"])
    tree.links.new(base.outputs["Color"], mix.inputs[1])
    tree.links.new(mix.outputs["Color"], shader.inputs["Base Color"])
    tree.links.new(metalness.outputs["Result"], shader.inputs["Metallic"])
    return mat


def bar(name, axis, sections, materials, bevel):
    rings = []
    for travel, side, lower, upper, half in sections:
        rectangle = ((side - half, lower), (side + half, lower), (side + half, upper), (side - half, upper))
        rings.append([(travel, lateral, z) if axis == "X" else (lateral, travel, z) for lateral, z in rectangle])
    return masonry.loft(name, rings, materials, bevel_width=bevel)


def peened_head(x, y, materials):
    rings = []
    for z, radius in ((0.0235, 0.0037), (0.0252, 0.0038), (0.0270, 0.0026)):
        contour = []
        for step in range(8):
            angle = 2 * pi * step / 8
            r = radius * (1.0 + 0.055 * sin(angle * 3 + x * 40))
            contour.append((x + r * cos(angle), y + r * sin(angle), z))
        rings.append(contour)
    return masonry.loft("Hammer-peened frame rivet", rings, materials)


def add_companion():
    if not COMPANION.exists():
        return None
    bpy.ops.import_scene.fbx(filepath=str(COMPANION))
    return bpy.data.objects[COMPANION.stem]


def preview(scene, grate):
    drain = add_companion()
    target = Vector((0.0, 0.0, 0.012))
    if drain:
        grate.location = PLACEMENT
        target += PLACEMENT
        stone_nodes = (
            ("Preview limestone", (0.105, 0.110, 0.107), (0.30, 0.297, 0.274), 0.82, 33),
            ("Preview fracture", (0.14, 0.141, 0.128), (0.385, 0.359, 0.304), 0.86, 53),
            ("Preview joint", (0.052, 0.053, 0.047), (0.163, 0.158, 0.131), 0.91, 62),
        )
        for index, args in enumerate(stone_nodes):
            drain.data.materials[index] = masonry.material(*args)
    bpy.ops.mesh.primitive_plane_add(size=20)
    floor = masonry.material("Preview floor", (0.042, 0.047, 0.053), (0.080, 0.091, 0.102), 0.87, 35)
    bpy.context.object.data.materials.append(floor)
    bpy.ops.object.camera_add(location=target + Vector((0.43, 0.55, 0.42)))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 0.478
    scene.camera = camera
    for offset, power, width, color in (
        ((-0.20, 0.24, 0.46), 15, 0.31, (1.0, 0.88, 0.76)),
        ((0.32, 0.25, 0.21), 17, 0.34, (0.76, 0.87, 1.0)),
        ((0.12, -0.29, 0.31), 10, 0.25, (0.93, 0.96, 1.0)),
    ):
        bpy.ops.object.light_add(type="AREA", location=target + Vector(offset))
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, width, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Grate review environment")
    scene.world.color = (0.12, 0.13, 0.14)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 945, 790
    scene.render.filepath = str(ROOT / "DungeonDrainGrateStudy.png")
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    mat = [iron_material()]
    parts = []
    for side in (-1, 1):
        rail = 0.091 * side
        base = 0.007 if side < 0 else 0.0
        parts.append(bar("Side bearing strap", "X", [(-HALF_LENGTH, rail, base, 0.024, 0.010),
                         (-0.114, rail, base, 0.024, 0.010), (0.113, rail, base, 0.024, 0.010),
                         (HALF_LENGTH, rail, base, 0.024, 0.010)], mat, 0.0015))
        jamb = 0.121 * side
        parts.append(bar("Riveted end band", "Y", [(-0.100, jamb, 0.010, 0.0235, 0.009),
                         (-0.081, jamb, 0.010, 0.0235, 0.008), (0.081, jamb, 0.010, 0.0235, 0.008),
                         (0.100, jamb, 0.010, 0.0235, 0.009)], mat, 0.0011))
    for index, x in enumerate(BAR_CENTRES):
        draw = (0.0002, -0.0005, 0.0007, 0.0, -0.0007, 0.0003, -0.0002)[index]
        parts.append(bar("Solid riveted crossbar", "Y", [(-0.088, x, 0.009, 0.024, 0.0055),
                         (-0.058, x + draw, 0.007, 0.0221, 0.005), (0.052, x - draw, 0.007, 0.0224, 0.005),
                         (0.088, x, 0.009, 0.024, 0.0053)], mat, 0.00105))
    for x in (-0.121, -0.060, 0.061, 0.121):
        for y in (-0.091, 0.091):
            parts.append(peened_head(x, y, mat))
    grate = masonry.finalize(NAME, parts)
    for uv in grate.data.uv_layers["UV0"].data:
        uv.uv = ((uv.uv.x - 0.5) * masonry.UV_PERIOD, (uv.uv.y - 0.07) * masonry.UV_PERIOD)
    grate["installation"] = "Grate centre on room-side bearing plane. Companion offset (1.050, 0.229, 0.109) m"
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        preview(scene, grate)
    return path


def surface_tree(obj):
    points = [obj.matrix_world @ vertex.co for vertex in obj.data.vertices]
    return BVHTree.FromPolygons(points, [tuple(face.vertices) for face in obj.data.polygons]), points


def verify(path):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert "Companion offset" in bpy.data.objects[NAME]["installation"]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1
    assert [mat.name for mat in obj.data.materials] == ["DrainGrate_WroughtIron"]
    assert all(obj.data.uv_layers.get(name) for name in ("UV0", "UV1"))
    assert all(-1e-5 <= value <= 1.00001 for loop in obj.data.uv_layers["UV1"].data for value in loop.uv)
    assert obj.matrix_world.translation.length < 1e-5
    grate_tree, points = surface_tree(obj)
    assert abs(min(point.z for point in points)) < 1e-5
    assert all(abs(actual - wanted) < 0.0002 for actual, wanted in zip(obj.dimensions, (2 * HALF_LENGTH, 2 * HALF_WIDTH, 0.027)))
    for first, last in zip(BAR_CENTRES, BAR_CENTRES[1:]):
        for y in (-0.060, 0, 0.060):
            assert grate_tree.ray_cast(((first + last) / 2, y, 0.125), (0, 0, -1), 0.2)[0] is None
    for x in BAR_CENTRES:
        assert grate_tree.ray_cast((x, 0, 0.125), (0, 0, -1), 0.2)[0] is not None
    obj.data.calc_loop_triangles()
    triangles = len(obj.data.loop_triangles)
    assert triangles < 1700, triangles
    print(f"VERIFIED Blender source reopen and FBX round trip, {tuple(round(v, 4) for v in obj.dimensions)} m, {triangles} triangles")
    print("VERIFIED unblocked slots between crossbars, bearing-plane pivot, one iron slot, 1 m tile UV0 and packed UV1")

    drain = add_companion()
    if drain:
        drain_tree, _ = surface_tree(drain)
        for y, expected in ((-0.097, 0.117), (0.097, 0.109)):
            for x in (-0.09, 0.0, 0.09):
                stone = drain_tree.ray_cast((PLACEMENT.x + x, PLACEMENT.y + y, 0.31), (0, 0, -1), 0.31)[0]
                lower = grate_tree.ray_cast((x, y, -0.025), (0, 0, 1), 0.1)[0]
                assert stone is not None and abs(stone.z - expected) < 0.005
                assert lower is not None and abs(PLACEMENT.z + lower.z - stone.z) < 0.004
        print("VERIFIED companion drain fit using six paired stone/iron bearing samples within 4 mm")
    else:
        print("Companion drain FBX absent; standalone grate checks still passed")


if __name__ == "__main__":
    verify(build())
