"""Render three provisional, abstract WarlockStory entity portraits in Blender.

Blender -b --python-exit-code 1 --python generate_campaign_entity_previews.py
Pass -- --scene-only to rebuild the editable Blender file without rendering.
The scenes use procedural geometry and materials, with no external dependencies.
"""

from math import cos, pi, sin
from pathlib import Path
from random import Random
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
SIZE = (720, 900)
SOURCE = ROOT / "CampaignEntityPreviews.blend"
SCENES = (
    ("UnboundVoid", "The Unbound Void", (0.27, 0.16, 0.67), (0.31, 0.42, 1.0)),
    ("WitheredKing", "The Withered King", (0.13, 0.32, 0.29), (0.35, 0.78, 0.67)),
    ("CrimsonSovereign", "The Crimson Sovereign", (0.50, 0.10, 0.12), (1.0, 0.24, 0.18)),
)


def material(name, color, roughness, metal=0, glow=0, noise=0):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1)
    if mat.node_tree is None:
        mat.use_nodes = True
    tree = mat.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = mat.diffuse_color
    shader.inputs["Metallic"].default_value = metal
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Emission Color"].default_value = mat.diffuse_color
    shader.inputs["Emission Strength"].default_value = glow
    if noise:
        texture = tree.nodes.new("ShaderNodeTexNoise")
        texture.inputs["Scale"].default_value = noise
        texture.inputs["Detail"].default_value = 4
        coordinates = tree.nodes.new("ShaderNodeTexCoord")
        tree.links.new(coordinates.outputs["Object"], texture.inputs["Vector"])
        color_range = tree.nodes.new("ShaderNodeValToRGB")
        color_range.color_ramp.elements[0].position = 0.16
        color_range.color_ramp.elements[0].color = (*(value * 0.41 for value in color), 1)
        color_range.color_ramp.elements[1].position = 0.90
        color_range.color_ramp.elements[1].color = (*(value * 1.35 for value in color), 1)
        bump = tree.nodes.new("ShaderNodeBump")
        bump.inputs["Distance"].default_value = 0.014
        bump.inputs["Strength"].default_value = 0.4
        tree.links.new(texture.outputs["Fac"], color_range.inputs[0])
        tree.links.new(color_range.outputs[0], shader.inputs["Base Color"])
        tree.links.new(texture.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return mat


def mesh(name, vertices, faces, mat, smooth=False):
    data = bpy.data.meshes.new(name)
    data.from_pydata(vertices, [], faces)
    data.update()
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    data.materials.append(mat)
    for face in data.polygons:
        face.use_smooth = smooth
    return obj


def loft(name, rings, mat, smooth=False):
    count = len(rings[0])
    faces = [tuple(reversed(range(count))), tuple(range((len(rings) - 1) * count, len(rings) * count))]
    for row in range(len(rings) - 1):
        for n in range(count):
            a, b = row * count + n, row * count + (n + 1) % count
            faces.append((a, b, b + count, a + count))
    return mesh(name, [point for ring in rings for point in ring], faces, mat, smooth)


def sphere(name, location, scale, mat, angular=False):
    if angular:
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=1, location=location)
    else:
        bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=16, radius=1, location=location)
    obj = bpy.context.object
    obj.name, obj.scale = name, scale
    obj.data.materials.append(mat)
    for face in obj.data.polygons:
        face.use_smooth = not angular
    return obj


def stroke(name, points, mat, radius, radii=None):
    curve = bpy.data.curves.new(name, "CURVE")
    curve.dimensions = "3D"
    curve.resolution_u = 10
    curve.bevel_resolution = 2
    curve.bevel_depth = radius
    curve.use_fill_caps = True
    spline = curve.splines.new("BEZIER")
    spline.bezier_points.add(len(points) - 1)
    for index, (point, coordinate) in enumerate(zip(spline.bezier_points, points)):
        point.co = coordinate
        point.handle_right_type = point.handle_left_type = "AUTO"
        if radii:
            point.radius = radii[index]
    obj = bpy.data.objects.new(name, curve)
    bpy.context.collection.objects.link(obj)
    curve.materials.append(mat)
    return obj


def arc(name, center, horizontal, vertical, turn, begin, end, mat, radius):
    x, y, z = center
    points = []
    for i in range(25):
        angle = begin + (end - begin) * i / 24
        points.append((x + horizontal * cos(angle), y + turn * sin(angle), z + vertical * sin(angle)))
    return stroke(name, points, mat, radius, [0.25] + [1.0] * 23 + [0.25])


def robe(rock, ridge, slope=0.0):
    rings = []
    profile = ((-0.24, 0.78, 0.31), (0.17, 0.71, 0.26), (0.48, 0.62, 0.265),
               (0.69, 0.56, 0.24), (0.86, 0.50, 0.22), (0.98, 0.31, 0.19), (1.09, 0.14, 0.14))
    for row, (height, width, thickness) in enumerate(profile):
        ring = []
        for sample in range(32):
            angle = 2 * pi * sample / 32
            folds = 1 + 0.09 * sin(9 * angle + row * 0.7) + 0.055 * cos(13 * angle - 0.4 * row)
            ring.append((width * folds * cos(angle), thickness * folds * sin(angle),
                         height + cos(angle) * slope + 0.017 * sin(angle * 7 + row)))
        rings.append(ring)
    loft("Pleated mantle effigy", rings, rock, True)
    for side in (-1, 1):
        for i in range(5):
            shift = i * 0.064
            stroke("Weathered mantle ridge", [(side * (0.10 + shift * 0.32), -0.162, 1.09 - i * 0.014),
                   (side * (0.17 + shift * 0.7), -0.214, 0.91 - 0.025 * i),
                   (side * (0.22 + shift), -0.260, 0.45 - 0.021 * i),
                   (side * (0.24 + shift), -0.261, 0.17 - 0.025 * i)], ridge,
                   0.006 + 0.002 * (i % 3), (0.35, 1.0, 0.71, 0.05))


def dust(mat, seed, amount):
    rng = Random(seed)
    points, faces = [], []
    for _ in range(amount):
        x, y, z = rng.uniform(-0.72, 0.72), rng.uniform(-0.16, 0.40), rng.uniform(0.52, 2.13)
        r = rng.uniform(0.002, 0.007)
        i = len(points)
        points.extend([(x + r, y, z), (x, y + r, z), (x - r, y, z), (x, y - r, z), (x, y, z + r), (x, y, z - r)])
        for j in range(4):
            faces.append((i + j, i + (j + 1) % 4, i + 4))
            faces.append((i + (j + 1) % 4, i + j, i + 5))
    mesh("Sparse suspended motes", points, faces, mat)


def plate_fragment(name, begin, end, thickness, rock, index):
    rings = []
    for depth in (-0.165, 0.076):
        vertices = []
        for direction, angles in ((1, (begin, (begin + end) / 2, end)), (-1, (end, (begin + end) / 2, begin))):
            for angle in angles:
                drift = 0.028 * sin(angle * 9 + index)
                rx = (0.323 if direction > 0 else 0.172) + drift
                rz = (0.416 if direction > 0 else 0.222) + drift
                vertices.append((rx * cos(angle), depth + thickness * sin(angle * 7 + index), 1.50 + rz * sin(angle)))
        rings.append(vertices)
    return loft(name, rings, rock)


def void_form(glow, trace):
    rock = material("Void / fractured obsidian", (0.053, 0.048, 0.081), 0.43, 0.39, noise=27)
    cloak = material("Void / dark volcanic mantle", (0.023, 0.027, 0.044), 0.78, noise=36)
    core = material("Void / dense optical core", (0.007, 0.005, 0.024), 0.21, 0.58)
    robe(cloak, rock, 0.012)
    for index in range(9):
        a = 2 * pi * index / 9
        plate_fragment("Suspended broken obsidian shell", a + 0.042, a + 2 * pi / 9 - 0.037, 0.036, rock, index)
    orb = sphere("Dense suspended core", (0.0, -0.052, 1.50), (0.135, 0.120, 0.158), core)
    orb.rotation_euler.y = 0.23
    arc("Soul trace around the core", (0.0, -0.164, 1.50), 0.147, 0.161, 0.055, 1.2, 4.65, glow, 0.006)
    arc("Distorted gravity orbit", (0, 0.061, 1.48), 0.433, 0.123, 0.31, -0.14, 5.38, trace, 0.008)
    arc("High broken orbit", (0, 0.12, 1.55), 0.41, 0.42, 0.12, 0.18, 2.76, trace, 0.0038)
    stroke("Torn soul trace", [(-0.26, -0.153, 1.19), (-0.15, -0.231, 1.112), (-0.13, -0.226, 0.94),
          (-0.084, -0.26, 0.775), (0.026, -0.29, 0.68)], glow, 0.009, (0.1, 0.55, 1, 0.5, 0.02))
    dust(glow, 917, 58)


def withered_form(glow, trace):
    linen = material("Withered / soot-dark fabric", (0.030, 0.039, 0.034), 0.89, noise=29)
    bone = material("Withered / eroded bone-like stone", (0.213, 0.195, 0.149), 0.72, noise=44)
    marrow = material("Withered / dark mineral seams", (0.096, 0.088, 0.068), 0.73, noise=35)
    iron = material("Withered / mineralized iron", (0.102, 0.114, 0.088), 0.55, 0.64, noise=48)
    sockets = material("Withered / recessed cavities", (0.006, 0.011, 0.009), 0.95)
    robe(linen, iron, -0.034)
    shadow = sphere("Shadow behind the fragmented ossuary stone", (0.002, 0.020, 1.530), (0.181, 0.159, 0.248), sockets)
    shadow.rotation_euler.y = 0.27
    silhouettes = (
        ((-0.223, 1.61), (-0.169, 1.76), (-0.073, 1.789), (0.046, 1.740),
         (-0.041, 1.667), (-0.036, 1.608), (-0.124, 1.544), (-0.188, 1.520)),
        ((0.057, 1.726), (0.143, 1.736), (0.211, 1.660), (0.204, 1.508),
         (0.143, 1.414), (0.071, 1.507), (0.008, 1.590), (0.042, 1.648)),
        ((-0.166, 1.500), (-0.079, 1.551), (0.002, 1.511), (0.040, 1.419),
         (0.114, 1.385), (0.058, 1.286), (-0.055, 1.300), (-0.111, 1.368)),
    )
    for index, outline in enumerate(silhouettes):
        y = (-0.193, -0.143, -0.172)[index]
        front = [(x, y + abs(x) * 0.42 + 0.016 * sin(29 * z), z) for x, z in outline]
        back = [(x * 0.92, 0.081, 1.55 + (z - 1.55) * 0.97) for x, z in outline]
        relic = loft("Broken ossuary stone fragment", (front, back), bone)
        bevel = relic.modifiers.new("Eroded fracture edges", "BEVEL")
        bevel.width, bevel.segments = 0.0063, 2
    stroke("Dark seam worn into the ossuary stone", [(-0.133, -0.142, 1.741), (-0.143, -0.164, 1.680),
           (-0.092, -0.174, 1.615), (-0.125, -0.154, 1.564)], marrow, 0.0036, (0.1, 1, 0.72, 0.1))
    stroke("Interrupted soul trace between the ossuary fragments", [(0.065, -0.162, 1.722), (0.014, -0.179, 1.663),
           (-0.010, -0.177, 1.608), (-0.063, -0.156, 1.566), (-0.139, -0.149, 1.535)],
           trace, 0.006, (0.07, 0.64, 1, 0.45, 0.05))
    for side in (-1, 1):
        stroke("Scored mantle clasp", [(side * 0.28, -0.15, 0.99), (side * 0.182, -0.224, 0.91),
               (side * 0.071, -0.278, 0.89)], iron, 0.017, (0.47, 0.93, 0.3))
    arc("Fragmented headband", (0, -0.05, 1.73), 0.245, 0.032, 0.125, 3.4, 6.13, iron, 0.019)
    for i, (x, y, high) in enumerate(((-0.215, -0.03, 1.95), (-0.145, -0.127, 1.98), (-0.057, -0.17, 1.86),
                                       (0.058, -0.168, 1.97), (0.156, -0.103, 1.90), (0.22, -0.016, 2.01))):
        stroke("Mismatched corrosion-eaten crown remnant", [(x, y, 1.715), (x * 1.12, y + 0.012, high - 0.09),
               (x * 1.08 + 0.012 * sin(i), y + 0.024, high)], iron, 0.018, (1.05, 0.57, 0.07))
    for side, shift in ((-1, 0.04), (1, -0.05)):
        for i in range(3):
            stroke("Loose soul wisp", [(side * 0.45, 0.06, 0.78 + i * 0.031), (side * (0.35 + i * 0.042), 0.015, 1.02),
                   (side * (0.41 + i * 0.017), -0.015, 1.27 + shift), (side * (0.31 + i * 0.038), 0.022, 1.48 + i * 0.040)],
                   glow if i == 0 else trace, 0.0098, (0.025, 0.76, 1, 0.02))
    dust(trace, 422, 55)


def crimson_form(glow, trace):
    cloth = material("Crimson / weathered near-black broadcloth", (0.049, 0.021, 0.028), 0.80, noise=31)
    metal = material("Crimson / dark hammered copper", (0.187, 0.084, 0.057), 0.39, 0.70, noise=38)
    ivory = material("Crimson / oxidized edge", (0.217, 0.119, 0.063), 0.48, 0.68, noise=32)
    shadow = material("Crimson / inner absence", (0.015, 0.006, 0.011), 0.69)
    liquid = material("Crimson / suspended dark red liquid", (0.33, 0.012, 0.025), 0.28, 0.19, noise=34)
    robe(cloth, metal, 0.036)
    sphere("Suspended mask support", (0.006, -0.024, 1.51), (0.177, 0.129, 0.270), shadow)
    for side in (-1, 1):
        design = [(side * 0.018, 1.783), (side * 0.129, 1.72), (side * 0.210, 1.590),
                  (side * 0.181, 1.432), (side * 0.072, 1.277), (side * 0.035, 1.350),
                  (side * 0.021, 1.534)]
        front = [(x, -0.205 + abs(x) * 0.42, z) for x, z in design]
        back = [(x * 0.96, -0.064 + abs(x) * 0.18, z) for x, z in design]
        loft("Split hammered faceplate", [front, back], metal)
        stroke("Offset worn edge seam", [(side * 0.032, -0.203, 1.757), (side * 0.138, -0.152, 1.686),
               (side * 0.187, -0.129, 1.579), (side * 0.157, -0.148, 1.434), (side * 0.073, -0.187, 1.301)],
               ivory, 0.0068, (0.12, 1, 0.86, 0.8, 0.1))
        stroke("Suspended liquid channel", [(side * 0.208, -0.06, 1.82), (side * 0.298, 0.003, 1.71),
               (side * 0.313, -0.052, 1.46), (side * 0.232, -0.164, 1.183), (side * 0.375, -0.16, 1.024),
               (side * 0.447, -0.111, 1.06)], liquid, 0.023, (0.10, 0.75, 1.12, 0.85, 0.45, 0.03))
        stroke("Faint soul filament", [(side * 0.208, -0.074, 1.78), (side * 0.296, -0.022, 1.669),
               (side * 0.301, -0.078, 1.463), (side * 0.235, -0.178, 1.193)],
               trace, 0.0051, (0.1, 0.67, 0.52, 0.02))
    sphere("Suspended liquid lens", (0.0, -0.248, 0.977), (0.072, 0.034, 0.098), liquid)
    arc("Fine edge of liquid lens", (0.0, -0.279, 0.98), 0.069, 0.091, 0.008, 0.34, 2.92, glow, 0.0046)
    arc("Broken crimson gravity orbit", (0.014, 0.104, 1.54), 0.429, 0.377, 0.104, 0.10, 2.95, trace, 0.0055)
    rng = Random(247)
    for _ in range(20):
        a = rng.uniform(-0.95, 3.85)
        r = rng.uniform(0.005, 0.021)
        orb = sphere("Gravitating droplets", (cos(a) * rng.uniform(0.35, 0.49), rng.uniform(-0.19, 0.16),
                     1.48 + 0.41 * sin(a)), (r, r * 0.61, r * 1.4), liquid)
        orb.rotation_euler.y = a
    dust(glow, 276, 49)


def light(name, loc, target, energy, size, color):
    bpy.ops.object.light_add(type="AREA", location=loc)
    obj = bpy.context.object
    obj.name = name
    obj.data.energy, obj.data.size, obj.data.color = energy, size, color
    obj.rotation_euler = (Vector(target) - obj.location).to_track_quat("-Z", "Y").to_euler()


def setup_scene(key, title, tone, rim, form):
    scene = bpy.data.scenes.new(title)
    bpy.context.window.scene = scene
    scene["creative_status"] = "Provisional abstract Campaign Setup portrait. No canonical anatomy, costume or iconography."
    world = bpy.data.worlds.new(f"{title} / subdued ambient")
    world.color = (0.035, 0.033, 0.046)
    scene.world = world
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 22
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = SIZE
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGB"
    scene.render.filepath = str(ROOT / f"T_EntityPreview_{key}.png")
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"

    background = material(f"{title} / aged stone backing", tuple(value * 0.075 for value in tone), 0.86, noise=5)
    wall = mesh("Backdrop catching a falloff of coloured light", [(-4, 1.18, -1), (4, 1.18, -1), (4, 1.18, 4), (-4, 1.18, 4)],
                [(0, 1, 2, 3)], background)
    wall.visible_shadow = False
    glow = material(f"{title} / warmest spectral highlights", tuple(0.11 + 0.54 * value for value in rim), 0.42, glow=1.9)
    trace = material(f"{title} / subdued spectral traces", tuple(value * 0.37 for value in rim), 0.53, glow=0.82)
    form(glow, trace)

    target = (0, 0, 1.18)
    camera_view = {"UnboundVoid": (-0.23, -4.2, 1.46), "WitheredKing": (0.29, -4.2, 1.46),
                   "CrimsonSovereign": (-0.27, -4.2, 1.46)}[key]
    bpy.ops.object.camera_add(location=camera_view)
    camera = bpy.context.object
    camera.rotation_euler = (Vector(target) - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 2.16
    scene.camera = camera
    light("Soft key", (-1.47, -2.09, 2.69), (0, 0, 1.30), 155, 1.31, (0.93, 0.91, 0.93))
    light("Coloured rim", (1.06, 0.67, 1.93), (0, 0, 1.31), 142, 0.89, rim)
    light("Cool secondary edge", (-1.28, 0.55, 1.51), (0, 0, 1.21), 64, 0.76, (0.53, 0.59, 0.82))
    light("Low bounce", (0.34, -1.24, 0.62), (0, 0, 1.15), 21, 1.32, (0.76, 0.70, 0.64))
    light("Wall wash", (0.0, 0.26, 1.57), (0.0, 1.18, 1.44), 14, 1.34, rim)
    return scene


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    initial = bpy.context.scene
    scenes = [setup_scene(*data, form) for data, form in zip(SCENES, (void_form, withered_form, crimson_form))]
    bpy.context.window.scene = scenes[0]
    bpy.data.scenes.remove(initial)
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    render = "--scene-only" not in sys.argv
    if render:
        for scene in scenes:
            bpy.context.window.scene = scene
            bpy.ops.render.render(write_still=True)

    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    assert set(scene.name for scene in bpy.data.scenes) == {title for _, title, _, _ in SCENES}
    for key, title, _, _ in SCENES:
        scene = bpy.data.scenes[title]
        assert scene.camera is not None and len(scene.objects) > 14
        if render:
            result = bpy.data.images.load(str(ROOT / f"T_EntityPreview_{key}.png"))
            assert tuple(result.size) == SIZE
            print(f"VERIFIED {Path(result.filepath).name}: {SIZE[0]} × {SIZE[1]} px, {len(scene.objects)} editable scene objects")


if __name__ == "__main__":
    main()
