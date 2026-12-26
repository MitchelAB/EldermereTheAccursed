"""Build and verify the optional WarlockStory corruption-practice reliquary.

Run Blender in background mode with --python-exit-code 1 --python followed by
this file. Add -- --preview to produce a rendered image under Saved/Artifacts.
"""

from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
NAME = "SM_StagingCorruptionReliquary"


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
        mapping = tree.nodes.new("ShaderNodeVectorMath")
        mapping.operation = "MULTIPLY"
        mapping.inputs[1].default_value = grain
        noise = tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = 6.0
        noise.inputs["Detail"].default_value = 3.0
        ramp = tree.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].color = (*(value * 0.42 for value in rgb), 1.0)
        ramp.color_ramp.elements[1].color = (*(value * 1.7 for value in rgb), 1.0)
        bump = tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.3
        bump.inputs["Distance"].default_value = 0.012
        coordinate = tree.nodes.new("ShaderNodeTexCoord")
        tree.links.new(coordinate.outputs["Object"], mapping.inputs[0])
        tree.links.new(mapping.outputs["Vector"], noise.inputs["Vector"])
        tree.links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
        tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(ramp.outputs["Color"], shader.inputs["Base Color"])
        tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return result


def bevel(object_, amount):
    bpy.context.view_layer.objects.active = object_
    modifier = object_.modifiers.new("Worn edge", "BEVEL")
    modifier.width = amount
    modifier.segments = 1
    bpy.ops.object.modifier_apply(modifier=modifier.name)
    return object_


def block(name, position, size, surface=None, edge=0.0):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=position)
    result = bpy.context.object
    result.name = name
    result.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if surface:
        result.data.materials.append(surface)
    return bevel(result, edge) if edge else result


def section(name, profile, ends, surface=None, edge=0.0, axis="Y"):
    """Extrude a planar outline along a perpendicular axis."""
    vertices = [
        (coordinate, depth, z) if axis == "Y" else (depth, coordinate, z)
        for depth in ends
        for coordinate, z in profile
    ]
    count = len(profile)
    faces = [tuple(reversed(range(count))), tuple(range(count, count * 2))]
    faces.extend((index, (index + 1) % count, (index + 1) % count + count, index + count)
                 for index in range(count))
    data = bpy.data.meshes.new(f"{name} geometry")
    data.from_pydata(vertices, [], faces)
    data.update()
    result = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(result)
    if surface:
        data.materials.append(surface)
    return bevel(result, edge) if edge else result


def rivet(name, x, z, surface, y=-0.313):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=8, ring_count=4, radius=1.0, location=(x, y, z))
    result = bpy.context.object
    result.name = name
    result.scale = (0.012, 0.007, 0.012)
    result.data.materials.append(surface)
    return result


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0

    wood = material("Reliquary_BlackWalnut", (0.13, 0.073, 0.038), 0.73, grain=(1.3, 20, 3))
    iron = material("Reliquary_BlackIron", (0.068, 0.079, 0.088), 0.53, 0.7, (3, 3, 3))
    bronze = material("Reliquary_DulledBrass", (0.24, 0.155, 0.064), 0.52, 0.65)
    seal = material("Reliquary_DarkRedSeal", (0.255, 0.036, 0.037), 0.29, 0.24)

    roof = [
        (-0.292, 0.985), (-0.277, 1.045), (-0.197, 1.093), (-0.109, 1.135),
        (0.0, 1.169), (0.109, 1.135), (0.197, 1.093), (0.277, 1.045),
        (0.292, 0.985),
    ]
    parts = [
        block("Lower tie", (0.0, 0.0, 0.29), (1.16, 0.105, 0.09), iron, 0.011),
        block("Lower display surround", (0, 0, 0.633), (1.32, 0.673, 0.069), iron, 0.014),
        block("Stepped walnut case", (0, 0, 0.793), (1.236, 0.566, 0.301), wood, 0.024),
        block("Upper binding", (0, 0, 0.958), (1.318, 0.644, 0.059), iron, 0.011),
        section("Ridged timber lid", roof, (-0.628, 0.628), wood, 0.011, axis="X"),
        block("Ridge spine", (0, 0, 1.164), (1.298, 0.061, 0.038), iron, 0.009),
        block("Front brass inlay", (0, -0.329, 0.954), (0.817, 0.012, 0.015), bronze, 0.004),
    ]

    # Open crossed end frames give the fixture a silhouette distinct from a solid pedestal.
    leg_outline = [(-0.070, 0.0), (0.070, 0.0), (0.047, 0.127), (0.050, 0.528),
                   (0.073, 0.607), (-0.073, 0.607), (-0.041, 0.511), (-0.045, 0.107)]
    brace_outline = [(-0.216, 0.221), (-0.164, 0.185), (0.2, 0.529), (0.164, 0.570)]
    for x in (-0.518, 0.518):
        parts.extend((
            section("Forged cross brace", brace_outline, (x - 0.034, x - 0.004), iron, 0.005, axis="X"),
            section("Forged cross brace", [(-y, z) for y, z in brace_outline],
                    (x + 0.004, x + 0.034), iron, 0.005, axis="X"),
            section("Lid end iron cap", roof, (x - 0.019, x + 0.019), iron, 0.005, axis="X"),
        ))
        for y in (-0.229, 0.229):
            parts.extend((
                section("Forged leg", [(x + shift, z) for shift, z in leg_outline], (y - 0.053, y + 0.053), iron, 0.009),
                block("Foot shoe", (x, y, 0.026), (0.184, 0.151, 0.052), iron, 0.009),
            ))

    arch = [(-0.124, 0.704), (0.124, 0.704), (0.124, 0.805),
            (0.097, 0.846), (0.051, 0.879), (0.0, 0.909),
            (-0.051, 0.879), (-0.097, 0.846), (-0.124, 0.805)]
    for x in (-0.342, 0.0, 0.342):
        parts.extend((
            section("Pointed blind-arch frame", [(x + shift, z) for shift, z in arch],
                    (-0.307, -0.28), iron, 0.006),
            section("Recessed blind panel", [(x + (shift * 0.79), 0.8 + (z - 0.8) * 0.82)
                    for shift, z in arch], (-0.313, -0.305), seal if x == 0 else wood, 0.003),
        ))

    latch = [(-0.036, 0.747), (0.036, 0.747), (0.036, 0.805), (0.019, 0.839),
             (-0.019, 0.839), (-0.036, 0.805)]
    parts.append(section("Unmarked brass clasp", latch, (-0.331, -0.313), bronze, 0.005))
    for x in (-0.485, -0.18, 0.18, 0.485):
        for z in (0.694, 0.907):
            parts.append(rivet("Raised brass rivet", x, z, bronze, y=-0.29))

    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    visual = bpy.context.object
    visual.name = NAME
    visual.data.name = NAME
    visual["purpose"] = "Original WarlockStory non-canon staging fixture"
    scene.cursor.location = (0, 0, 0)
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.uv.smart_project(angle_limit=1.15192, island_margin=0.012)
    bpy.ops.object.mode_set(mode="OBJECT")
    visual.data.uv_layers.active.name = "UV0"

    # Use two separate trestle hulls and one shallow chest hull.
    hulls = [
        block(f"UCX_{NAME}_00", (-0.518, 0.0, 0.31), (0.186, 0.60, 0.62)),
        block(f"UCX_{NAME}_01", (0.518, 0.0, 0.31), (0.186, 0.60, 0.62)),
        block(f"UCX_{NAME}_02", (0, 0, 0.882), (1.32, 0.673, 0.543)),
    ]
    for hull in hulls:
        hull.display_type = "WIRE"
        hull.hide_render = True
    bpy.ops.object.select_all(action="DESELECT")
    visual.select_set(True)
    bpy.context.view_layer.objects.active = visual
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / "StagingCorruptionReliquary.blend"))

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
    backdrop = material("Preview backdrop", (0.042, 0.048, 0.059), 0.92)
    bpy.ops.mesh.primitive_plane_add(size=200)
    bpy.context.object.data.materials.append(backdrop)
    target = Vector((0.0, 0.0, 0.58))
    bpy.ops.object.camera_add(location=(2.2, -3.4, 1.85))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 1.91
    scene.camera = camera
    for location, energy, size, color in [
        ((-1.8, -2.5, 3.45), 350, 2.1, (1.0, 0.8, 0.64)),
        ((2.42, -0.51, 2.7), 360, 1.6, (0.56, 0.75, 1.0)),
        ((-0.35, 2.2, 3.26), 480, 1.52, (0.70, 0.79, 1.0)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy = energy
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()

    scene.world = bpy.data.worlds.new("Review world")
    scene.world.color = (0.14, 0.14, 0.14)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 20
    scene.cycles.use_denoising = True
    scene.render.resolution_x = scene.render.resolution_y = 768
    preview = ROOT.parents[1] / "Saved" / "Artifacts" / "StagingCorruptionReliquary.png"
    preview.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(preview)
    bpy.ops.render.render(write_still=True)


def verify(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / "StagingCorruptionReliquary.blend"))
    source = bpy.data.objects[NAME]
    assert len(source.data.materials) == 4
    assert all(material.node_tree.nodes.get("Principled BSDF") for material in source.data.materials)
    assert len(bpy.context.scene.objects) == 4, "Unexpected saved objects"
    print("VERIFIED editable .blend with four material graphs and three collision objects")

    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    visual = bpy.data.objects.get(NAME)
    assert visual and visual.type == "MESH", "Missing render mesh"
    assert len(visual.data.materials) == 4, "Incorrect material assignments"
    assert visual.data.uv_layers.get("UV0"), "Missing UV0"
    for loop in visual.data.uv_layers["UV0"].data:
        assert all(-0.0001 <= coordinate <= 1.0001 for coordinate in loop.uv), "UV outside tile"
    hulls = [object_ for object_ in bpy.context.scene.objects if object_.name.startswith(f"UCX_{NAME}_")]
    assert len(hulls) == 3 and all(hull.type == "MESH" for hull in hulls), "Missing collision hulls"
    bounds = [visual.matrix_world @ Vector(co) for co in visual.bound_box]
    lowest = min(co.z for co in bounds)
    highest = max(co.z for co in bounds)
    assert abs(lowest) < 0.0001, "Footprint must meet the floor"
    assert 1.16 < highest < 1.20, f"Invalid FBX scale: {highest}"
    assert visual.matrix_world.translation.length < 0.0001, "Actor pivot moved during export"
    visual.data.calc_loop_triangles()
    tris = len(visual.data.loop_triangles)
    assert tris < 3500, f"Triangle budget exceeded: {tris}"
    dims = ", ".join(f"{axis:.3f}" for axis in visual.dimensions)
    print(f"VERIFIED {NAME}: {tris} triangles; {dims} m; UV0; four materials; three UCX hulls; floor pivot")


if __name__ == "__main__":
    verify(build())
