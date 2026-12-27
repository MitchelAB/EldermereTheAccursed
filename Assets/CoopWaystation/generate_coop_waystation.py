"""Build and check an original WarlockStory wayside lantern beacon.

Run Blender with -b --python-exit-code 1 --python followed by this file.
Add -- --preview for a rendered image under Saved/Artifacts.
"""

from math import cos, sin, tau
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
NAME = "SM_CoopWaystation"


def material(name, low, high, roughness, metal=0.0, grain=0.0, glow=None):
    asset = bpy.data.materials.new(name)
    asset.diffuse_color = (*tuple((a + b) * 0.5 for a, b in zip(low, high)), 1.0)
    if asset.node_tree is None:
        asset.use_nodes = True
    tree = asset.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = asset.diffuse_color
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metal
    if grain:
        coord = tree.nodes.new("ShaderNodeTexCoord")
        noise = tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = grain
        noise.inputs["Detail"].default_value = 3.0
        ramp = tree.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].position = 0.17
        ramp.color_ramp.elements[0].color = (*low, 1.0)
        ramp.color_ramp.elements[1].position = 0.86
        ramp.color_ramp.elements[1].color = (*high, 1.0)
        bump = tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.34
        bump.inputs["Distance"].default_value = 0.016
        tree.links.new(coord.outputs["Object"], noise.inputs["Vector"])
        tree.links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
        tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(ramp.outputs["Color"], shader.inputs["Base Color"])
        tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    if glow:
        shader.inputs["Emission Color"].default_value = (*glow, 1.0)
        shader.inputs["Emission Strength"].default_value = 1.5
    return asset


def mesh(name, vertices, faces, surface):
    data = bpy.data.meshes.new(f"{name} mesh")
    data.from_pydata(vertices, [], faces)
    data.update()
    data.materials.append(surface)
    result = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(result)
    return result


def bevel(obj, edge):
    bpy.context.view_layer.objects.active = obj
    modifier = obj.modifiers.new("Worn edges", "BEVEL")
    modifier.width = edge
    modifier.segments = 1
    bpy.ops.object.modifier_apply(modifier=modifier.name)
    return obj


def prism(name, outline, depths, surface, edge=0.0):
    """Extrude a front-facing XZ contour along Blender Y."""
    vertices = [(x, y, z) for y in depths for x, z in outline]
    count = len(outline)
    faces = [tuple(reversed(range(count))), tuple(range(count, count * 2))]
    faces.extend((index, (index + 1) % count, (index + 1) % count + count, index + count)
                 for index in range(count))
    obj = mesh(name, vertices, faces, surface)
    return bevel(obj, edge) if edge > 0.0 else obj


def loft(name, profile, surface, x=0.0, y=0.0, sides=8, flatten=1.0, cap=True):
    vertices = [
        (x + radius * sin((index + 0.5) * tau / sides),
         y - radius * flatten * cos((index + 0.5) * tau / sides), z)
        for z, radius in profile for index in range(sides)
    ]
    faces = []
    for step in range(len(profile) - 1 + (not cap)):
        below = step * sides
        above = (step + 1) % len(profile) * sides
        for index in range(sides):
            nxt = (index + 1) % sides
            faces.append((below + index, below + nxt, above + nxt, above + index))
    if cap:
        faces += [tuple(reversed(range(sides))), tuple(range(len(vertices) - sides, len(vertices)))]
    return mesh(name, vertices, faces, surface)


def bar(name, start, end, width, surface):
    start, end = Vector(start), Vector(end)
    direction = (end - start).normalized()
    axis = Vector((0, 0, 1)) if abs(direction.z) < 0.85 else Vector((1, 0, 0))
    thickness = direction.cross(axis).normalized() * (width * 0.5)
    across = direction.cross(thickness).normalized() * (width * 0.5)
    vertices = [point + across * a + thickness * b
                for point in (start, end) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    return mesh(name, vertices, [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4),
                                 (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], surface)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0

    stone = material("CoopWaystation_DressedStone", (0.104, 0.117, 0.119), (0.35, 0.365, 0.336), 0.86, grain=49)
    shadow = material("CoopWaystation_ShadowStone", (0.05, 0.065, 0.064), (0.157, 0.177, 0.154), 0.9, grain=51)
    iron = material("CoopWaystation_WroughtIron", (0.036, 0.045, 0.051), (0.139, 0.151, 0.153), 0.62, 0.65, 72)
    amber = material("CoopWaystation_LanternAmber", (0.323, 0.109, 0.029), (0.83, 0.47, 0.144), 0.41,
                     grain=19, glow=(0.94, 0.389, 0.063))

    parts = [
        loft("Rounded wayside foot", [(0, 0.39), (0.037, 0.405), (0.13, 0.397), (0.168, 0.351)], shadow, flatten=0.85),
        loft("Chamfered foot molding", [(0.15, 0.357), (0.194, 0.363), (0.218, 0.318), (0.252, 0.304)], stone,
             flatten=0.88),
        loft("Carved tapered pier", [(0.234, 0.312), (0.305, 0.295), (0.82, 0.259),
                                   (1.32, 0.237), (1.638, 0.231), (1.713, 0.229)],
             stone, flatten=0.77),
        loft("Capping saddle", [(1.646, 0.24), (1.69, 0.289), (1.744, 0.289), (1.778, 0.258)], shadow,
             flatten=0.84),
        loft("Weathered peaked cap", [(1.767, 0.260), (1.801, 0.257), (1.896, 0.185), (1.916, 0.112)], stone,
             flatten=0.81),
        prism("Front niche standing frame", [
            (-0.124, 0.375), (0.124, 0.375), (0.12, 0.924), (0.084, 0.99),
            (0.021, 1.063), (0.0, 1.101), (-0.021, 1.063), (-0.084, 0.99), (-0.12, 0.924),
        ], (-0.226, -0.173), stone, 0.016),
        prism("Recessed plain panel", [(-0.094, 0.399), (0.094, 0.399), (0.091, 0.903),
                                      (0.06, 0.967), (0.0, 1.039), (-0.06, 0.967), (-0.091, 0.903)],
              (-0.23, -0.221), shadow, 0.008),
        prism("Sloped niche sill", [(-0.146, 0.363), (0.146, 0.363), (0.132, 0.408), (-0.132, 0.408)],
              (-0.247, -0.165), stone, 0.009),
    ]

    for side in (-1, 1):
        x = 0.518 * side
        y = -0.029
        loop = [(0.178 * side, -0.014, 1.555), (0.279 * side, -0.015, 1.653),
                (0.413 * side, -0.018, 1.687), (x, y, 1.634)]
        return_brace = [(0.199 * side, -0.020, 1.197), (0.359 * side, -0.022, 1.243),
                        (0.429 * side, y, 1.345), (0.448 * side, y, 1.423)]
        for points in (loop, return_brace):
            for start, end in zip(points, points[1:]):
                parts.append(bar("Bent bracket segment", start, end, 0.035, iron))

        parts.extend((
            loft("Lower lantern cup", [(1.112, 0.032), (1.148, 0.084), (1.178, 0.108),
                                       (1.208, 0.133), (1.237, 0.133)], iron, x, y),
            loft("Wrought middle rim", [(1.229, 0.13), (1.229, 0.105), (1.247, 0.104), (1.247, 0.129)],
                 iron, x, y, cap=False),
            loft("Amber inner panes", [(1.224, 0.103), (1.243, 0.112), (1.467, 0.112), (1.493, 0.104)],
                 amber, x, y),
            loft("Pitched lantern roof", [(1.468, 0.127), (1.493, 0.133), (1.521, 0.118),
                                         (1.565, 0.081), (1.585, 0.039)], iron, x, y),
            loft("Bracket bail collar", [(1.576, 0.026), (1.611, 0.027), (1.633, 0.018)], iron, x, y),
        ))
        for index in range(8):
            t = (index + 0.5) * tau / 8
            u, v = sin(t), -cos(t)
            parts.append(bar("Lantern corner mullion", (x + 0.12 * u, y + 0.12 * v, 1.232),
                             (x + 0.119 * u, y + 0.119 * v, 1.501), 0.019, iron))

    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    visual = bpy.context.object
    visual.name = NAME
    visual.data.name = NAME
    visual["purpose"] = "Original WarlockStory local co-op waystation staging fixture"
    visual["orientation"] = "Front -Y; +Z up; centered at grade"
    visual["collision"] = "Visual only; interactive collision belongs to the staging actor."
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.uv.smart_project(angle_limit=1.15192, island_margin=0.012)
    bpy.ops.object.mode_set(mode="OBJECT")
    visual.data.uv_layers.active.name = "UV0"

    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / "CoopWaystation.blend"))
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                            apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                            axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        render_preview(scene)
    return path


def render_preview(scene):
    bpy.ops.mesh.primitive_plane_add(size=50)
    floor = material("Preview ground", (0.036, 0.044, 0.049), (0.036, 0.044, 0.049), 0.91)
    bpy.context.object.data.materials.append(floor)
    point = Vector((0.0, 0.0, 0.95))
    bpy.ops.object.camera_add(location=(1.53, -3.6, 2.14))
    camera = bpy.context.object
    camera.rotation_euler = (point - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 2.6
    scene.camera = camera
    for location, energy, size, color in [
        ((-2.3, -3.7, 4.45), 380, 2.6, (0.85, 0.86, 1.0)),
        ((1.52, -1.3, 2.64), 95, 1.6, (1.0, 0.73, 0.46)),
        ((1.46, 2.45, 3.15), 450, 2.22, (0.59, 0.76, 1.0)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy = energy
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = color
        light.rotation_euler = (point - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Dusk backdrop")
    scene.world.color = (0.06, 0.07, 0.09)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 820
    scene.render.resolution_y = 820
    preview = ROOT.parents[1] / "Saved" / "Artifacts" / "CoopWaystation.png"
    preview.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(preview)
    bpy.ops.render.render(write_still=True)


def verify(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / "CoopWaystation.blend"))
    source = bpy.data.objects[NAME]
    assert len(source.data.materials) == 4
    assert all(material.node_tree.nodes.get("Principled BSDF") for material in source.data.materials)
    assert len(bpy.context.scene.objects) == 1, "Expected one editable render mesh"
    print("VERIFIED editable .blend with four material graphs and one mesh")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    visual = bpy.data.objects.get(NAME)
    assert visual and visual.type == "MESH"
    assert len(visual.data.materials) == 4, "Unexpected material slot count"
    assert len(bpy.context.scene.objects) == 1, "Visual-only export must contain one mesh"
    assert visual.data.uv_layers.get("UV0"), "Missing UV0"
    assert all(-0.0001 <= value <= 1.0001 for uv in visual.data.uv_layers["UV0"].data
               for value in uv.uv), "UV outside tile"
    bounds = [visual.matrix_world @ Vector(corner) for corner in visual.bound_box]
    assert abs(min(point.z for point in bounds)) < 0.0001 and 1.8 < max(point.z for point in bounds) < 2.0
    assert visual.matrix_world.translation.length < 0.0001, "Centered ground pivot moved during export"
    visual.data.calc_loop_triangles()
    tris = len(visual.data.loop_triangles)
    assert tris < 2500, f"Triangle budget exceeded: {tris}"
    dims = ", ".join(f"{axis:.3f}" for axis in visual.dimensions)
    print(f"VERIFIED {NAME}: {tris} triangles; {dims} m; +Z up; UV0; four slots; centered floor pivot")


if __name__ == "__main__":
    verify(build())
