"""Author an original, provisional Everlight storyboard in Blender.

Run Blender in background mode with --python-exit-code 1 --python this file.
The editable scene uses frames 1, 2 and 3 for the three same-camera stills.
Architecture and lighting are storyboard stand-ins. The protected cause,
actors, first Accursed, and nature of the black sun are not depicted.
"""

import math
from pathlib import Path
import random
import struct

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
SIZE = (1280, 720)
SEED = 39027
CAMERA_POSITION = (-29.0, -145.0, 44.0)
CAMERA_TARGET = (1.0, 56.0, 16.0)


def shade(name, color, roughness=0.82, texture=0.0, metal=0.0):
    material = bpy.data.materials.new(name)
    material.diffuse_color = (*color, 1.0)
    if material.node_tree is None:
        material.use_nodes = True
    tree = material.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1.0)
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metal
    if texture:
        coordinate = tree.nodes.new("ShaderNodeTexCoord")
        noise = tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = texture
        noise.inputs["Detail"].default_value = 3.0
        tint = tree.nodes.new("ShaderNodeValToRGB")
        tint.color_ramp.elements[0].color = (*(channel * 0.56 for channel in color), 1.0)
        tint.color_ramp.elements[1].color = (*(channel * 1.44 for channel in color), 1.0)
        bump = tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.27
        bump.inputs["Distance"].default_value = 0.14 if roughness > 0.5 else 0.075
        tree.links.new(coordinate.outputs["Object"], noise.inputs["Vector"])
        tree.links.new(noise.outputs["Fac"], tint.inputs["Fac"])
        tree.links.new(tint.outputs["Color"], shader.inputs["Base Color"])
        tree.links.new(noise.outputs["Fac"], bump.inputs["Height"])
        tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return material


def fade_emission(material, color, strengths):
    shader = material.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Emission Color"].default_value = (*color, 1.0)
    animate_socket(shader.inputs["Emission Strength"], strengths)


def animate_socket(socket, values):
    for frame, value in enumerate(values, start=1):
        socket.default_value = value
        socket.keyframe_insert(data_path="default_value", frame=frame)


def visibility(obj, visible):
    for frame, enabled in enumerate(visible, start=1):
        obj.hide_render = not enabled
        obj.keyframe_insert(data_path="hide_render", frame=frame)


class Geometry:
    """Small reusable mesh recipes grouped into editable city districts."""

    def __init__(self, name, materials):
        self.name = name
        self.materials = materials
        self.vertices = []
        self.faces = []
        self.indices = []

    def append(self, vertices, faces, material):
        offset = len(self.vertices)
        self.vertices.extend(vertices)
        self.faces.extend(tuple(offset + index for index in face) for face in faces)
        self.indices.extend([material] * len(faces))

    def box(self, x, y, z, width, depth, height, material, yaw=0):
        cx, sy = math.cos(yaw), math.sin(yaw)
        vertices = []
        for h in (z, z + height):
            for u, v in ((-width / 2, -depth / 2), (width / 2, -depth / 2), (width / 2, depth / 2), (-width / 2, depth / 2)):
                vertices.append((x + u * cx - v * sy, y + u * sy + v * cx, h))
        self.append(vertices, [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4),
                               (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], material)

    def prism(self, outline, depths, material):
        """Extrude a near-facing X/Z contour along Y."""
        vertices = [(x, y, z) for y in depths for x, z in outline]
        count = len(outline)
        faces = [tuple(reversed(range(count))), tuple(range(count, count * 2))]
        faces.extend((index, (index + 1) % count, (index + 1) % count + count, index + count)
                     for index in range(count))
        self.append(vertices, faces, material)

    def loft(self, x, y, profile, material, sides=8, flatten=1.0):
        vertices = [
            (x + width * math.cos((index + 0.5) * math.tau / sides),
             y + width * flatten * math.sin((index + 0.5) * math.tau / sides), z)
            for z, width in profile for index in range(sides)
        ]
        faces = [tuple(reversed(range(sides))), tuple(range(len(vertices) - sides, len(vertices)))]
        for lower_ring in range(len(profile) - 1):
            for index in range(sides):
                nxt = (index + 1) % sides
                lo = lower_ring * sides
                hi = lo + sides
                faces.append((lo + index, lo + nxt, hi + nxt, hi + index))
        self.append(vertices, faces, material)

    def window(self, x, y, bottom, width, height, material, trim=True):
        outline = [(x - width / 2, bottom), (x + width / 2, bottom),
                   (x + width / 2, bottom + height * 0.62), (x + width * 0.31, bottom + height * 0.81),
                   (x, bottom + height), (x - width * 0.31, bottom + height * 0.81),
                   (x - width / 2, bottom + height * 0.62)]
        if trim:
            outer = [(x + (px - x) * 1.29, bottom + (z - bottom) * 1.12 - 0.09) for px, z in outline]
            self.prism(outer, (y - 0.15, y + 0.09), 2)
        self.prism(outline, (y - 0.168, y - 0.128), material)

    def finish(self, collection):
        mesh = bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.vertices, [], self.faces)
        mesh.update()
        for material in self.materials:
            mesh.materials.append(material)
        mesh.polygons.foreach_set("material_index", self.indices)
        obj = bpy.data.objects.new(self.name, mesh)
        collection.objects.link(obj)
        return obj


def new_collection(name):
    result = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(result)
    return result


def roofs(city, x, y, height, width, depth, peak, color):
    width *= 1.12
    depth *= 1.095
    vertices = [(x - width / 2, y - depth / 2, height), (x + width / 2, y - depth / 2, height),
                (x - width / 2, y + depth / 2, height), (x + width / 2, y + depth / 2, height),
                (x, y - depth / 2, height + peak), (x, y + depth / 2, height + peak)]
    city.append(vertices, [(0, 4, 5, 2), (4, 1, 3, 5), (0, 1, 4), (3, 2, 5), (2, 3, 1, 0)], color)
    city.box(x, y, height + peak - 0.065, 0.115, depth, 0.145, 2)


def standing_house(city, plan, windows):
    x, y, width, depth, height, peak, wall, roof, burnt = plan
    city.box(x, y, 0.72, width, depth, height - 0.72, wall)
    y_front = y - depth / 2
    gable = [(x - width / 2, height - 0.06), (x + width / 2, height - 0.06), (x, height + peak - 0.16)]
    city.prism(gable, (y_front + 0.075, y + depth / 2 - 0.075), wall)
    roofs(city, x, y, height, width, depth, peak, roof)
    city.box(x + width * 0.22, y + depth * 0.17, height + 0.47, 0.75, 0.83, peak * 0.91 + 0.55, wall)
    city.box(x + width * 0.22, y + depth * 0.17, height + peak * 0.91 + 0.94, 0.91, 0.94, 0.17, 2)
    floors = max(2, min(4, int((height - 1.7) / 2.5)))
    count = 2 if width >= 6.6 else 1
    for level in range(floors):
        z = 1.05 + level * 2.38
        for column in range(count):
            xx = x + (column - (count - 1) / 2) * width * 0.39
            color = 6 if windows and (column + level + int(x - 2 * y)) % 6 == 0 else 5
            city.window(xx, y_front, z, 0.68, 1.4, color, trim=depth >= 6)
    city.window(x, y_front, height + 0.45, 0.61, min(1.53, peak * 0.55), 5, trim=False)


def ruined_house(city, plan, rng):
    x, y, width, depth, height, peak, wall, roof, burnt = plan
    left = x - width / 2
    near = y - depth / 2
    height = height * burnt
    city.box(x, y, 0.72, width, depth, 0.32, wall)
    for index in range(5):
        segment = width / 5
        xx = left + segment * (index + 0.5)
        broken_top = height + rng.uniform(-0.85, 1.45)
        city.box(xx, near + 0.15, 0.95, segment - 0.06, 0.45, broken_top - 0.95, wall if index % 3 else 8)
        if index % 2 and broken_top > 3.1:
            city.window(xx, near - 0.08, 1.65, 0.61, 1.24, 5, trim=False)
        if index % 3 != 0:
            city.box(xx, y + depth / 2 - 0.28, 0.95, segment - 0.12, 0.53, height * 0.82, wall)
    for side in (-1, 1):
        city.box(x + side * (width / 2 - 0.25), y, 0.95, 0.53, depth * rng.uniform(0.63, 0.87),
                 height * rng.uniform(0.74, 1.12), wall)
    # Irregular masonry at the footprint. The image reveals damage without staging how it happened.
    for _ in range(7):
        city.box(x + rng.uniform(-width * 0.58, width * 0.58), y + rng.uniform(-depth * 0.65, depth * 0.57),
                 0.98, rng.uniform(0.55, 1.21), rng.uniform(0.32, 0.82), rng.uniform(0.18, 0.63),
                 8 if rng.random() < 0.65 else wall, rng.uniform(0.22, 3.1))


def spire(city, x, y, z, radius, height, style=3):
    city.loft(x, y, [(z, radius), (z + 0.6, radius * 1.11), (z + 1.1, radius),
                     (z + height * 0.27, radius * 0.71),
                     (z + height * 0.63, radius * 0.25), (z + height * 0.92, radius * 0.065),
                     (z + height, 0.035)], style)
    city.loft(x, y, [(z + height * 0.90, 0.12), (z + height + 0.6, 0.034)], 2, sides=5)


def tower(city, x, y, width, height, peak):
    d = width * 0.82
    city.box(x, y, 0.72, width, d, height - 0.72, 1)
    for upper in [height * 0.42, height * 0.76, height - 1.0]:
        city.box(x, y, upper, width * 1.035, d * 1.042, 0.42, 2)
    for dx in (-0.26, 0.26):
        city.window(x + width * dx, y - d / 2, height * 0.77, width * 0.16, height * 0.145, 5)
    for dx in (-0.48, 0.48):
        for dy in (-0.46, 0.46):
            xx, yy = x + width * dx, y + d * dy
            city.box(xx, yy, height - 2.8, width * 0.15, d * 0.15, 2.82, 2)
            spire(city, xx, yy, height, width * 0.107, 2.6)
    spire(city, x, y, height, width * 0.49, peak)


def cathedral(city):
    x, y = -27.0, 56.0
    city.box(x, y + 5.3, 0.72, 23.6, 32.8, 2.65, 2)
    city.box(x, y + 6.6, 3.1, 17.5, 29.1, 14.4, 1)
    roofs(city, x, y + 6.7, 17.5, 17.8, 29.8, 8.32, 3)
    city.box(x, y - 7.5, 1, 8.2, 6, 17.2, 1)
    city.prism([(x - 4.1, 18.2), (x + 4.1, 18.2), (x, 24.25)], (y - 10.57, y - 10.25), 1)
    city.window(x, y - 10.61, 3.1, 3.3, 7.45, 5)
    city.window(x, y - 10.61, 12.9, 2.0, 4.02, 5)
    tower(city, x - 8.74, y - 6.42, 5.75, 25.85, 15.5)
    tower(city, x + 8.74, y - 6.42, 5.75, 25.85, 15.5)
    for sign in (-1, 1):
        for k in range(4):
            xx, yy = x + sign * 10.25, y + 0.8 + k * 5.05
            city.box(xx, yy, 3.0, 1.45, 2.15, 14.25, 2)
            spire(city, xx, yy, 17.22, 0.89, 3.5)
    tower(city, x + 0.42, y + 11.9, 5.6, 25.0, 10.1)


def bridge(asset):
    for segment in range(5):
        center = -16.5 + 7.1 * segment
        # Masonry rises along an arch; separate roadway leaves water visible below.
        for stone in range(11):
            a = math.pi * stone / 11
            b = math.pi * (stone + 1) / 11
            quad = [(center + 3.04 * math.cos(a), 1.24 + 2.8 * math.sin(a)),
                    (center + 3.65 * math.cos(a), 1.24 + 3.49 * math.sin(a)),
                    (center + 3.65 * math.cos(b), 1.24 + 3.49 * math.sin(b)),
                    (center + 3.04 * math.cos(b), 1.24 + 2.8 * math.sin(b))]
            vertices = [(x, y, z) for x in (-7.55, -1.65) for y, z in quad]
            asset.append(vertices, [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4),
                                    (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], 2)
        asset.box(-4.6, center, 4.27, 6.2, 7.15, 0.83, 0)
        asset.box(-4.6, center - 3.48, 0, 5.9, 1.13, 2.01, 1)
        for x in (-7.53, -1.65):
            asset.box(x, center, 5.07, 0.23, 7.13, 0.53, 2)
            asset.box(x, center - 2.88, 5.07, 0.35, 0.46, 0.86, 2)
    for yy in (-22.1, 17.0):
        for xx in (-8.18, -0.95):
            asset.box(xx, yy, 0.7, 2.83, 3.66, 7.3, 1)
            spire(asset, xx, yy, 8.0, 1.66, 5.3, 4)


def ground(land, water, rng):
    # The southern reach crosses the foreground. The northern channel joins it on the right.
    land.box(0, -83.5, -0.56, 250, 129.5, 1.26, 0)
    land.box(-62, 65.5, -0.56, 122, 110, 1.26, 0)
    land.box(99, 65.5, -0.56, 124, 110, 1.26, 0)
    land.box(0, 166.2, -0.56, 380.0, 94.0, 1.44, 0)
    water.box(0, -7.0, 0.18, 250, 38, 0.23, 7)
    water.box(18.0, 61.15, 0.18, 38.4, 103, 0.225, 7)
    land.box(-59, -19.8, 0.11, 106, 2.65, 2.14, 1)
    land.box(56, -19.8, 0.13, 113, 2.65, 2.1, 1)
    land.box(-59, 9.87, 0.11, 109, 2.3, 2.18, 1)
    land.box(85, 9.87, 0.11, 99, 2.3, 2.18, 1)
    for index in range(37):
        x = -208 + index * 12.4
        y = 155 + rng.uniform(-1, 119)
        elevation = rng.uniform(13.5, 43.0) + max(0, x - 75) * 0.07
        wind = rng.uniform(-15, 13)
        land.append([(x - 28, y - 23, 0), (x + 26, y - 18, 0), (x + 35, y + 29, 0),
                     (x - 23, y + 37, 0), (x + wind, y + 8, elevation),
                     (x + wind * 0.48 - 14, y + 13, elevation * 0.71)],
                    [(0, 1, 4), (0, 4, 5), (3, 0, 5), (3, 5, 4), (1, 2, 4), (2, 3, 4)],
                    9 if index % 5 else 0)


def make_city(materials):
    rng = random.Random(SEED)
    terrain = new_collection("River confluence and ridgelines")
    city_collection = new_collection("Everlight modular architecture")
    landmarks = Geometry("Cathedral, bell towers and bridges", materials)
    terrain_mesh = Geometry("River walls and distant ridges", materials)
    water = Geometry("Interconnected waters", materials)
    ground(terrain_mesh, water, rng)
    terrain_mesh.finish(terrain)
    water.finish(terrain)
    cathedral(landmarks)
    bridge(landmarks)
    tower(landmarks, 53.5, 45.5, 6.0, 24.3, 12.0)
    tower(landmarks, 78.6, 87.0, 6.3, 19.9, 12.6)
    tower(landmarks, -64.4, 89.3, 6.1, 29.4, 7.1)
    tower(landmarks, -57.1, -46.6, 5.4, 21.5, 9.4)
    tower(landmarks, 48.7, -54.8, 5.25, 15.9, 9.0)
    landmarks.finish(city_collection)

    fixed = Geometry("Standing districts", materials)
    night = Geometry("Districts before sunrise", materials)
    restored = Geometry("Same districts after dawn", materials)

    for region in ("near", "west", "east"):
        row_ids = range(5) if region == "near" else range(7)
        for row in row_ids:
            y = (-78.2 + row * 11.6) if region == "near" else (21.5 + row * 13.0)
            if region == "near":
                xs = range(-75, 80, 11)
            elif region == "west":
                xs = range(-100, -5, 10)
            else:
                xs = range(42, 120, 10)
            for col in xs:
                x = col + rng.uniform(-1.6, 1.6)
                yy = y + rng.uniform(-1.2, 1.2)
                if region == "near" and (-13 < x < 7):
                    continue
                if region == "west" and -42 < x < -12 and 42 < yy < 82:
                    continue
                if region == "east" and ((abs(x - 53.5) < 5.9 and abs(yy - 45.5) < 7)
                                        or (abs(x - 78.6) < 5.7 and abs(yy - 87) < 6)):
                    continue
                if region == "near" and ((abs(x + 57.1) < 5.6 and abs(yy + 46.6) < 6.8)
                                        or (abs(x - 48.7) < 5.4 and abs(yy + 54.8) < 5.9)):
                    continue
                width, depth = (rng.uniform(5.5, 9.3), rng.uniform(5.5, 9.7))
                height, peak = (rng.uniform(6.2, 14.0), rng.uniform(2.1, 5.8))
                plan = (x, yy, width, depth, height, peak, rng.choice((0, 1, 1, 2)),
                        rng.choice((3, 3, 4)), rng.uniform(0.4, 0.69))
                damage = rng.random() < (0.47 if region == "near" else 0.31)
                if damage:
                    standing_house(night, plan, True)
                    ruined_house(restored, plan, rng)
                else:
                    standing_house(fixed, plan, True)
    fixed.finish(city_collection)
    visibility(night.finish(city_collection), (True, False, False))
    visibility(restored.finish(city_collection), (False, True, True))

    foreground = Geometry("Foreground parapet", materials)
    for index in range(5):
        x = -52.0 + index * 2.5
        foreground.box(x, -120.2, 29.52, 2.48, 1.44, 1.46 if index % 2 == 0 else 0.98, 2)
    foreground.box(-47.5, -120.02, 27.2, 13.75, 2.18, 2.38, 0)
    foreground.finish(city_collection)


def smoke_scene():
    atmosphere = new_collection("Unresolved distant disturbances")
    # Modest distant smoke columns record the disturbance without showing its origin.
    smoke = bpy.data.materials.new("Distant ash")
    if smoke.node_tree is None:
        smoke.use_nodes = True
    tree = smoke.node_tree
    nodes = tree.nodes
    links = tree.links
    nodes.clear()
    end = nodes.new("ShaderNodeOutputMaterial")
    volume = nodes.new("ShaderNodeVolumePrincipled")
    volume.inputs["Color"].default_value = (0.30, 0.29, 0.31, 1)
    volume.inputs["Anisotropy"].default_value = 0.24
    coords = nodes.new("ShaderNodeTexCoord")
    noise = nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = 3.85
    noise.inputs["Detail"].default_value = 3.1
    edge = nodes.new("ShaderNodeVectorMath")
    edge.operation = "DISTANCE"
    edge.inputs[1].default_value = (0.5, 0.5, 0.5)
    feather = nodes.new("ShaderNodeMapRange")
    feather.inputs["From Min"].default_value = 0.12
    feather.inputs["From Max"].default_value = 0.51
    feather.inputs["To Min"].default_value = 1.0
    feather.inputs["To Max"].default_value = 0.0
    density = nodes.new("ShaderNodeMath")
    density.operation = "MULTIPLY"
    amount = nodes.new("ShaderNodeMath")
    amount.operation = "MULTIPLY"
    animate_socket(amount.inputs[1], (0.14, 0.115, 0.075))
    links.new(coords.outputs["Generated"], edge.inputs[0])
    links.new(edge.outputs["Value"], feather.inputs["Value"])
    links.new(coords.outputs["Generated"], noise.inputs["Vector"])
    links.new(noise.outputs["Fac"], density.inputs[0])
    links.new(feather.outputs["Result"], density.inputs[1])
    links.new(density.outputs[0], amount.inputs[0])
    links.new(amount.outputs[0], volume.inputs["Density"])
    links.new(volume.outputs["Volume"], end.inputs["Volume"])

    ember = shade("Isolated distant glow", (0.24, 0.052, 0.009))
    fade_emission(ember, (1.0, 0.20, 0.04), (3.2, 0.40, 0.05))
    rng = random.Random(SEED + 42)
    for index, (x, y, z, width, high) in enumerate([
        (-53, 17, 23.0, 6.35, 13.2), (60, 33, 21.6, 5.4, 10.2),
        (2, -55, 15.0, 5.0, 9.0), (-52, -47, 13.4, 6.8, 9.9),
        (74, 60, 32.0, 9.2, 19), (-3, 80, 21.1, 6.2, 15.3),
    ]):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=16, ring_count=9, location=(x, y, z))
        plume = bpy.context.object
        plume.name = f"Distant obscured disturbance {index + 1}"
        plume.scale = (width, width * 0.84, high)
        plume.rotation_euler = (0.1, 0.28, 0)
        plume.data.materials.append(smoke)
        for old in list(plume.users_collection):
            old.objects.unlink(plume)
        atmosphere.objects.link(plume)
        for _ in range(4):
            point = (x + rng.uniform(-2.3, 2.3), y - rng.uniform(0.9, 2.8), z - high * rng.uniform(0.57, 0.73))
            bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=rng.uniform(0.14, 0.34), location=point)
            glow = bpy.context.object
            glow.name = "Distant ember"
            glow.scale = (1.0, 0.7, 0.6)
            glow.data.materials.append(ember)
            for old in list(glow.users_collection):
                old.objects.unlink(glow)
            atmosphere.objects.link(glow)


def sky(camera):
    world = bpy.data.worlds.new("Everlight sky across three beats")
    world.use_nodes = True
    world.mist_settings.start = 34.0
    world.mist_settings.depth = 242.0
    world.mist_settings.falloff = "LINEAR"
    bpy.context.scene.world = world
    nodes = world.node_tree.nodes
    links = world.node_tree.links
    nodes.clear()
    coord = nodes.new("ShaderNodeTexCoord")
    separate = nodes.new("ShaderNodeSeparateXYZ")
    links.new(coord.outputs["Normal"], separate.inputs[0])
    gradient = nodes.new("ShaderNodeMath")
    gradient.operation = "MULTIPLY_ADD"
    gradient.inputs[1].default_value = -2.45
    gradient.inputs[2].default_value = 0.22
    links.new(separate.outputs["Z"], gradient.inputs[0])
    base = nodes.new("ShaderNodeMixRGB")
    links.new(gradient.outputs[0], base.inputs[0])
    animate_socket(base.inputs[1], ((0.036, 0.073, 0.103, 1), (0.84, 0.322, 0.096, 1), (0.72, 0.80, 0.87, 1)))
    animate_socket(base.inputs[2], ((0.006, 0.013, 0.025, 1), (0.19, 0.151, 0.18, 1), (0.24, 0.46, 0.71, 1)))

    # This is a silhouette in the authored sky only. It asserts nothing about the sun's nature.
    forward = camera.rotation_euler.to_matrix() @ Vector((0, 0, -1))
    right = camera.rotation_euler.to_matrix() @ Vector((1, 0, 0))
    up = camera.rotation_euler.to_matrix() @ Vector((0, 1, 0))
    target_directions = [forward + right * 0.225 + up * 0.151, forward + right * 0.249 + up * 0.195]
    direction = nodes.new("ShaderNodeVectorMath")
    direction.operation = "DOT_PRODUCT"
    links.new(coord.outputs["Normal"], direction.inputs[0])
    animate_socket(direction.inputs[1], tuple(tuple(-target_directions[i].normalized()) for i in (0, 0, 1)))

    def mask(angle):
        current = nodes.new("ShaderNodeMath")
        current.operation = "GREATER_THAN"
        current.inputs[1].default_value = math.cos(angle)
        links.new(direction.outputs["Value"], current.inputs[0])
        enabled = nodes.new("ShaderNodeMath")
        enabled.operation = "MULTIPLY"
        links.new(current.outputs[0], enabled.inputs[0])
        animate_socket(enabled.inputs[1], (0.0, 1.0, 1.0))
        return enabled

    corona = nodes.new("ShaderNodeMixRGB")
    links.new(mask(0.037).outputs[0], corona.inputs[0])
    links.new(base.outputs["Color"], corona.inputs[1])
    animate_socket(corona.inputs[2], ((0.0, 0.0, 0.0, 1), (4.85, 1.89, 0.34, 1), (4.3, 3.58, 2.75, 1)))
    core = nodes.new("ShaderNodeMixRGB")
    links.new(mask(0.0325).outputs[0], core.inputs[0])
    links.new(corona.outputs["Color"], core.inputs[1])
    animate_socket(core.inputs[2], ((0.0, 0.0, 0.0, 1), (0.0009, 0.0008, 0.001, 1), (9.3, 7.25, 4.8, 1)))
    background = nodes.new("ShaderNodeBackground")
    animate_socket(background.inputs["Strength"], (0.57, 0.63, 0.59))
    links.new(core.outputs["Color"], background.inputs["Color"])
    end = nodes.new("ShaderNodeOutputWorld")
    links.new(background.outputs[0], end.inputs[0])


def lighting():
    def lamp(name, positions, intensity, colors):
        bpy.ops.object.light_add(type="SUN", location=positions[0])
        obj = bpy.context.object
        obj.name = name
        obj.data.angle = math.radians(10.5)
        for frame, position in enumerate(positions, start=1):
            obj.location = position
            obj.rotation_euler = (-obj.location).to_track_quat("-Z", "Y").to_euler()
            obj.keyframe_insert(data_path="rotation_euler", frame=frame)
            obj.data.energy = intensity[frame - 1]
            obj.data.color = colors[frame - 1]
            obj.data.keyframe_insert(data_path="energy", frame=frame)
            obj.data.keyframe_insert(data_path="color", frame=frame)

    lamp("Changing daylight", [(20, 38, 44), (23, 68, 11), (30, 51, 48)], (0.72, 1.45, 3.09),
         [(0.27, 0.52, 1.0), (1.0, 0.53, 0.26), (1.0, 0.85, 0.63)])
    lamp("Foreground ambient bounce", [(-18, -39, 31)] * 3, (0.13, 0.36, 0.51),
         [(0.29, 0.45, 0.74), (0.68, 0.74, 1.0), (0.71, 0.79, 1.0)])


def atmosphere_compositor(scene):
    scene.view_layers[0].use_pass_mist = True
    tree = bpy.data.node_groups.new("Editable aerial perspective", "CompositorNodeTree")
    scene.compositing_node_group = tree
    tree.interface.new_socket(name="Image", in_out="OUTPUT", socket_type="NodeSocketColor")
    frame = tree.nodes.new("CompositorNodeRLayers")
    strength = tree.nodes.new("ShaderNodeMath")
    strength.operation = "MULTIPLY"
    tree.links.new(frame.outputs["Mist"], strength.inputs[0])
    animate_socket(strength.inputs[1], (0.44, 0.49, 0.42))
    fog = tree.nodes.new("ShaderNodeMix")
    fog.data_type = "RGBA"
    tree.links.new(strength.outputs[0], fog.inputs[0])
    tree.links.new(frame.outputs["Image"], fog.inputs[6])
    animate_socket(fog.inputs[7], ((0.024, 0.065, 0.093, 1), (0.287, 0.126, 0.079, 1),
                                   (0.57, 0.632, 0.668, 1)))
    output = tree.nodes.new("NodeGroupOutput")
    tree.links.new(fog.outputs[2], output.inputs["Image"])


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    stone = shade("Grey quarried stone", (0.225, 0.220, 0.211), texture=2.0)
    tower_stone = shade("Carved pale limestone", (0.324, 0.299, 0.257), texture=2.6)
    trim = shade("Cool stone molding", (0.173, 0.190, 0.194), texture=2.9)
    slate = shade("Darkening slate roofs", (0.071, 0.089, 0.111), texture=3.7)
    timber = shade("Weathered tile roofs", (0.173, 0.105, 0.068), texture=3.35)
    opening = shade("Unlit windows", (0.025, 0.027, 0.033))
    candle = shade("Sparse distant interior lighting", (0.165, 0.082, 0.022))
    fade_emission(candle, (1.0, 0.42, 0.12), (2.37, 0.12, 0.02))
    river = shade("Slate water", (0.032, 0.065, 0.084), roughness=0.29, texture=1.23, metal=0.34)
    rubble = shade("Exposed charcoal masonry", (0.104, 0.105, 0.096), texture=3.4)
    hills = shade("Distant wooded ridges", (0.12, 0.147, 0.143), texture=0.12)
    make_city([stone, tower_stone, trim, slate, timber, opening, candle, river, rubble, hills])
    smoke_scene()

    bpy.ops.object.camera_add(location=CAMERA_POSITION)
    camera = bpy.context.object
    camera.name = "Locked Everlight viewpoint"
    camera.rotation_euler = (Vector(CAMERA_TARGET) - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.lens = 36
    camera.data.clip_end = 1500.0
    scene.camera = camera
    sky(camera)
    lighting()
    atmosphere_compositor(scene)

    scene["design_scope"] = "Provisional continuity storyboard. Geometry, landmarks, and framing are illustrative."
    scene["protected_history"] = "The historical cause, the missing, the origin of the Accursed and the nature of the sun are not depicted."
    scene.frame_start, scene.frame_end = 1, 3
    labels = ("Catastrophic night", "Brief black sunrise", "Returned sunlight")
    for frame, label in enumerate(labels, start=1):
        scene.timeline_markers.new(label, frame=frame)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 18
    scene.cycles.volume_step_rate = 2.6
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = SIZE
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGB"
    scene.render.image_settings.color_depth = "8"
    scene.view_settings.view_transform = "AgX"
    scene.frame_set(1)
    blend = ROOT / "BlackDawnOpening.blend"
    bpy.ops.wm.save_as_mainfile(filepath=str(blend))
    for frame, name in enumerate(("Night", "Sunrise", "Daylight"), start=1):
        scene.frame_set(frame)
        path = ROOT / f"T_BlackDawn{name}.png"
        scene.render.filepath = str(path)
        bpy.ops.render.render(write_still=True)
        with path.open("rb") as image:
            header = image.read(29)
        assert header[:8] == bytes((137, 80, 78, 71, 13, 10, 26, 10))
        assert struct.unpack(">II", header[16:24]) == SIZE and header[24:26] == bytes((8, 2))
        print(f"VERIFIED {path.name}: {SIZE[0]} x {SIZE[1]} RGB, {path.stat().st_size} bytes", flush=True)

    bpy.ops.wm.open_mainfile(filepath=str(blend))
    reopened = bpy.context.scene
    assert reopened.camera.name == "Locked Everlight viewpoint" and len(reopened.timeline_markers) == 3
    roof_layers = bpy.data.objects["Districts before sunrise"], bpy.data.objects["Same districts after dawn"]
    reopened.frame_set(1)
    assert not roof_layers[0].hide_render and roof_layers[1].hide_render
    reopened.frame_set(2)
    assert roof_layers[0].hide_render and not roof_layers[1].hide_render
    print("VERIFIED editable Everlight scene reopened with one camera and animated roof/sky beats", flush=True)


if __name__ == "__main__":
    build()
