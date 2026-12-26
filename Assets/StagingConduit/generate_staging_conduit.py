"""Author and verify a non-canon WarlockStory hand-held conduit.

Run Blender with -b --python-exit-code 1 --python followed by this script.
Pass -- --preview to render the optional image under Saved/Artifacts.
"""

from math import cos, pi, sin, tau
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
NAME = "SM_StagingHandConduit"
FRONT = 0.271


def material(name, rgb, roughness, metal=0.0, grain=None):
    result = bpy.data.materials.new(name)
    result.diffuse_color = (*rgb, 1.0)
    if result.node_tree is None:
        result.use_nodes = True
    tree = result.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*rgb, 1.0)
    shader.inputs["Metallic"].default_value = metal
    shader.inputs["Roughness"].default_value = roughness
    if grain:
        coordinate = tree.nodes.new("ShaderNodeTexCoord")
        scale = tree.nodes.new("ShaderNodeVectorMath")
        scale.operation = "MULTIPLY"
        scale.inputs[1].default_value = grain
        noise = tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = 5.0
        noise.inputs["Detail"].default_value = 2.5
        ramp = tree.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (*(value * 0.42 for value in rgb), 1.0)
        ramp.color_ramp.elements[1].color = (*(value * 1.7 for value in rgb), 1.0)
        relief = tree.nodes.new("ShaderNodeBump")
        relief.inputs["Distance"].default_value = 0.003
        relief.inputs["Strength"].default_value = 0.25
        tree.links.new(coordinate.outputs["Object"], scale.inputs[0])
        tree.links.new(scale.outputs["Vector"], noise.inputs["Vector"])
        tree.links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
        tree.links.new(noise.outputs["Fac"], relief.inputs["Height"])
        tree.links.new(ramp.outputs["Color"], shader.inputs["Base Color"])
        tree.links.new(relief.outputs["Normal"], shader.inputs["Normal"])
    return result


def make_mesh(name, vertices, faces, surface=None):
    data = bpy.data.meshes.new(f"{name} mesh")
    data.from_pydata(vertices, [], faces)
    data.update()
    result = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(result)
    if surface:
        result.data.materials.append(surface)
    return result


def wedge(x, radius, angle, flatten=1.0):
    return (x, radius * cos(angle), radius * sin(angle) * flatten)


def cylindrical_mesh(name, profile, surface=None, sides=10, flatten=1.0, twist=0.0):
    vertices = [
        wedge(x, radius, index * tau / sides + row * twist, flatten)
        for row, (x, radius) in enumerate(profile) for index in range(sides)
    ]
    faces = [tuple(reversed(range(sides))), tuple(range(len(vertices) - sides, len(vertices)))]
    for ring in range(len(profile) - 1):
        lower = ring * sides
        upper = lower + sides
        for index in range(sides):
            nxt = (index + 1) % sides
            faces.append((lower + index, lower + nxt, upper + nxt, upper + index))
    return make_mesh(name, vertices, faces, surface)


def pipe(name, positions, widths, surface, sides=6):
    """Sweep a small circular profile along a list of axis positions."""
    vertices = []
    for index, (center, width) in enumerate(zip(positions, widths)):
        before = positions[max(0, index - 1)]
        after = positions[min(len(positions) - 1, index + 1)]
        direction = (after - before).normalized()
        reference = Vector((1, 0, 0)) if abs(direction.x) < 0.9 else Vector((0, 0, 1))
        side = direction.cross(reference).normalized()
        tangent = direction.cross(side).normalized()
        vertices.extend(center + width * (side * cos(i * tau / sides) + tangent * sin(i * tau / sides))
                        for i in range(sides))
    faces = [tuple(reversed(range(sides))), tuple(range(len(vertices) - sides, len(vertices)))]
    for ring in range(len(positions) - 1):
        for index in range(sides):
            following = (index + 1) % sides
            lower = ring * sides
            upper = lower + sides
            faces.append((lower + index, lower + following, upper + following, upper + index))
    return make_mesh(name, vertices, faces, surface)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0

    wood = material("HandConduit_BlackAsh", (0.14, 0.078, 0.044), 0.67, grain=(10, 126, 126))
    leather = material("HandConduit_Cord", (0.06, 0.073, 0.066), 0.85, grain=(96, 96, 80))
    brass = material("HandConduit_AgedBrass", (0.33, 0.204, 0.083), 0.47, 0.73, (88, 88, 88))
    stone = material("HandConduit_SmokedChalcedony", (0.131, 0.24, 0.21), 0.26, 0.14)
    shader = stone.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Emission Color"].default_value = (0.057, 0.117, 0.081, 1.0)
    shader.inputs["Emission Strength"].default_value = 0.13

    parts = [
        cylindrical_mesh("Blunt ash spine", [
            (-0.060, 0.013), (-0.051, 0.015), (0.05, 0.0155), (0.076, 0.017),
            (0.113, 0.010), (0.153, 0.010), (0.189, 0.013), (0.205, 0.011),
        ], wood, flatten=0.91, twist=0.033),
        cylindrical_mesh("Aged pommel", [
            (-0.072, 0.010), (-0.07, 0.015), (-0.066, 0.017),
            (-0.056, 0.018), (-0.049, 0.015),
        ], brass, sides=8),
        cylindrical_mesh("Grip ferrule", [
            (0.049, 0.015), (0.054, 0.019), (0.06, 0.019), (0.067, 0.015),
        ], brass, sides=8),
        cylindrical_mesh("Crown socket", [
            (0.183, 0.012), (0.189, 0.0165), (0.201, 0.0185), (0.214, 0.0165),
        ], brass, sides=8),
        cylindrical_mesh("Polished chalcedony", [
            (0.199, 0.008), (0.211, 0.014), (0.236, 0.0195),
            (0.256, 0.0155), (0.266, 0.010), (FRONT, 0.0048),
        ], stone, sides=9, flatten=0.87, twist=0.03),
        cylindrical_mesh("Blunted terminal cap", [
            (0.267, 0.0063), (0.269, 0.007), (0.273, 0.005), (0.274, 0.003),
        ], brass, sides=8),
    ]

    positions = []
    wraps = 8
    samples = wraps * 12
    for index in range(samples + 1):
        factor = index / samples
        positions.append(Vector(wedge(-0.048 + 0.095 * factor, 0.0154 + 0.0010 * sin(pi * factor),
                                     factor * tau * wraps, 0.94)))
    parts.append(pipe("Crossed grip cord", positions, [0.0019] * len(positions), leather, 5))

    # Three blunt raised ribs hold the stone. There is no spell or school marking.
    for index in range(3):
        angle = index * tau / 3.0 + 0.3
        positions = [
            Vector(wedge(x, radius, angle + turn))
            for x, radius, turn in [
                (0.197, 0.015, 0.0), (0.209, 0.019, 0.02), (0.224, 0.022, 0.035),
                (0.24, 0.023, 0.08), (0.251, 0.019, 0.12), (0.258, 0.016, 0.15),
            ]
        ]
        parts.append(pipe("Rounded crown rib", positions, [0.0028, 0.0032, 0.003, 0.003, 0.0028, 0.0015], brass))

    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    visual = bpy.context.object
    visual.name = NAME
    visual.data.name = NAME
    visual["purpose"] = "Original WarlockStory non-canon inventory/equipment fixture"
    visual["grip"] = "Origin is grip center; shaft points along Blender +X"
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.uv.smart_project(angle_limit=1.15192, island_margin=0.009)
    bpy.ops.object.mode_set(mode="OBJECT")
    visual.data.uv_layers.active.name = "UV0"

    hull = cylindrical_mesh(f"UCX_{NAME}_00", [
        (-0.072, 0.013), (-0.058, 0.021), (0.239, 0.027),
        (0.258, 0.022), (0.274, 0.007),
    ], sides=8)
    hull.display_type = "WIRE"
    hull.hide_render = True
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / "StagingHandConduit.blend"))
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
    mat = material("Preview backdrop", (0.042, 0.048, 0.056), 0.94)
    bpy.ops.mesh.primitive_plane_add(size=5, location=(0, 0, -0.025))
    bpy.context.object.data.materials.append(mat)
    target = Vector((0.10, 0.0, 0.001))
    bpy.ops.object.camera_add(location=(-0.11, -0.47, 0.51))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 0.463
    scene.camera = camera
    for location, energy, size, color in [
        ((-0.15, -0.37, 0.46), 8, 0.33, (1.0, 0.81, 0.63)),
        ((0.35, 0.16, 0.32), 9, 0.25, (0.64, 0.79, 1.0)),
        ((0.2, 0.19, 0.29), 6, 0.30, (0.77, 0.89, 1.0)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy = energy
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Review lighting")
    scene.world.color = (0.12, 0.12, 0.12)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 900
    scene.render.resolution_y = 624
    preview = ROOT.parents[1] / "Saved" / "Artifacts" / "StagingHandConduit.png"
    preview.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(preview)
    bpy.ops.render.render(write_still=True)


def verify(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / "StagingHandConduit.blend"))
    source = bpy.data.objects[NAME]
    assert len(source.data.materials) == 4
    assert all(material.node_tree.nodes.get("Principled BSDF") for material in source.data.materials)
    assert len(bpy.context.scene.objects) == 2, "Unexpected saved objects"
    print("VERIFIED editable .blend with four material graphs and one collision object")

    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    visual = bpy.data.objects.get(NAME)
    assert visual and visual.type == "MESH", "Missing render mesh"
    assert len(visual.data.materials) == 4, "Wrong material slot count"
    assert visual.data.uv_layers.get("UV0"), "Missing UV0"
    for loop in visual.data.uv_layers["UV0"].data:
        assert all(-0.0001 <= value <= 1.0001 for value in loop.uv), "UV outside tile"
    assert bpy.data.objects.get(f"UCX_{NAME}_00"), "Missing collision hull"
    bounds = [visual.matrix_world @ Vector(co) for co in visual.bound_box]
    assert abs(min(co.x for co in bounds) + 0.072) < 0.0001, "Pommel/grip position changed"
    assert abs(max(co.x for co in bounds) - 0.274) < 0.0001, "Tip/grip position changed"
    assert visual.matrix_world.translation.length < 0.0001, "Grip pivot moved during export"
    visual.data.calc_loop_triangles()
    tris = len(visual.data.loop_triangles)
    assert tris < 2600, f"Triangle budget exceeded: {tris}"
    dims = ", ".join(f"{axis * 100:.2f}" for axis in visual.dimensions)
    print(f"VERIFIED {NAME}: {tris} triangles; {dims} cm; UV0; four materials; one UCX hull; grip pivot")


if __name__ == "__main__":
    verify(build())
