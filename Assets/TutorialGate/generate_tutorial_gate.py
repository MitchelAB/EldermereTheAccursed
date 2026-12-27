"""Build and verify an original non-canon WarlockStory trial doorway.

Run Blender with -b --python-exit-code 1 --python followed by this script.
Add -- --preview to render a review image under Saved/Artifacts.
"""

from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
NAME = "SM_StagingTutorialGate"


def material(name, rgb, roughness, metal=0.0, grain=False):
    asset = bpy.data.materials.new(name)
    asset.diffuse_color = (*rgb, 1.0)
    if asset.node_tree is None:
        asset.use_nodes = True
    tree = asset.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*rgb, 1.0)
    shader.inputs["Metallic"].default_value = metal
    shader.inputs["Roughness"].default_value = roughness
    if grain:
        noise = tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = 45.0
        noise.inputs["Detail"].default_value = 3.0
        ramp = tree.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (*(channel * 0.56 for channel in rgb), 1.0)
        ramp.color_ramp.elements[1].color = (*(channel * 1.57 for channel in rgb), 1.0)
        bump = tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.44
        bump.inputs["Distance"].default_value = 0.025
        tree.links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
        tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(ramp.outputs["Color"], shader.inputs["Base Color"])
        tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return asset


def bevel(obj, edge):
    bpy.context.view_layer.objects.active = obj
    modifier = obj.modifiers.new("Worn edges", "BEVEL")
    modifier.width = edge
    modifier.segments = 1
    bpy.ops.object.modifier_apply(modifier=modifier.name)
    return obj


def prism(name, outline, depth, surface=None, edge=0.0):
    """Extrude front-facing XZ coordinates along Y."""
    vertices = [(x, y, z) for y in depth for x, z in outline]
    count = len(outline)
    faces = [tuple(reversed(range(count))), tuple(range(count, count * 2))]
    faces.extend((index, (index + 1) % count, (index + 1) % count + count, index + count)
                 for index in range(count))
    mesh = bpy.data.meshes.new(f"{name} mesh")
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    if surface:
        mesh.materials.append(surface)
    return bevel(obj, edge) if edge else obj


def block(name, center, size, surface=None, edge=0.0):
    x, y, z = center
    w, d, h = (axis * 0.5 for axis in size)
    return prism(name, [(x - w, z - h), (x + w, z - h), (x + w, z + h), (x - w, z + h)],
                 (y - d, y + d), surface, edge)


def curve(pointset, position):
    t = position
    u = 1 - t
    weights = (u ** 3, 3 * u * u * t, 3 * u * t * t, t ** 3)
    x = sum(point[0] * weight for point, weight in zip(pointset, weights))
    z = sum(point[1] * weight for point, weight in zip(pointset, weights))
    return Vector((x, z))


INNER = ((0.84, 1.90), (0.84, 2.27), (0.47, 2.70), (0.0, 2.93))
OUTER = ((1.18, 1.90), (1.16, 2.45), (0.63, 2.96), (0.0, 3.25))


def band(side, start, end, inset, outset):
    result = []
    for step, width in ((start, inset), (start, outset), (end, outset), (end, inset)):
        point = curve(INNER, step).lerp(curve(OUTER, step), width)
        result.append((point.x * side, point.y))
    return result


def diamond(name, center, width, height, depth, surface, edge):
    x, z = center
    return prism(name, [(x, z - height), (x + width, z), (x, z + height), (x - width, z)],
                 depth, surface, edge)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0

    limestone = material("TutorialGate_WeatheredLimestone", (0.265, 0.278, 0.295), 0.84, grain=True)
    slate = material("TutorialGate_BlueSlate", (0.12, 0.151, 0.18), 0.82, grain=True)
    iron = material("TutorialGate_BlackIron", (0.073, 0.099, 0.108), 0.5, 0.71)
    inlay = material("TutorialGate_PaleBrass", (0.35, 0.239, 0.112), 0.38, 0.63)
    shader = inlay.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Emission Color"].default_value = (0.15, 0.072, 0.016, 1.0)
    shader.inputs["Emission Strength"].default_value = 0.12

    parts = []
    for side in (-1, 1):
        parts.extend((
            block("Stone plinth", (1.045 * side, 0.0, 0.09), (0.55, 0.71, 0.18), slate, 0.026),
            block("Upper foot molding", (1.03 * side, 0.0, 0.1825), (0.51, 0.67, 0.095), limestone, 0.018),
        ))
        for index in range(6):
            y = (-0.014, 0.019, 0.0)[index % 3]
            z = 0.233 + 0.264 * index + 0.126
            parts.append(block("Squared jamb block", ((1.009 + y * side) * side, y * 0.5, z),
                               (0.358, 0.49, 0.25), limestone if index != 1 else slate, 0.013))
        parts.extend((
            block("Slate spring collar", (0.996 * side, 0.0, 1.861), (0.45, 0.60, 0.105), slate, 0.017),
            block("Iron edge channel", (0.891 * side, -0.265, 1.024), (0.055, 0.05, 1.46), iron, 0.011),
            block("Iron corner rail", (1.09 * side, -0.26, 1.01), (0.106, 0.036, 1.42), iron, 0.014),
        ))
        for depth in ((-0.309, -0.277), (0.262, 0.294)):
            parts.append(diamond("Geometric brass ward", (1.09 * side, 1.46), 0.046, 0.121, depth, inlay, 0.004))
            parts.append(diamond("Low iron ward", (1.09 * side, 0.61), 0.04, 0.092, depth, iron, 0.004))

        for index in range(8):
            start = index / 8.0 + 0.005
            end = (index + 1) / 8.0 - 0.004 + (0.004 if index == 7 else 0.0)
            depth_offset = (-0.015, 0.01, -0.005, 0.015)[index % 4]
            parts.append(prism("Pointed arch stone", band(side, start, end, 0.0, 1.0),
                               (-0.254 + depth_offset, 0.268 + depth_offset),
                               slate if index % 3 == 1 else limestone, 0.016))
            for depth in ((-0.302, -0.256), (0.263, 0.304)):
                parts.append(prism("Rebated tracery", band(side, start, end, 0.08, 0.21),
                                   depth, iron, 0.004))

        for step in (0.215, 0.501, 0.762):
            point = curve(INNER, step).lerp(curve(OUTER, step), 0.56)
            parts.append(diamond("Small geometric ward", (point.x * side, point.y),
                                 0.035, 0.058, (-0.282, -0.251), inlay, 0.004))

    for depth in ((-0.31, -0.245), (0.255, 0.311)):
        parts.append(diamond("Slate keystone facing", (0.0, 3.079), 0.14, 0.138, depth, slate, 0.011))
        forward = depth[0] if depth[0] < 0 else depth[1]
        parts.append(diamond("Plain crown seal", (0.0, 3.079), 0.073, 0.074,
                             (forward - 0.025, forward + 0.025), inlay, 0.007))

    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    visual = bpy.context.object
    visual.name = NAME
    visual.data.name = NAME
    visual["purpose"] = "Original WarlockStory non-canon trial doorway"
    visual["orientation"] = "Front is Blender -Y. Center at ground level. Open threshold."
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.uv.smart_project(angle_limit=1.15192, island_margin=0.008)
    bpy.ops.object.mode_set(mode="OBJECT")
    visual.data.uv_layers.active.name = "UV0"

    hulls = []
    for index, side in enumerate((-1, 1)):
        hulls.extend((
            block(f"UCX_{NAME}_{index * 4:02}", (1.045 * side, 0.0, 0.1), (0.55, 0.71, 0.2)),
            block(f"UCX_{NAME}_{index * 4 + 1:02}", (1.01 * side, 0.0, 1.057), (0.37, 0.53, 1.714)),
            prism(f"UCX_{NAME}_{index * 4 + 2:02}", band(side, 0.0, 0.5, 0.0, 1.0), (-0.268, 0.28)),
            prism(f"UCX_{NAME}_{index * 4 + 3:02}", band(side, 0.5, 1.0, 0.0, 1.0), (-0.268, 0.28)),
        ))
    for hull in hulls:
        hull.display_type = "WIRE"
        hull.hide_render = True
    bpy.ops.object.select_all(action="DESELECT")
    visual.select_set(True)
    bpy.context.view_layer.objects.active = visual
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / "StagingTutorialGate.blend"))
    for hull in hulls:
        hull.select_set(True)
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(
        filepath=str(path), use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_UNITS", axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE",
    )
    if "--preview" in sys.argv:
        render_preview(scene)
    return path


def render_preview(scene):
    bpy.ops.mesh.primitive_plane_add(size=200)
    mat = material("Preview floor", (0.048, 0.052, 0.06), 0.93)
    bpy.context.object.data.materials.append(mat)
    target = Vector((0.0, 0.0, 1.58))
    bpy.ops.object.camera_add(location=(3.2, -6.5, 3.28))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 4.44
    scene.camera = camera
    for location, energy, size, color in [
        ((-2.6, -4.9, 5.35), 870, 4.65, (1.0, 0.82, 0.63)),
        ((3.5, -0.5, 4.5), 940, 2.4, (0.61, 0.75, 1.0)),
        ((1.15, 3.0, 4.20), 740, 2.4, (0.65, 0.82, 1.0)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy = energy
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Preview world")
    scene.world.color = (0.13, 0.13, 0.13)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 20
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 840
    scene.render.resolution_y = 840
    path = ROOT.parents[1] / "Saved" / "Artifacts" / "StagingTutorialGate.png"
    path.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


def verify(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / "StagingTutorialGate.blend"))
    source = bpy.data.objects[NAME]
    assert len(source.data.materials) == 4
    assert all(material.node_tree.nodes.get("Principled BSDF") for material in source.data.materials)
    assert len(bpy.context.scene.objects) == 9, "Unexpected saved objects"
    print("VERIFIED editable .blend with four material graphs and eight collision objects")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    visual = bpy.data.objects.get(NAME)
    assert visual and visual.type == "MESH", "Missing render mesh"
    assert len(visual.data.materials) == 4, "Wrong material slot count"
    assert visual.data.uv_layers.get("UV0"), "Missing UV0"
    for loop in visual.data.uv_layers["UV0"].data:
        assert all(-0.0001 <= value <= 1.0001 for value in loop.uv), "UV outside tile"
    hulls = [obj for obj in bpy.context.scene.objects if obj.name.startswith(f"UCX_{NAME}_")]
    assert len(hulls) == 8, "Missing collision hulls"
    # Test a simple rectangular envelope bigger than the standard character capsule.
    from mathutils.bvhtree import BVHTree
    scene_bvhs = [BVHTree.FromPolygons(
        [obj.matrix_world @ vertex.co for vertex in obj.data.vertices],
        [tuple(polygon.vertices) for polygon in obj.data.polygons],
    ) for obj in [visual, *hulls]]
    samples = [(side, z) for side in (-0.7, 0, 0.7) for z in (0.08, 0.85, 1.1, 1.55, 1.85, 2.05)]
    for x, z in samples:
        assert not any(tree.ray_cast((x, -0.75, z), (0.0, 1.0, 0.0), 1.5)[0]
                       for tree in scene_bvhs), f"Door passage blocked at x={x}, z={z}"
    bounds = [visual.matrix_world @ Vector(co) for co in visual.bound_box]
    assert abs(min(co.z for co in bounds)) < 0.0001, "Floor pivot moved vertically"
    assert 3.20 < max(co.z for co in bounds) < 3.28, "Wrong import scale"
    assert visual.matrix_world.translation.length < 0.0001, "Pivot moved during export"
    visual.data.calc_loop_triangles()
    tris = len(visual.data.loop_triangles)
    assert tris < 5000, f"Triangle budget exceeded: {tris}"
    dims = ", ".join(f"{axis:.3f}" for axis in visual.dimensions)
    print(f"VERIFIED {NAME}: {tris} triangles; {dims} m; open 1.40 x 2.05 m sampled passage; "
          "UV0; four materials; eight UCX hulls; floor pivot")


if __name__ == "__main__":
    verify(build())
