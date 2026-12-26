"""Build and check the original WarlockStory staging pedestal in Blender.

Run Blender in background mode with --python-exit-code 1 --python followed by
this file. Pass -- --preview to also render a review image under Saved.
"""

from math import cos, pi, sin
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
NAME = "SM_StagingConduitPedestal"
SEGMENTS = 12


def material(name, color, roughness, metallic=0.0, grain=0.0):
    result = bpy.data.materials.new(name)
    result.diffuse_color = (*color, 1.0)
    result.use_nodes = True
    shader = result.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1.0)
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    if grain:
        noise = result.node_tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = 32.0
        noise.inputs["Detail"].default_value = 3.5
        ramp = result.node_tree.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (*(component * 0.53 for component in color), 1.0)
        ramp.color_ramp.elements[1].color = (*(component * 1.6 for component in color), 1.0)
        bump = result.node_tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = grain
        bump.inputs["Distance"].default_value = 0.021
        result.node_tree.links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
        result.node_tree.links.new(ramp.outputs["Color"], shader.inputs["Base Color"])
        result.node_tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
        result.node_tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return result


def mesh(name, vertices, faces, surface=None):
    data = bpy.data.meshes.new(f"{name}_Mesh")
    data.from_pydata(vertices, [], faces)
    data.update()
    result = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(result)
    if surface:
        data.materials.append(surface)
    return result


def vertex(radius, angle, height):
    return (radius * sin(angle), -radius * cos(angle), height)


def loft(name, profile, surface=None, segments=SEGMENTS, cap=True):
    vertices = [
        vertex(radius, (index + 0.5) * 2 * pi / segments, height)
        for radius, height in profile
        for index in range(segments)
    ]
    faces = []
    for ring in range(len(profile) - 1 + (not cap)):
        lower = ring * segments
        upper = ((ring + 1) % len(profile)) * segments
        for index in range(segments):
            following = (index + 1) % segments
            faces.append((lower + index, lower + following, upper + following, upper + index))
    if cap:
        faces += [tuple(reversed(range(segments))), tuple(range(len(vertices) - segments, len(vertices)))]
    return mesh(name, vertices, faces, surface)


def plate(name, outline, radial_depth, rotation, surface, bevel=0.0):
    """Extrude a tangential cross-section through the radial axis."""
    vertices = [
        (x * cos(rotation) + depth * sin(rotation), x * sin(rotation) - depth * cos(rotation), z)
        for depth in radial_depth
        for x, z in outline
    ]
    count = len(outline)
    faces = [tuple(reversed(range(count))), tuple(range(count, count * 2))]
    faces.extend((index, (index + 1) % count, (index + 1) % count + count, index + count)
                 for index in range(count))
    result = mesh(name, vertices, faces, surface)
    if bevel:
        bpy.context.view_layer.objects.active = result
        modifier = result.modifiers.new("Edge wear", "BEVEL")
        modifier.width = bevel
        modifier.segments = 1
        bpy.ops.object.modifier_apply(modifier=modifier.name)
    return result


def recalculate_normals():
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode="OBJECT")


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    bpy.context.preferences.filepaths.save_version = 0

    granite = material("Pedestal_Granite", (0.115, 0.124, 0.137), 0.79, grain=0.41)
    recess = material("Pedestal_Recess", (0.024, 0.029, 0.032), 0.91, grain=0.22)
    bronze = material("Pedestal_OxidizedBronze", (0.29, 0.181, 0.08), 0.43, 0.75, 0.17)
    glass = material("Pedestal_SmokedQuartz", (0.105, 0.205, 0.24), 0.25, 0.34)
    shader = glass.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Emission Color"].default_value = (0.06, 0.115, 0.135, 1.0)
    shader.inputs["Emission Strength"].default_value = 0.2

    parts = [
        loft("Carved stone body", [
            (0.463, 0.0), (0.485, 0.025), (0.485, 0.092), (0.458, 0.121),
            (0.395, 0.121), (0.395, 0.163), (0.364, 0.189), (0.315, 0.189),
            (0.302, 0.232), (0.272, 0.3), (0.258, 0.35), (0.247, 0.77),
            (0.274, 0.865), (0.331, 0.889), (0.369, 0.922),
            (0.374, 0.979), (0.349, 1.012), (0.301, 1.012), (0.291, 0.961),
        ], granite),
        loft("Bronze foot molding", [(0.399, 0.132), (0.405, 0.138), (0.405, 0.157), (0.398, 0.163)], bronze),
        loft("Brazier rim", [
            (0.302, 0.999), (0.365, 1.001), (0.369, 1.022), (0.353, 1.045),
            (0.299, 1.042), (0.292, 1.025),
        ], bronze, cap=False),
        loft("Recessed basin", [
            (0.271, 0.966), (0.302, 0.974), (0.29, 0.995), (0.223, 0.991), (0.202, 0.973),
        ], recess),
        loft("Smoked quartz", [
            (0.13, 0.972), (0.128, 1.075), (0.114, 1.162), (0.081, 1.251), (0.023, 1.334),
        ], glass, segments=8),
    ]

    # Blind pointed arches and buttresses repeat on each cardinal face.
    # The bronze insert is geometric and carries no lore or school symbol.
    for index in range(4):
        angle = index * pi / 2.0
        parts.extend((
            plate("Pointed arch frame", [
                (-0.125, 0.345), (0.125, 0.345), (0.125, 0.665),
                (0.094, 0.737), (0.052, 0.79), (0.0, 0.836),
                (-0.052, 0.79), (-0.094, 0.737), (-0.125, 0.665),
            ], (0.229, 0.272), angle, granite, 0.008),
            plate("Shadowed blind niche", [
                (-0.095, 0.374), (0.095, 0.374), (0.095, 0.653),
                (0.068, 0.715), (0.037, 0.755), (0.0, 0.793),
                (-0.037, 0.755), (-0.068, 0.715), (-0.095, 0.653),
            ], (0.27, 0.275), angle, recess, 0.002),
            plate("Bronze lozenge", [
                (0, 0.5), (0.043, 0.58), (0, 0.66), (-0.043, 0.58),
            ], (0.275, 0.285), angle, bronze, 0.003),
        ))
        for side in (-1.0, 1.0):
            parts.append(plate("Tapered buttress", [
                (side * 0.13, 0.2), (side * 0.196, 0.2), (side * 0.19, 0.365),
                (side * 0.175, 0.575), (side * 0.147, 0.735), (side * 0.131, 0.766),
            ], (0.16, 0.248), angle, granite, 0.008))

    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    visual = bpy.context.object
    visual.name = NAME
    visual.data.name = NAME
    visual["purpose"] = "WarlockStory original non-canon staging prop"
    recalculate_normals()
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=1.15192, island_margin=0.012)
    bpy.ops.object.mode_set(mode="OBJECT")
    visual.data.uv_layers.active.name = "UV0"

    # Convex blocks approximate the base and central column for Unreal.
    hulls = [
        loft(f"UCX_{NAME}_00", [(0.485, 0), (0.485, 0.179)], segments=8),
        loft(f"UCX_{NAME}_01", [(0.313, 0.18), (0.282, 0.49), (0.285, 0.885)], segments=8),
        loft(f"UCX_{NAME}_02", [(0.367, 0.89), (0.367, 1.037)], segments=8),
    ]
    for hull in hulls:
        bpy.ops.object.select_all(action="DESELECT")
        hull.select_set(True)
        bpy.context.view_layer.objects.active = hull
        recalculate_normals()
        hull.display_type = "WIRE"
        hull.hide_render = True

    bpy.ops.object.select_all(action="DESELECT")
    visual.select_set(True)
    bpy.context.view_layer.objects.active = visual
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / "StagingConduitPedestal.blend"))
    for hull in hulls:
        hull.select_set(True)
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(
        filepath=str(path),
        use_selection=True,
        object_types={"MESH"},
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_UNITS",
        axis_forward="-Y",
        axis_up="Z",
        mesh_smooth_type="FACE",
    )

    if "--preview" in sys.argv:
        render_preview(scene)
    return path


def render_preview(scene):
    cloud = material("Preview backdrop", (0.04, 0.048, 0.06), 0.92)
    bpy.ops.mesh.primitive_plane_add(size=200)
    bpy.context.object.data.materials.append(cloud)
    target = Vector((0.0, 0.0, 0.65))
    bpy.ops.object.camera_add(location=(2.45, -3.45, 2.06))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 1.93
    scene.camera = camera
    for location, energy, size, color in [
        ((-1.8, -2.4, 3.45), 320, 2.15, (1.0, 0.78, 0.59)),
        ((2.4, 0.35, 2.7), 410, 1.45, (0.55, 0.72, 1.0)),
        ((0.35, 2.2, 3.26), 450, 1.6, (0.68, 0.76, 1.0)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy = energy
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Review world")
    scene.world.color = (0.12, 0.12, 0.12)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 16
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 768
    scene.render.resolution_y = 768
    preview = ROOT.parents[1] / "Saved" / "Artifacts" / "StagingConduitPedestal.png"
    preview.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(preview)
    bpy.ops.render.render(write_still=True)


def verify(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    visual = bpy.data.objects.get(NAME)
    assert visual and visual.type == "MESH", "Missing render mesh"
    assert len(visual.data.materials) == 4, "Incorrect material assignments"
    assert visual.data.uv_layers.get("UV0"), "Missing UV0"
    for uv_loop in visual.data.uv_layers["UV0"].data:
        assert all(-0.0001 <= coordinate <= 1.0001 for coordinate in uv_loop.uv), "UV outside tile"
    hulls = [object_ for object_ in bpy.context.scene.objects if object_.name.startswith(f"UCX_{NAME}_")]
    assert len(hulls) == 3 and all(hull.type == "MESH" for hull in hulls), "Missing collision hulls"
    bounds = [visual.matrix_world @ Vector(co) for co in visual.bound_box]
    lowest = min(co.z for co in bounds)
    highest = max(co.z for co in bounds)
    assert abs(lowest) < 0.0001, "Footprint must meet the floor"
    assert 1.32 < highest < 1.35, f"Invalid FBX scale: {highest}"
    assert visual.matrix_world.translation.length < 0.0001, "Actor pivot moved during export"
    visual.data.calc_loop_triangles()
    tris = len(visual.data.loop_triangles)
    assert tris < 2500, f"Triangle budget exceeded: {tris}"
    dims = ", ".join(f"{axis:.3f}" for axis in visual.dimensions)
    print(f"VERIFIED {NAME}: {tris} triangles; {dims} m; UV0; four materials; three UCX hulls; floor pivot")


if __name__ == "__main__":
    verify(build())
