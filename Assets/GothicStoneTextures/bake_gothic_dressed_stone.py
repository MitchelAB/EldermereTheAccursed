"""Bake an original seamless limestone ashlar material using Blender Python.

Run Blender with -b --python-exit-code 1 --python followed by this script.
Add -- --preview to render the material review under Saved/Artifacts.
The tile covers 2.4 × 2.4 m. Base color is sRGB. Roughness and normal are data.
The normal PNG uses DirectX orientation. The Blender material flips green for
preview. Import the same PNG as a normal map in Unreal without flipping green.
"""

from pathlib import Path
import struct
import sys
import zlib

import bpy
import numpy as np
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
STEM = "T_GothicDressedStone"
RESOLUTION = 1024
TILE_METRES = 2.4
ROWS = 6
COLUMNS = 4
SEED = 740213
PNG_SIGNATURE = bytes((137, 80, 78, 71, 13, 10, 26, 10))


def lerp(first, second, weight):
    return first + (second - first) * weight


def smooth(low, high, value):
    factor = np.clip((value - low) / (high - low), 0.0, 1.0)
    return factor * factor * (3.0 - 2.0 * factor)


def periodic_noise(u, v, cells_x, cells_y, layer):
    random = np.random.default_rng(SEED + layer)
    grid = random.random((cells_y, cells_x), dtype=np.float64)
    x = np.remainder(u, 1.0) * cells_x
    y = np.remainder(v, 1.0) * cells_y
    ix = np.floor(x).astype(np.int32)
    iy = np.floor(y).astype(np.int32)
    fx, fy = x - ix, y - iy
    # Zero endpoint derivatives prevent ridges across the repeated domain.
    wx = fx ** 3 * (fx * (fx * 6.0 - 15.0) + 10.0)
    wy = fy ** 3 * (fy * (fy * 6.0 - 15.0) + 10.0)
    a = lerp(grid[iy % cells_y, ix % cells_x], grid[iy % cells_y, (ix + 1) % cells_x], wx)
    b = lerp(grid[(iy + 1) % cells_y, ix % cells_x], grid[(iy + 1) % cells_y, (ix + 1) % cells_x], wx)
    return lerp(a, b, wy)


def stone_fields(u, v):
    warp_u = (periodic_noise(u, v, 13, 11, 1) - 0.5) * 0.006
    warp_v = (periodic_noise(u, v, 11, 13, 2) - 0.5) * 0.004
    fine_warp_u = (periodic_noise(u, v, 46, 38, 3) - 0.5) * 0.0018
    fine_warp_v = (periodic_noise(u, v, 42, 43, 4) - 0.5) * 0.0014
    row_coord = (v + warp_v + fine_warp_v) * ROWS
    row = np.floor(row_coord).astype(np.int32)
    local_v = row_coord - row
    row = row % ROWS
    offsets = np.array([0.11, 0.618, 0.045, 0.523, 0.165, 0.679])
    column_coord = (u + warp_u + fine_warp_u) * COLUMNS + offsets[row]
    column = np.floor(column_coord).astype(np.int32)
    local_u = column_coord - column
    column = column % COLUMNS

    # Rounded corners leave wider pockets where mortar joints meet.
    half_width = 0.5 / COLUMNS - 0.0038
    half_height = 0.5 / ROWS - 0.0034
    corner = 0.0105
    qx = np.abs(local_u - 0.5) / COLUMNS - (half_width - corner)
    qy = np.abs(local_v - 0.5) / ROWS - (half_height - corner)
    edge = corner - np.hypot(np.maximum(qx, 0.0), np.maximum(qy, 0.0)) - np.minimum(np.maximum(qx, qy), 0.0)

    coarse = periodic_noise(u, v, 12, 9, 8)
    mineral = periodic_noise(u, v, 58, 25, 9)
    splinter = periodic_noise(u, v, 51, 67, 10)
    grit = periodic_noise(u, v, 127, 131, 11)
    fine = periodic_noise(u, v, 218, 239, 12)
    mortar_grit = periodic_noise(u, v, 181, 173, 13)
    lamina = periodic_noise(u + (coarse - 0.5) * 0.026, v, 7, 71, 14)
    damp_noise = periodic_noise(u, v, 9, 5, 15)
    rng = np.random.default_rng(SEED)
    tint = rng.uniform(-0.067, 0.055, (ROWS, COLUMNS))[row, column]
    weather = rng.uniform(-0.055, 0.09, (ROWS, COLUMNS))[row, column]
    verge = 1.0 - smooth(0.004, 0.022, edge)
    stone = smooth(-0.0010, 0.0024, edge)
    bevel = smooth(-0.0009, 0.0074 + splinter * 0.0021, edge)
    fleck = smooth(0.61, 0.9, lamina * 0.7 + grit * 0.3)
    pits = smooth(0.73, 0.92, splinter * 0.62 + fine * 0.38)
    salt = smooth(0.63, 0.92, mineral * 0.65 + coarse * 0.35)
    damp = smooth(0.53, 0.84, damp_noise + weather) * (0.54 + 0.46 * verge)

    value = (tint + (coarse - 0.5) * 0.073 + (mineral - 0.5) * 0.05
             + (grit - 0.5) * 0.031 + (fine - 0.5) * 0.020
             + fleck * 0.034 + salt * 0.029 - pits * 0.072 - damp * 0.065)
    # Mineral and moisture color variation, with no baked lights or shadows.
    stone_rgb = np.stack((0.436 + value + salt * 0.024,
                          0.424 + value + damp * 0.008,
                          0.401 + value + damp * 0.016 - salt * 0.012), axis=-1)
    mortar_value = (coarse - 0.5) * 0.048 + (mortar_grit - 0.5) * 0.073
    mortar_rgb = np.stack((0.305 + mortar_value, 0.287 + mortar_value, 0.261 + mortar_value), axis=-1)
    base = lerp(mortar_rgb, stone_rgb, stone[..., None])
    stone_roughness = (0.765 + (fine - 0.5) * 0.059 + (mineral - 0.5) * 0.086
                       + pits * 0.058 - damp * 0.11 + salt * 0.019)
    roughness = lerp(0.87 + (mortar_grit - 0.5) * 0.055, stone_roughness, stone)
    relief = ((coarse - 0.5) * 0.0019 + (mineral - 0.5) * 0.00085
              + (grit - 0.5) * 0.00057 + (fine - 0.5) * 0.00019
              - pits * 0.00125 + fleck * 0.00042)
    height = 0.009 * bevel + (mortar_grit - 0.5) * 0.00040 * (1.0 - stone)
    height += (relief + tint * 0.012 - verge * splinter * 0.0013) * stone
    return np.clip(base, 0, 1), np.clip(roughness, 0, 1), height


def check_periodicity():
    positions = (np.arange(144, dtype=np.float64) + 0.43) / 144.0
    u_pair = stone_fields(np.zeros_like(positions), positions), stone_fields(np.ones_like(positions), positions)
    v_pair = stone_fields(positions, np.zeros_like(positions)), stone_fields(positions, np.ones_like(positions))
    for boundary_before, boundary_after in (u_pair, v_pair):
        for before, after in zip(boundary_before, boundary_after):
            assert np.max(np.abs(before - after)) < 1e-11, "Analytic UV tile boundary does not match"


def normal_dx(height):
    metres_per_pixel = TILE_METRES / RESOLUTION
    du = (np.roll(height, -1, axis=1) - np.roll(height, 1, axis=1)) / (2.0 * metres_per_pixel)
    dv = (np.roll(height, -1, axis=0) - np.roll(height, 1, axis=0)) / (2.0 * metres_per_pixel)
    # DirectX green is inverted relative to Blender's UV-positive tangent basis.
    normals = np.stack((-du, dv, np.ones_like(height)), axis=-1)
    normals /= np.linalg.norm(normals, axis=-1, keepdims=True)
    return 0.5 + 0.5 * normals


def png_chunk(kind, contents):
    return struct.pack(">I", len(contents)) + kind + contents + struct.pack(">I", zlib.crc32(kind + contents))


def export_png(path, pixels, srgb=False):
    """Quantize PNG bytes explicitly so data maps never receive a color transfer."""
    array = np.ascontiguousarray(np.rint(pixels[::-1] * 255.0).astype(np.uint8))
    color_type = 0 if array.ndim == 2 else 2
    header = struct.pack(">IIBBBBB", RESOLUTION, RESOLUTION, 8, color_type, 0, 0, 0)
    gamma = 45455 if srgb else 100000
    color_space = png_chunk(b"gAMA", struct.pack(">I", gamma)) + (png_chunk(b"sRGB", bytes(1)) if srgb else b"")
    rows = b"".join(bytes(1) + row.tobytes() for row in array)
    path.write_bytes(PNG_SIGNATURE + png_chunk(b"IHDR", header) + color_space
                     + png_chunk(b"IDAT", zlib.compress(rows, 9)) + png_chunk(b"IEND", b""))
    return array


def verify_png(path, srgb, color_type):
    raw = path.read_bytes()
    assert raw.startswith(PNG_SIGNATURE), f"{path.name}: invalid PNG signature"
    assert struct.unpack(">IIBBBBB", raw[16:29]) == (RESOLUTION, RESOLUTION, 8, color_type, 0, 0, 0)
    offset = len(PNG_SIGNATURE)
    payload = b""
    has_srgb = False
    gamma = None
    while offset < len(raw):
        count = struct.unpack_from(">I", raw, offset)[0]
        body = raw[offset + 4:offset + 8 + count]
        kind, contents = body[:4], body[4:]
        assert zlib.crc32(body) == struct.unpack_from(">I", raw, offset + 8 + count)[0]
        if kind == b"sRGB":
            has_srgb = True
        elif kind == b"gAMA":
            gamma = struct.unpack(">I", contents)[0]
        elif kind == b"IDAT":
            payload += contents
        offset += count + 12
    assert has_srgb == srgb and gamma == (45455 if srgb else 100000)
    channels = 3 if color_type == 2 else 1
    checked = np.frombuffer(zlib.decompress(payload), dtype=np.uint8).reshape(RESOLUTION, RESOLUTION * channels + 1)
    assert np.all(checked[:, 0] == 0)
    return checked[:, 1:].reshape(RESOLUTION, RESOLUTION, channels)


def create_material(files):
    surface = bpy.data.materials.new("M_GothicDressedStone")
    surface.diffuse_color = (0.17, 0.15, 0.128, 1.0)
    if surface.node_tree is None:
        surface.use_nodes = True
    surface["source"] = "Original WarlockStory procedural texture. No external inputs."
    surface["tile_metres"] = TILE_METRES
    surface["normals"] = "DirectX baked; Blender flips green inside its preview nodes."
    nodes = surface.node_tree.nodes
    links = surface.node_tree.links
    shader = nodes.get("Principled BSDF")
    shader.location = (750, 10)
    nodes.get("Material Output").location = (1050, 10)
    shader.inputs["Specular IOR Level"].default_value = 0.3
    coords = nodes.new("ShaderNodeTexCoord")
    coords.location = (-900, -10)
    textures = {}
    for i, (label, path, data) in enumerate(files):
        texture = nodes.new("ShaderNodeTexImage")
        texture.label = label
        texture.location = (-600, 340 - 280 * i)
        texture.extension = "REPEAT"
        texture.image = bpy.data.images.load(str(path), check_existing=False)
        texture.image.colorspace_settings.name = "Non-Color" if data else "sRGB"
        texture.image.pack()
        texture.image.filepath = f"//{path.name}"
        links.new(coords.outputs["UV"], texture.inputs["Vector"])
        textures[label] = texture
    links.new(textures["sRGB Base color"].outputs["Color"], shader.inputs["Base Color"])
    links.new(textures["Linear Roughness"].outputs["Color"], shader.inputs["Roughness"])

    separation = nodes.new("ShaderNodeSeparateColor")
    separation.location = (-300, -200)
    inverse = nodes.new("ShaderNodeMath")
    inverse.operation = "SUBTRACT"
    inverse.label = "DirectX green to Blender green"
    inverse.inputs[0].default_value = 1.0
    inverse.location = (-100, -315)
    combination = nodes.new("ShaderNodeCombineColor")
    combination.location = (60, -200)
    mapped = nodes.new("ShaderNodeNormalMap")
    mapped.location = (350, -200)
    links.new(textures["Linear Normal (DirectX)"].outputs["Color"], separation.inputs["Color"])
    links.new(separation.outputs["Green"], inverse.inputs[1])
    links.new(separation.outputs["Red"], combination.inputs["Red"])
    links.new(inverse.outputs[0], combination.inputs["Green"])
    links.new(separation.outputs["Blue"], combination.inputs["Blue"])
    links.new(combination.outputs["Color"], mapped.inputs["Color"])
    links.new(mapped.outputs["Normal"], shader.inputs["Normal"])
    return surface


def build_review_scene(material):
    mesh = bpy.data.meshes.new("Dressed stone review plane")
    mesh.from_pydata([(-2.25, 0, 0.06), (2.25, 0, 0.06), (2.25, 0, 3.37), (-2.25, 0, 3.37)],
                     [], [(0, 1, 2, 3)])
    mesh.update()
    mesh.materials.append(material)
    uv = mesh.uv_layers.new(name="UV0")
    for item, value in zip(uv.data, [(0.11, 0.18), (1.985, 0.18), (1.985, 1.559), (0.11, 1.559)]):
        item.uv = value
    board = bpy.data.objects.new("Material sample through several wraps", mesh)
    bpy.context.collection.objects.link(board)
    target = Vector((0, 0, 1.69))
    bpy.ops.object.camera_add(location=(-0.96, -6.37, 2.18))
    camera = bpy.context.object
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 5.03
    scene = bpy.context.scene
    scene.camera = camera
    for location, strength, size, tint in [
        ((-4.9, -2.37, 4.33), 1060, 2.7, (1.0, 0.88, 0.73)),
        ((1.70, -1.97, 4.63), 490, 3.35, (0.77, 0.86, 1.0)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy = strength
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = tint
        light.rotation_euler = (target - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Neutral material review backdrop")
    scene.world.color = (0.05, 0.055, 0.065)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 20
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 1280
    scene.render.resolution_y = 960
    scene.render.image_settings.file_format = "PNG"
    bpy.ops.object.select_all(action="DESELECT")
    board.select_set(True)
    bpy.context.view_layer.objects.active = board


def build():
    check_periodicity()
    axis = (np.arange(RESOLUTION, dtype=np.float64) + 0.5) / RESOLUTION
    base, rough, height = stone_fields(axis[None, :], axis[:, None])
    normal = normal_dx(height)
    files = (
        ("sRGB Base color", ROOT / f"{STEM}_BaseColor.png", False),
        ("Linear Roughness", ROOT / f"{STEM}_Roughness.png", True),
        ("Linear Normal (DirectX)", ROOT / f"{STEM}_NormalDX.png", True),
    )
    for (_, path, data), pixels in zip(files, (base, rough, normal)):
        expected = export_png(path, pixels, srgb=not data)
        decoded = verify_png(path, not data, 0 if pixels.ndim == 2 else 2)
        assert np.array_equal(expected.reshape(decoded.shape), decoded), f"{path.name}: encoded pixels changed"
        if path.stem.endswith("NormalDX"):
            lengths = np.linalg.norm(decoded.astype(np.float64) / 127.5 - 1.0, axis=-1)
            assert np.max(np.abs(lengths - 1.0)) < 0.007, "Normal length exceeds PNG quantization tolerance"
            assert np.min(decoded[:, :, 2]) > 127, "Tangent normals must face outward"
        print(f"VERIFIED {path.name}: {RESOLUTION} x {RESOLUTION}; {path.stat().st_size} bytes")
    print("VERIFIED stone, roughness and height samples across exact U and V wrap boundaries")

    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    build_review_scene(create_material(files))
    source = ROOT / "GothicDressedStone.blend"
    bpy.ops.wm.save_as_mainfile(filepath=str(source))
    if "--preview" in sys.argv:
        output = ROOT.parents[1] / "Saved" / "Artifacts" / "GothicDressedStone.png"
        output.parent.mkdir(parents=True, exist_ok=True)
        scene.render.filepath = str(output)
        bpy.ops.render.render(write_still=True)

    bpy.ops.wm.open_mainfile(filepath=str(source))
    reopened = bpy.data.materials["M_GothicDressedStone"]
    image_nodes = [node for node in reopened.node_tree.nodes if node.type == "TEX_IMAGE"]
    assert len(image_nodes) == 3
    for node in image_nodes:
        image = node.image
        assert image.packed_file and tuple(image.size) == (RESOLUTION, RESOLUTION)
        assert image.colorspace_settings.name == ("sRGB" if node.label.startswith("sRGB") else "Non-Color")
        assert node.extension == "REPEAT"
    print(f"VERIFIED editable .blend reopened with three packed maps, repeat sampling, and {TILE_METRES:.1f} m UV period")
    print(f"Roughness range {np.min(rough):.3f}–{np.max(rough):.3f}")


if __name__ == "__main__":
    build()
