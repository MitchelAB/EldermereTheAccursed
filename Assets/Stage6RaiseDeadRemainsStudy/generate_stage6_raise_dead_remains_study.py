"""Make one original dry human forearm-and-hand remains prop for Raise the Dead.

Run Blender -b --python-exit-code 1 --python this_file.py -- --preview.
Anatomical study only. The mesh faces distal along +X, with a floor-centred pivot.
"""

from math import cos, pi, sin
from pathlib import Path
from random import Random
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "Stage6RaiseDeadRemainsStudy.blend"
NAME = "SM_Stage6RaiseDeadForearmRemains"


def material(name, low, high, roughness, noise, bump_depth):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*(0.5 * (a + b) for a, b in zip(low, high)), 1)
    if mat.node_tree is None:
        mat.use_nodes = True
    tree = mat.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = roughness
    noise_node = tree.nodes.new("ShaderNodeTexNoise")
    noise_node.inputs["Scale"].default_value = noise
    noise_node.inputs["Detail"].default_value = 4.5
    coordinates = tree.nodes.new("ShaderNodeTexCoord")
    color = tree.nodes.new("ShaderNodeValToRGB")
    color.color_ramp.elements[0].position = 0.17
    color.color_ramp.elements[0].color = (*low, 1)
    color.color_ramp.elements[1].position = 0.88
    color.color_ramp.elements[1].color = (*high, 1)
    bump = tree.nodes.new("ShaderNodeBump")
    bump.inputs["Distance"].default_value = bump_depth
    bump.inputs["Strength"].default_value = 0.5
    tree.links.new(coordinates.outputs["Object"], noise_node.inputs["Vector"])
    tree.links.new(noise_node.outputs["Fac"], color.inputs[0])
    tree.links.new(color.outputs[0], shader.inputs["Base Color"])
    tree.links.new(noise_node.outputs["Fac"], bump.inputs["Height"])
    tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return mat


def bone(name, start, end, profile, mats, seed, sides=9, rough_end=False):
    """Sweep anatomy-specific cross-sections along a small curved shaft."""
    rng = Random(seed)
    start, end = Vector(start), Vector(end)
    direction = (end - start).normalized()
    side_axis = Vector((-direction.y, direction.x, 0)).normalized()
    top_axis = direction.cross(side_axis).normalized()
    vertices, faces = [], [tuple(reversed(range(sides)))]
    for position, width, thickness, lateral, height in profile:
        centre = start.lerp(end, position) + side_axis * lateral + top_axis * height
        for index in range(sides):
            angle = index * 2 * pi / sides
            contour = 1 + 0.067 * sin(3 * angle + position * 5 + seed) + rng.uniform(-0.028, 0.029)
            point = centre + side_axis * (cos(angle) * width * contour) + top_axis * (sin(angle) * thickness * contour)
            vertices.append(point)
    for row in range(len(profile) - 1):
        for index in range(sides):
            adjacent = (index + 1) % sides
            faces.append((row * sides + index, row * sides + adjacent,
                          (row + 1) * sides + adjacent, (row + 1) * sides + index))
    faces.append(tuple(range((len(profile) - 1) * sides, len(profile) * sides)))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    for mat in mats:
        mesh.materials.append(mat)
    uv = mesh.uv_layers.new(name="UV0")
    for face in mesh.polygons:
        is_side = 0 < face.index < len(faces) - 1
        face.use_smooth = is_side
        if rough_end and (face.index == 0 or 0 < face.index <= 3):
            face.material_index = 1
        seam = is_side and (face.index - 1) % sides == sides - 1
        for loop_index in face.loop_indices:
            index = mesh.loops[loop_index].vertex_index
            ring, sample = divmod(index, sides)
            if is_side:
                coord = (profile[ring][0], (sides if seam and sample == 0 else sample) / sides)
            else:
                angle = 2 * pi * sample / sides
                coord = (0.50 + 0.45 * cos(angle), 0.50 + 0.45 * sin(angle))
            uv.data[loop_index].uv = coord
    return obj


def small_bone(name, start, end, width, depth, mats, seed, form):
    # Larger ends and a slender diaphysis keep the dry bones distinct from rods.
    scale = {
        "carpal": ((0, 0.52), (0.25, 0.97), (0.65, 1), (1, 0.57)),
        "metacarpal": ((0, 0.71), (0.13, 1), (0.30, 0.68), (0.68, 0.57), (0.87, 0.81), (1, 0.66)),
        "phalanx": ((0, 0.66), (0.15, 1), (0.37, 0.70), (0.67, 0.66), (0.87, 0.82), (1, 0.54)),
        "tip": ((0, 0.64), (0.16, 0.90), (0.46, 0.61), (0.74, 0.77), (0.93, 1), (1, 0.58)),
    }[form]
    profile = [(position, width * radius, depth * radius, 0, 0.0008 * sin(position * pi))
               for position, radius in scale]
    return bone(name, start, end, profile, mats, seed, sides=8)


def anatomy(materials):
    pieces = []
    pieces.append(bone("Ulna / broad proximal olecranon and fine distal head", (-0.005, 0.015, 0.027),
                  (0.246, 0.023, 0.017), ((0, 0.007, 0.013, 0.0, 0.002), (0.045, 0.014, 0.017, 0, 0.006),
                   (0.108, 0.012, 0.013, 0.003, 0.003), (0.182, 0.009, 0.010, 0.002, -0.002),
                   (0.295, 0.0070, 0.0074, 0.0, -0.004), (0.445, 0.0062, 0.0070, -0.001, -0.004),
                   (0.605, 0.0058, 0.0061, -0.002, -0.004), (0.777, 0.0048, 0.0056, -0.002, -0.003),
                   (0.895, 0.0046, 0.0045, -0.001, -0.001), (0.958, 0.007, 0.0059, -0.001, 0.0),
                   (1.0, 0.0048, 0.0047, 0, -0.0003)), materials, 37, sides=12, rough_end=True))
    pieces.append(bone("Radius / disc head and wider distal wrist end", (0.014, -0.014, 0.025),
                  (0.247, -0.009, 0.018), ((0, 0.0070, 0.008, 0.0, 0.0), (0.040, 0.0094, 0.009, 0, 0.002),
                   (0.104, 0.0052, 0.0065, -0.001, -0.001), (0.168, 0.0058, 0.0063, -0.002, -0.002),
                   (0.295, 0.0070, 0.0075, -0.004, -0.003), (0.460, 0.0071, 0.0076, -0.006, -0.004),
                   (0.642, 0.0079, 0.0072, -0.006, -0.004), (0.782, 0.0088, 0.0088, -0.004, -0.003),
                   (0.895, 0.0125, 0.0127, -0.002, -0.001), (0.962, 0.0145, 0.013, 0, 0),
                   (1.0, 0.0120, 0.0100, 0, 0)), materials, 58, sides=12))

    # Two irregular carpal rows, with the pisiform offset toward the ulnar edge.
    carpal = (("Scaphoid", 0.251, -0.017, 0.017, 0.019, 0.010, 0.011),
              ("Lunate", 0.251, -0.0005, 0.019, 0.015, 0.008, 0.009),
              ("Triquetrum", 0.251, 0.015, 0.017, 0.015, 0.0075, 0.008),
              ("Pisiform", 0.254, 0.024, 0.012, 0.009, 0.006, 0.006),
              ("Trapezium", 0.266, -0.023, 0.018, 0.015, 0.007, 0.008),
              ("Trapezoid", 0.265, -0.011, 0.018, 0.015, 0.007, 0.007),
              ("Capitate", 0.266, 0.003, 0.022, 0.018, 0.008, 0.009),
              ("Hamate", 0.264, 0.017, 0.019, 0.017, 0.008, 0.008))
    for index, (name, x, y, z, size, width, thickness) in enumerate(carpal):
        pieces.append(small_bone(name, (x - size / 2, y + 0.002, z), (x + size / 2, y, z + 0.001),
                                 width, thickness, materials, 93 + index, "carpal"))

    # Digit I has two phalanges and sits in opposition. The other digits have
    # three, with unequal ray lengths and relaxed distal flexion.
    digits = (
        ("Thumb", ((0.270, -0.024, 0.016), (0.305, -0.057, 0.014), (0.328, -0.073, 0.011),
                    (0.346, -0.081, 0.007)), (0.0096, 0.0070, 0.0063)),
        ("Index", ((0.269, -0.012, 0.018), (0.337, -0.019, 0.023), (0.377, -0.022, 0.020),
                    (0.400, -0.028, 0.012), (0.416, -0.033, 0.006)), (0.0085, 0.0067, 0.0061, 0.0049)),
        ("Middle", ((0.272, 0.002, 0.021), (0.345, 0.001, 0.028), (0.389, 0.003, 0.023),
                     (0.417, 0.001, 0.014), (0.439, -0.006, 0.006)), (0.0084, 0.0068, 0.0056, 0.0047)),
        ("Ring", ((0.273, 0.013, 0.018), (0.335, 0.021, 0.025), (0.375, 0.027, 0.020),
                   (0.401, 0.030, 0.012), (0.419, 0.029, 0.006)), (0.0077, 0.0063, 0.0053, 0.0044)),
        ("Little", ((0.269, 0.025, 0.016), (0.324, 0.039, 0.020), (0.356, 0.048, 0.018),
                     (0.377, 0.051, 0.011), (0.392, 0.046, 0.006)), (0.0073, 0.0056, 0.0047, 0.0040)),
    )
    for digit, (name, joints, widths) in enumerate(digits):
        for index, (start, end, width) in enumerate(zip(joints, joints[1:], widths)):
            first, last = Vector(start), Vector(end)
            track = last - first
            first += track * 0.019
            last -= track * 0.027
            form = "metacarpal" if index == 0 else ("tip" if index == len(widths) - 1 else "phalanx")
            label = ("metacarpal", "proximal phalanx", "middle phalanx", "distal phalanx")[index]
            if name == "Thumb" and index == 2:
                label = "distal phalanx"
            pieces.append(small_bone(f"{name} / {label}", first, last, width, width * 0.80,
                                     materials, 183 + digit * 11 + index, form))
    return pieces


def preview(scene):
    ground = material("Review earth", (0.025, 0.023, 0.022), (0.077, 0.066, 0.053), 0.91, 22, 0.006)
    bpy.ops.mesh.primitive_plane_add(size=20)
    bpy.context.object.data.materials.append(ground)
    target = Vector((0.0, -0.009, 0.018))
    bpy.ops.object.camera_add(location=(0.131, -0.52, 0.53))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 0.553
    scene.camera = camera
    for pos, power, size, color in (((-0.33, -0.35, 0.43), 21, 0.37, (1.0, 0.87, 0.73)),
                                    ((0.23, 0.38, 0.28), 15, 0.31, (0.72, 0.84, 1.0)),
                                    ((0.30, -0.09, 0.37), 9, 0.26, (1.0, 0.94, 0.87))):
        bpy.ops.object.light_add(type="AREA", location=pos)
        light = bpy.context.object
        light.data.energy, light.data.size, light.data.color = power, size, color
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Subdued remains review environment")
    scene.world.color = (0.092, 0.10, 0.12)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1060, 740
    scene.render.filepath = str(ROOT / "Stage6RaiseDeadRemainsStudy.png")
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    materials = [
        material("Remains_WeatheredCorticalBone", (0.24, 0.196, 0.139), (0.53, 0.456, 0.339), 0.84, 190, 0.00062),
        material("Remains_AgedTrabecularBone", (0.107, 0.081, 0.058), (0.277, 0.212, 0.152), 0.93, 290, 0.0013),
    ]
    parts = anatomy(materials)
    all_points = [v.co.copy() for piece in parts for v in piece.data.vertices]
    base = Vector(((min(p.x for p in all_points) + max(p.x for p in all_points)) / 2,
                   (min(p.y for p in all_points) + max(p.y for p in all_points)) / 2,
                   min(p.z for p in all_points)))
    assembly = bpy.data.collections.new("Human forearm and hand / 29 editable bones")
    scene.collection.children.link(assembly)
    for piece in parts:
        for owner in tuple(piece.users_collection):
            owner.objects.unlink(piece)
        assembly.objects.link(piece)
        for vertex in piece.data.vertices:
            vertex.co -= base
        piece.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))

    bpy.ops.object.join()
    model = bpy.context.object
    model.name = model.data.name = NAME
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    path = ROOT / f"{NAME}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
    if "--preview" in sys.argv:
        preview(scene)
    return path


def verify(path):
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    parts = bpy.data.collections["Human forearm and hand / 29 editable bones"].objects
    assert len(parts) == 29
    assert "Thumb / distal phalanx" in parts and "Middle / middle phalanx" in parts
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path))
    obj = bpy.data.objects[NAME]
    assert len(bpy.context.scene.objects) == 1 and obj.type == "MESH"
    assert [mat.name for mat in obj.data.materials] == ["Remains_WeatheredCorticalBone", "Remains_AgedTrabecularBone"]
    assert {polygon.material_index for polygon in obj.data.polygons} == {0, 1}
    assert obj.matrix_world.translation.length < 1e-5 and obj.data.uv_layers.get("UV0")
    assert all(-1e-5 <= value <= 1.00001 for loop in obj.data.uv_layers["UV0"].data for value in loop.uv)
    points = [obj.matrix_world @ v.co for v in obj.data.vertices]
    assert abs(min(point.z for point in points)) < 1e-5
    assert all(abs(min(p[i] for p in points) + max(p[i] for p in points)) < 1e-5 for i in (0, 1))
    assert 0.43 < obj.dimensions.x < 0.46 and 0.12 < obj.dimensions.y < 0.16
    obj.data.calc_loop_triangles()
    triangles = len(obj.data.loop_triangles)
    assert triangles <= 3100, triangles
    print(f"VERIFIED 29 editable bones, Blender reopen and FBX round trip at {tuple(round(v, 4) for v in obj.dimensions)} m, {triangles} triangles")
    print("VERIFIED one static mesh, separate radius/ulna and 5 digit rays, grade pivot, two weathered bone slots and UV0")


if __name__ == "__main__":
    verify(build())
