"""Build and verify the original WarlockStory escape rehearsal surround.

Run Blender with -b --python-exit-code 1 --python followed by this script.
Add -- --preview for a rendered review image under Saved/Artifacts.
"""

from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parent
NAME = "SM_PracticeEscapePortal"


def material(name, dark, light, roughness, metal=0.0, grain=0.0):
    result = bpy.data.materials.new(name)
    result.diffuse_color = (*tuple((a + b) * 0.5 for a, b in zip(dark, light)), 1.0)
    if result.node_tree is None:
        result.use_nodes = True
    tree = result.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = result.diffuse_color
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metal
    if grain:
        coordinates = tree.nodes.new("ShaderNodeTexCoord")
        texture = tree.nodes.new("ShaderNodeTexNoise")
        texture.inputs["Scale"].default_value = grain
        texture.inputs["Detail"].default_value = 4.0
        ramp = tree.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].position = 0.14
        ramp.color_ramp.elements[0].color = (*dark, 1.0)
        ramp.color_ramp.elements[1].position = 0.88
        ramp.color_ramp.elements[1].color = (*light, 1.0)
        bump = tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.5
        bump.inputs["Distance"].default_value = 0.034
        tree.links.new(coordinates.outputs["Object"], texture.inputs["Vector"])
        tree.links.new(texture.outputs["Fac"], ramp.inputs["Fac"])
        tree.links.new(texture.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(ramp.outputs["Color"], shader.inputs["Base Color"])
        tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return result


def prism(name, outline, depths, surface, edge=0.0):
    """Extrude a YZ outline along the direction of travel, Blender +X."""
    vertices = [(x, y, z) for x in depths for y, z in outline]
    count = len(outline)
    faces = [tuple(reversed(range(count))), tuple(range(count, count * 2))]
    faces.extend((index, (index + 1) % count, (index + 1) % count + count, index + count)
                 for index in range(count))
    mesh = bpy.data.meshes.new(f"{name} mesh")
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    mesh.materials.append(surface)
    result = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(result)
    if edge:
        bpy.context.view_layer.objects.active = result
        modifier = result.modifiers.new("Broken stone edges", "BEVEL")
        modifier.width = edge
        modifier.segments = 1
        bpy.ops.object.modifier_apply(modifier=modifier.name)
    return result


def block(name, inner, outer, bottom, top, depths, surface, side=1, chip=0.035):
    outline = [
        (inner * side, bottom), ((outer - chip) * side, bottom),
        (outer * side, bottom + chip), (outer * side, top - chip * 1.3),
        ((outer - chip * 1.7) * side, top), ((inner + chip * 0.46) * side, top),
        (inner * side, top - chip * 0.72),
    ]
    return prism(name, outline, depths, surface, min(chip * 0.45, 0.023))


def sample(points, t):
    s = 1.0 - t
    weights = (s ** 3, 3 * s * s * t, 3 * s * t * t, t ** 3)
    return Vector(tuple(sum(p[axis] * w for p, w in zip(points, weights)) for axis in range(2)))


INNER = ((0.86, 2.275), (0.84, 2.55), (0.45, 2.79), (0.0, 2.925))
OUTER = ((1.16, 2.255), (1.16, 2.68), (0.63, 3.067), (0.0, 3.268))


def wedge(side, start, end, inside, outside):
    outline = []
    for angle, thickness in ((start, inside), (start, outside), (end, outside), (end, inside)):
        point = sample(INNER, angle).lerp(sample(OUTER, angle), thickness)
        outline.append((point.x * side, point.y))
    return outline


def profile_bar(name, side, points, surface):
    """Extrude a broken iron strip whose inner edge stays inside the jamb."""
    profile = [(side * y, z) for y, z in points]
    return prism(name, profile, (-0.548, -0.448), surface, 0.009)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0

    wall = material("EscapePortal_ColdRubble", (0.075, 0.082, 0.085), (0.231, 0.226, 0.204), 0.91, grain=39.0)
    cut = material("EscapePortal_CutLimestone", (0.151, 0.150, 0.135), (0.361, 0.342, 0.286), 0.88, grain=44.0)
    damp = material("EscapePortal_DampMasonry", (0.048, 0.058, 0.049), (0.167, 0.185, 0.146), 0.94, grain=50.0)
    iron = material("EscapePortal_OxidizedIron", (0.033, 0.029, 0.024), (0.142, 0.084, 0.048), 0.52, 0.62, 58.0)
    parts = []

    for side in (-1, 1):
        for index, (top, edge_offset) in enumerate([(0.293, 0.0), (0.649, -0.015), (1.02, 0.025),
                                                    (1.36, -0.027), (1.72, 0.016), (2.005, -0.02),
                                                    (2.275, 0.01)]):
            bottom = (0.0, 0.309, 0.665, 1.036, 1.376, 1.736, 2.021)[index]
            inset = 0.86 + (0.014 if index in (2, 5) else 0.0)
            parts.extend((
                block("Deep reveal masonry", inset, 1.38 + edge_offset, bottom, top,
                      (-0.49 + edge_offset, 0.64 - edge_offset), damp if index % 3 == 1 else wall, side),
                block("Tunnel facade block", 0.965, 1.49 + edge_offset, bottom, top,
                      (-0.817 + edge_offset, -0.472 + edge_offset), wall if index % 4 != 3 else damp, side,
                      0.049 if index in (0, 4) else 0.033),
            ))

        for index, (bottom, top, left, right) in enumerate([
            (2.259, 2.585, 1.14, 1.51),
            (2.591, 2.882, 1.12, 1.46),
            (2.890, 3.158 if side > 0 else 3.013, 0.806, 1.469 if side > 0 else 1.382),
        ]):
            parts.append(block("Broken wall shoulder", left, right, bottom, top,
                               (-0.73 + 0.04 * index, 0.48 + 0.07 * index), wall, side, 0.063))

        for index in range(10):
            start = index / 10.0 + 0.0024
            end = (index + 1) / 10.0 - (0.0003 if index == 9 else 0.0032)
            relief = (-0.008, 0.021, -0.029, 0.007, -0.014)[(index + (side + 1) // 2) % 5]
            parts.extend((
                prism("Deep vault block", wedge(side, start, end, 0.0, 1.0),
                      (-0.60 + relief * 0.35, 0.633 - relief * 0.45),
                      cut if index % 3 == 0 else damp),
                prism("Exposed arch facing", wedge(side, start, end, 0.17, 1.04),
                      (-0.827 + relief, -0.557 + relief), cut if index % 4 != 2 else wall, 0.023),
                prism("Exterior stone casing", wedge(side, start, end, 0.10, 0.79),
                      (0.565 - relief, 0.678 - relief), cut),
            ))

        # The original grille has broken toward the masonry. Its lowest horizontal
        # remnant and all the sheared vertical bars stay outside the walkable opening.
        parts.extend((
            profile_bar("Broken grille anchor", side,
                        [(1.275, 0.245), (1.380, 0.252), (1.384, 1.995),
                         (1.344, 2.012), (1.29, 1.975)], iron),
            profile_bar("Sheared upright", side,
                        [(1.072, 0.259), (1.122, 0.267), (1.151, 1.627), (1.179, 1.738),
                         (1.151, 1.728), (1.101, 1.686)], iron),
            profile_bar("Outward broken tine", side,
                        [(0.932, 0.41), (0.979, 0.412), (0.986, 0.829),
                         (1.044, 0.973), (1.003, 0.955), (0.932, 0.844)], iron),
            profile_bar("Sheared grille crosspiece", side,
                        [(0.91, 0.564), (1.379, 0.592), (1.383, 0.653),
                         (1.04, 0.632), (0.917, 0.606)], iron),
            profile_bar("Upper bracket fragment", side,
                        [(1.13, 1.58), (1.385, 1.56), (1.387, 1.60), (1.141, 1.643)], iron),
        ))

        for index, (inner, outer, height, depths) in enumerate([
            (1.04, 1.39, 0.172, (-0.924, -0.582)), (1.34, 1.535, 0.154, (-0.987, -0.789)),
            (0.939, 1.157, 0.08, (-1.053, -0.742)), (1.256, 1.461, 0.113, (-0.69, -0.63)),
        ]):
            pieces = [(inner * side, 0.0), (outer * side, 0.0), (outer * side, height * 0.4),
                      ((outer - 0.045) * side, height), ((inner + 0.037) * side, height * 0.83),
                      (inner * side, height * 0.32)]
            parts.append(prism("Fallen chisel rubble", pieces, depths, cut if index == 1 else damp, 0.012))

    parts.extend((
        prism("Struck keystone scarp", [(-0.16, 3.012), (0.171, 3.002), (0.193, 3.191),
                                       (0.068, 3.302), (-0.093, 3.282), (-0.193, 3.165)],
              (-0.846, -0.45), cut, 0.029),
        prism("Broken crest stub", [(0.241, 3.12), (0.581, 3.02), (0.571, 3.198),
                                    (0.401, 3.259), (0.308, 3.224)],
              (-0.48, 0.13), wall, 0.025),
    ))

    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    visual = bpy.context.object
    visual.name = NAME
    visual.data.name = NAME
    visual["purpose"] = "Original WarlockStory non-canon escape rehearsal surround"
    visual["orientation"] = "Enter from Blender -X; travel +X; y spans width; +Z up; pivot at grade."
    visual["collision"] = "Visual only. Preserve the clear passage with separate gameplay collision."
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.uv.smart_project(angle_limit=1.15192, island_margin=0.008)
    bpy.ops.object.mode_set(mode="OBJECT")
    visual.data.uv_layers.active.name = "UV0"

    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / "PracticeEscapePortal.blend"))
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
    floor_mat = material("Preview ground", (0.072, 0.074, 0.066), (0.18, 0.165, 0.139), 0.91, grain=13.0)
    bpy.context.object.data.materials.append(floor_mat)
    target = Vector((-0.11, 0.0, 1.51))
    bpy.ops.object.camera_add(location=(-5.7, -2.6, 2.46))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 4.8
    scene.camera = camera
    for location, energy, size, color, aim in [
        ((-4.8, -4.2, 4.6), 640, 4.5, (0.62, 0.78, 1.0), target),
        ((-1.4, 3.8, 4.12), 290, 3.8, (0.62, 0.76, 1.0), target),
        ((3.12, -0.2, 4.2), 2500, 3.1, (1.0, 0.865, 0.651), Vector((-1.6, 0.0, 0.0))),
    ]:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy = energy
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = color
        light.rotation_euler = (aim - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Exterior mist preview")
    scene.world.color = (0.14, 0.15, 0.17)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 960
    scene.render.resolution_y = 848
    preview = ROOT.parents[1] / "Saved" / "Artifacts" / "PracticeEscapePortal.png"
    preview.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(preview)
    bpy.ops.render.render(write_still=True)


def verify(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / "PracticeEscapePortal.blend"))
    source = bpy.data.objects[NAME]
    assert len(source.data.materials) == 4
    assert all(material.node_tree.nodes.get("Principled BSDF") for material in source.data.materials)
    assert len(bpy.context.scene.objects) == 1, "Escape portal export is a single visual mesh"
    print("VERIFIED editable .blend, one scene object and four material graphs")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    visual = bpy.data.objects.get(NAME)
    assert visual and visual.type == "MESH", "Missing render mesh"
    assert len(visual.data.materials) == 4, "Unexpected material slot count"
    assert len(bpy.context.scene.objects) == 1, "Expected no collision geometry"
    assert visual.data.uv_layers.get("UV0"), "Missing UV0"
    assert all(-0.0001 <= value <= 1.0001 for uv in visual.data.uv_layers["UV0"].data
               for value in uv.uv), "UV outside tile"
    source_vertices = [visual.matrix_world @ vertex.co for vertex in visual.data.vertices]
    bvh = BVHTree.FromPolygons(source_vertices, [tuple(face.vertices) for face in visual.data.polygons])
    # Sample the requested width and height along the complete thickness of the surround.
    for horizontal in range(-8, 9):
        for vertical in range(1, 46):
            y, z = horizontal * 0.1, vertical * 0.05
            assert bvh.ray_cast((-1.2, y, z), (1, 0, 0), 2.4)[0] is None, f"Opening blocked at {y=}, {z=}"
    assert abs(min(point.z for point in source_vertices)) < 0.001, "Floor pivot does not meet base"
    assert visual.matrix_world.translation.length < 0.0001, "Pivot moved during export"
    assert 3.2 < max(point.z for point in source_vertices) < 3.35, "Import height changed"
    visual.data.calc_loop_triangles()
    tris = len(visual.data.loop_triangles)
    assert tris < 5700, f"Triangle budget exceeded: {tris}"
    dims = ", ".join(f"{axis:.3f}" for axis in visual.dimensions)
    print(f"VERIFIED {NAME}: {tris} triangles; {dims} m; +X travel; 1.60 x 2.25 m sampled opening; "
          "UV0; four slots; floor pivot; no collision hulls")


if __name__ == "__main__":
    verify(build())
