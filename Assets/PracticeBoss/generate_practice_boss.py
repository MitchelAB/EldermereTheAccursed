"""Generate and verify the original WarlockStory practice boss static mesh.

Run Blender with -b --python-exit-code 1 --python followed by this script.
Pass -- --preview to render an image under Saved/Artifacts.
"""

from math import cos, sin, tau
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
NAME = "SM_PracticeCorruptedBeast"
UP = Vector((0, 0, 1))
WIDTH = Vector((0, 1, 0))


def material(name, low, high, roughness, scale=0.0, glow=None):
    asset = bpy.data.materials.new(name)
    asset.diffuse_color = (*tuple((a + b) * 0.5 for a, b in zip(low, high)), 1.0)
    if asset.node_tree is None:
        asset.use_nodes = True
    tree = asset.node_tree
    surface = tree.nodes.get("Principled BSDF")
    surface.inputs["Base Color"].default_value = asset.diffuse_color
    surface.inputs["Roughness"].default_value = roughness
    if scale:
        coords = tree.nodes.new("ShaderNodeTexCoord")
        noise = tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = scale
        noise.inputs["Detail"].default_value = 4.0
        ramp = tree.nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].position = 0.15
        ramp.color_ramp.elements[0].color = (*low, 1.0)
        ramp.color_ramp.elements[1].position = 0.84
        ramp.color_ramp.elements[1].color = (*high, 1.0)
        bump = tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.38
        bump.inputs["Distance"].default_value = 0.018
        tree.links.new(coords.outputs["Object"], noise.inputs["Vector"])
        tree.links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
        tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(ramp.outputs["Color"], surface.inputs["Base Color"])
        tree.links.new(bump.outputs["Normal"], surface.inputs["Normal"])
    if glow:
        surface.inputs["Emission Color"].default_value = (*glow, 1.0)
        surface.inputs["Emission Strength"].default_value = 0.45
    return asset


def mesh(name, vertices, faces, surface, smooth=False):
    data = bpy.data.meshes.new(f"{name} mesh")
    data.from_pydata(vertices, [], faces)
    data.update()
    data.materials.append(surface)
    if smooth:
        for polygon in data.polygons:
            polygon.use_smooth = True
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    return obj


def loft(name, rings, surface, sides=12, axis_hint=WIDTH, variation=0.0, smooth=True):
    centers = [Vector(row[0]) for row in rings]
    vertices = []
    for row, (center, side_radius, normal_radius) in enumerate(rings):
        direction = (centers[min(row + 1, len(centers) - 1)] - centers[max(0, row - 1)]).normalized()
        side = (axis_hint - direction * direction.dot(axis_hint)).normalized()
        normal = direction.cross(side).normalized()
        for corner in range(sides):
            angle = tau * corner / sides
            scale = 1.0 + variation * sin(corner * 5.2 + row * 2.3)
            vertices.append(centers[row] + scale * (side * (cos(angle) * side_radius)
                                                     + normal * (sin(angle) * normal_radius)))
    faces = [tuple(reversed(range(sides))), tuple(range(len(vertices) - sides, len(vertices)))]
    for row in range(len(rings) - 1):
        lower = row * sides
        upper = lower + sides
        for corner in range(sides):
            following = (corner + 1) % sides
            faces.append((lower + corner, lower + following, upper + following, upper + corner))
    return mesh(name, vertices, faces, surface, smooth)


def ellipsoid(name, center, scale, surface, subdivisions=2, smooth=False, rotations=(0, 0, 0)):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=subdivisions, radius=1.0, location=center)
    obj = bpy.context.object
    obj.name = name
    obj.scale = scale
    obj.rotation_euler = rotations
    obj.data.materials.append(surface)
    if smooth:
        for polygon in obj.data.polygons:
            polygon.use_smooth = True
    return obj


def carapace(name, location, sizes, surface, angle=0.0):
    x, y, z = location
    w, d, rise = sizes
    return loft(name, [
        ((x - 0.02, y, z), w * 0.74, d),
        ((x, y, z + rise * 0.24), w, d * 0.85),
        ((x + angle, y + w * 0.08, z + rise * 0.79), w * 0.56, d * 0.60),
        ((x + angle * 1.22, y + w * 0.17, z + rise), w * 0.27, d * 0.24),
    ], surface, sides=6, variation=0.13, smooth=False)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0

    hide = material("PracticeBeast_AshenHide", (0.042, 0.047, 0.044), (0.212, 0.201, 0.169), 0.86, 36)
    horn = material("PracticeBeast_WeatheredHorn", (0.11, 0.094, 0.076), (0.35, 0.309, 0.25), 0.77, 49)
    plate = material("PracticeBeast_SlateCarapace", (0.021, 0.035, 0.037), (0.14, 0.178, 0.147), 0.71, 27)
    shadow = material("PracticeBeast_DeepShadow", (0.013, 0.01, 0.011), (0.04, 0.023, 0.022), 0.72)
    amber = material("PracticeBeast_SealedAmber", (0.28, 0.082, 0.018), (0.81, 0.35, 0.077), 0.44,
                     glow=(0.82, 0.22, 0.018))

    parts = [
        loft("Forward pitched torso", [
            ((-0.215, 0.0, 0.67), 0.123, 0.12),
            ((-0.182, 0.0, 0.76), 0.228, 0.184),
            ((-0.147, 0.0, 0.94), 0.245, 0.20),
            ((-0.095, 0.0, 1.13), 0.285, 0.248),
            ((0.017, 0.0, 1.31), 0.357, 0.273),
            ((0.088, 0.0, 1.51), 0.373, 0.275),
            ((0.149, 0.0, 1.65), 0.294, 0.214),
            ((0.177, 0.0, 1.71), 0.175, 0.148),
        ], hide, sides=16, variation=0.062),
        loft("Heavy low neck", [
            ((0.122, 0, 1.428), 0.262, 0.238),
            ((0.269, 0, 1.473), 0.265, 0.236),
            ((0.424, 0, 1.503), 0.215, 0.207),
        ], hide, sides=12, variation=0.048),
        loft("Blunt scavenger skull", [
            ((0.285, 0, 1.502), 0.158, 0.165),
            ((0.396, 0, 1.524), 0.224, 0.215),
            ((0.511, 0, 1.515), 0.227, 0.182),
            ((0.587, 0, 1.473), 0.177, 0.142),
            ((0.702, 0, 1.432), 0.13, 0.106),
            ((0.768, 0, 1.436), 0.123, 0.096),
            ((0.79, 0, 1.441), 0.095, 0.073),
        ], hide, sides=12, variation=0.05),
        ellipsoid("Blunt nose", (0.791, 0, 1.451), (0.048, 0.113, 0.067), shadow, smooth=True),
        ellipsoid("Recessed mouth", (0.619, 0, 1.348), (0.193, 0.145, 0.065), shadow, smooth=True),
        loft("Low mandible", [
            ((0.448, 0, 1.334), 0.159, 0.082),
            ((0.546, 0, 1.293), 0.151, 0.077),
            ((0.682, 0, 1.302), 0.122, 0.053),
            ((0.763, 0, 1.325), 0.089, 0.042),
        ], hide, variation=0.055),
        loft("Short counterbalance tail", [
            ((-0.307, 0.0, 0.833), 0.132, 0.106),
            ((-0.446, -0.015, 0.745), 0.111, 0.085),
            ((-0.574, -0.028, 0.667), 0.073, 0.061),
            ((-0.674, -0.062, 0.626), 0.03, 0.032),
        ], hide, sides=9, variation=0.077),
    ]

    for side in (-1, 1):
        # Distinct heavy forelimb and compact digitigrade hind limb.
        parts.extend((
            loft("Hanging forelimb", [
                ((0.073, 0.275 * side, 1.531), 0.172, 0.186),
                ((0.18, 0.388 * side, 1.424), 0.199, 0.195),
                ((0.245, 0.448 * side, 1.221), 0.170, 0.163),
                ((0.314, 0.482 * side, 0.990), 0.127, 0.127),
                ((0.485, 0.478 * side, 0.79), 0.177, 0.151),
                ((0.558, 0.464 * side, 0.577), 0.112, 0.111),
                ((0.608, 0.46 * side, 0.513), 0.091, 0.098),
            ], hide, sides=12, variation=0.072),
            ellipsoid("Weight bearing hand", (0.622, 0.465 * side, 0.452),
                      (0.121, 0.125, 0.151), hide, smooth=True),
            loft("Digitigrade hind limb", [
                ((-0.225, 0.171 * side, 0.914), 0.155, 0.166),
                ((-0.243, 0.246 * side, 0.776), 0.167, 0.199),
                ((-0.161, 0.269 * side, 0.605), 0.124, 0.139),
                ((0.005, 0.254 * side, 0.425), 0.103, 0.112),
                ((-0.189, 0.231 * side, 0.258), 0.084, 0.095),
                ((-0.115, 0.248 * side, 0.144), 0.065, 0.078),
            ], hide, sides=12, variation=0.055),
            loft("Broad forefoot", [
                ((-0.172, 0.247 * side, 0.092), 0.067, 0.078),
                ((-0.082, 0.247 * side, 0.093), 0.096, 0.093),
                ((0.029, 0.252 * side, 0.081), 0.108, 0.081),
                ((0.112, 0.252 * side, 0.055), 0.083, 0.055),
            ], hide, sides=12),
            loft("Torn round ear", [
                ((0.382, 0.172 * side, 1.613), 0.10, 0.063),
                ((0.331, 0.253 * side, 1.681), 0.065, 0.049),
                ((0.274, 0.307 * side, 1.734), 0.029, 0.032),
            ], hide, sides=8, axis_hint=UP, variation=0.082),
            ellipsoid("Deep-set eye socket", (0.536, 0.20 * side, 1.534), (0.084, 0.027, 0.058), shadow,
                      smooth=True, rotations=(0, -0.34, 0)),
            ellipsoid("Small amber eye", (0.551, 0.223 * side, 1.529), (0.031, 0.012, 0.024), amber,
                      smooth=True, rotations=(0, -0.34, 0)),
            ellipsoid("Carved brow ridge", (0.512, 0.205 * side, 1.585), (0.118, 0.046, 0.049), hide,
                      smooth=True, rotations=(0, 0.24, 0)),
            ellipsoid("Nostril", (0.807, 0.079 * side, 1.463), (0.024, 0.034, 0.023), shadow),
        ))

        for index in range(3):
            finger_y = (0.399 + 0.059 * index) * side
            parts.append(loft("Blunt crooked finger", [
                ((0.643, finger_y, 0.43), 0.033, 0.036),
                ((0.709, finger_y + 0.004 * side, 0.344), 0.031, 0.032),
                ((0.672, finger_y + 0.008 * side, 0.287 + index * 0.009), 0.018, 0.03),
            ], horn, sides=7, smooth=False))
            parts.append(ellipsoid("Square hoof claw", (0.14, (0.189 + index * 0.058) * side, 0.043),
                                   (0.069, 0.029, 0.043), horn))
        for index in range(3):
            parts.append(ellipsoid("Squared tooth", (0.57 + index * 0.057, (0.125 - index * 0.01) * side, 1.352),
                                   (0.022, 0.017, 0.047 if index == 0 else 0.032), horn,
                                   subdivisions=1, rotations=(0, -0.17, 0)))

        parts.extend((
            carapace("Corrupted shoulder seam", (-0.074, 0.268 * side, 1.576),
                     (0.15, 0.155, 0.206 if side == -1 else 0.157), plate, -0.112),
            carapace("Corrupted shoulder shelf", (0.056, 0.351 * side, 1.507),
                     (0.131, 0.125, 0.188 if side == -1 else 0.15), plate, -0.029),
            carapace("Shoulder horn growth", (0.163, 0.29 * side, 1.624),
                     (0.081, 0.084, 0.17 if side == -1 else 0.13), horn, -0.059),
            carapace("Corrupted forearm shelf", (0.43, 0.585 * side, 0.787),
                     (0.07, 0.074, 0.131), plate, -0.12),
        ))
        for index in range(2):
            parts.append(ellipsoid("Amber shoulder fissure", (0.156 - index * 0.089, 0.425 * side, 1.535 + index * 0.034),
                                   (0.039, 0.014, 0.024), amber, subdivisions=1,
                                   rotations=(0, 0.19 * side, 0)))

    for index, (x, z, size) in enumerate(((-0.118, 1.654, 0.127), (-0.249, 1.53, 0.146),
                                         (-0.324, 1.39, 0.141), (-0.36, 1.245, 0.13),
                                         (-0.364, 1.105, 0.095))):
        parts.append(carapace("Splintered spine", (x, 0, z), (size, size * 0.9, size * 1.48),
                              plate if index % 2 else horn, -size * 0.73))

    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    visual = bpy.context.object
    visual.name = NAME
    visual.data.name = NAME
    visual["purpose"] = "Original WarlockStory non-canon first boss practice visual"
    visual["orientation"] = "Blender +X muzzle, +Z up, origin at floor/capsule footprint"
    visual["collision"] = "Visual-only. Use the existing enemy capsule."
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.uv.smart_project(angle_limit=1.15192, island_margin=0.008)
    bpy.ops.object.mode_set(mode="OBJECT")
    visual.data.uv_layers.active.name = "UV0"

    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / "PracticeCorruptedBeast.blend"))

    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(
        filepath=str(path), use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_UNITS", axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE",
    )
    if "--preview" in sys.argv:
        render_preview(scene)
    return path


def render_preview(scene):
    bpy.ops.mesh.primitive_plane_add(size=50)
    backdrop = material("Preview backdrop", (0.028, 0.032, 0.039), (0.028, 0.032, 0.039), 0.88)
    bpy.context.object.data.materials.append(backdrop)
    target = Vector((0.14, 0.0, 0.96))
    bpy.ops.object.camera_add(location=(3.23, -4.63, 2.69))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 2.81
    scene.camera = camera
    for location, energy, size, color in [
        ((3.05, -2.48, 4.37), 760, 2.58, (1.0, 0.78, 0.65)),
        ((0.05, 2.75, 3.46), 890, 2.16, (0.62, 0.8, 1.0)),
        ((-2.83, -1.81, 2.42), 530, 2.51, (0.73, 0.82, 1.0)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy = energy
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Preview world")
    scene.world.color = (0.08, 0.08, 0.08)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 900
    scene.render.resolution_y = 812
    path = ROOT.parents[1] / "Saved" / "Artifacts" / "PracticeCorruptedBeast.png"
    path.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


def verify(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.wm.open_mainfile(filepath=str(ROOT / "PracticeCorruptedBeast.blend"))
    source = bpy.data.objects[NAME]
    assert len(source.data.materials) == 5
    assert all(material.node_tree.nodes.get("Principled BSDF") for material in source.data.materials)
    assert len(bpy.context.scene.objects) == 1, "Expected one visual mesh"
    print("VERIFIED editable .blend, one mesh and five material graphs")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    visual = bpy.data.objects.get(NAME)
    assert visual and visual.type == "MESH", "Missing render mesh"
    assert len(visual.data.materials) == 5, "Unexpected material slot count"
    assert len(bpy.context.scene.objects) == 1, "Visual-only export must be one mesh"
    assert visual.data.uv_layers.get("UV0"), "Missing UV0"
    for loop in visual.data.uv_layers["UV0"].data:
        assert all(-0.0001 <= value <= 1.0001 for value in loop.uv), "UV outside tile"
    bounds = [visual.matrix_world @ Vector(co) for co in visual.bound_box]
    assert abs(min(co.z for co in bounds)) < 0.002, "Floor origin moved or visible feet float"
    assert 1.77 < max(co.z for co in bounds) < 1.91, "Unexpected beast height"
    assert 0.819 < max(co.x for co in bounds) < 0.86, "Muzzle orientation or scale changed"
    assert visual.matrix_world.translation.length < 0.0001, "Pivot moved during export"
    visual.data.calc_loop_triangles()
    tris = len(visual.data.loop_triangles)
    assert tris < 4300, f"Triangle budget exceeded: {tris}"
    dims = ", ".join(f"{axis:.3f}" for axis in visual.dimensions)
    print(f"VERIFIED {NAME}: {tris} triangles; {dims} m; +X muzzle, +Z up; UV0; five slots; floor pivot")


if __name__ == "__main__":
    verify(build())
