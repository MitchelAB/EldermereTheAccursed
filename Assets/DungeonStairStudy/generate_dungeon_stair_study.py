"""Build the original WarlockStory dungeon stair material/geometry candidates.

Blender: -b --python-exit-code 1 --python this_file.py -- --preview
Each module snaps at 320 mm in +X and 170 mm in +Z. Render-only meshes.
"""

from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parent
WIDTH = 1.20
RISE = 0.17
GOING = 0.32
UV_METRES_PER_TILE = 2.4
NAMES = ("SM_DungeonStairTread", "SM_DungeonStairTreadBroken")


def material(name, shadow, sun, roughness, scale=0):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*tuple((a + b) / 2 for a, b in zip(shadow, sun)), 1.0)
    if mat.node_tree is None:
        mat.use_nodes = True
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    shader = nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = mat.diffuse_color
    shader.inputs["Roughness"].default_value = roughness
    if scale:
        coords = nodes.new("ShaderNodeTexCoord")
        coarse = nodes.new("ShaderNodeTexNoise")
        coarse.inputs["Scale"].default_value = scale
        coarse.inputs["Detail"].default_value = 4.0
        coarse.inputs["Roughness"].default_value = 0.72
        ramp = nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].position = 0.17
        ramp.color_ramp.elements[1].position = 0.86
        ramp.color_ramp.elements[0].color = (*shadow, 1.0)
        ramp.color_ramp.elements[1].color = (*sun, 1.0)
        rough = nodes.new("ShaderNodeMapRange")
        rough.inputs["To Min"].default_value = roughness - 0.10
        rough.inputs["To Max"].default_value = min(1.0, roughness + 0.075)
        bump = nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.31
        bump.inputs["Distance"].default_value = 0.008
        links.new(coords.outputs["Object"], coarse.inputs["Vector"])
        links.new(coarse.outputs["Fac"], ramp.inputs["Fac"])
        links.new(coarse.outputs["Fac"], bump.inputs["Height"])
        links.new(coarse.outputs["Fac"], rough.inputs["Value"])
        links.new(ramp.outputs["Color"], shader.inputs["Base Color"])
        links.new(rough.outputs["Result"], shader.inputs["Roughness"])
        links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return mat


def mesh(name, vertices, faces, surfaces, indices):
    data = bpy.data.meshes.new(f"{name} mesh")
    data.from_pydata(vertices, [], faces)
    data.update()
    for surface in surfaces:
        data.materials.append(surface)
    for face, index in zip(data.polygons, indices):
        face.material_index = index
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    return obj


def bevel(obj, width):
    bpy.context.view_layer.objects.active = obj
    modifier = obj.modifiers.new("Subtle dressed edges", "BEVEL")
    modifier.width = width
    modifier.segments = 2
    modifier.use_clamp_overlap = True
    bpy.ops.object.modifier_apply(modifier=modifier.name)


def slab(name, low, high, surfaces, chipped=False, grain_shift=0.0):
    # A front lip dressed from the same piece. The riser plane remains at X=0.
    profiles = [
        (0.0, 0.009, 0.0014, 0.006),
        (0.014, 0.0, 0.0, 0.0),
        (0.114, 0.0025, 0.0, 0.0),
        (0.135, -0.024, 0.0, 0.0),
        (0.158, -0.029, 0.0, 0.0),
        (RISE, -0.017, 0.003, 0.001),
    ]
    front_knots = (0.0, 0.08, 0.23, 0.36, 0.48, 0.58, 0.68, 0.87, 1.0)
    front_variation = (0.013, 0.0015, 0.002, -0.002, 0.001, -0.001, 0.002, 0.003, 0.012)
    lost_span = (0.0, 0.0, 0.009, 0.053, 0.093, 0.072, 0.031, 0.0, 0.0)
    lost_height = (0, 0, 0, 0.009, 0.019, 0.016, 0.004, 0, 0)
    vertices = []
    for layer, (height, nose, setback, end_cut) in enumerate(profiles):
        channel = max(0.0, (layer - 1) / (len(profiles) - 2))
        for i, along in enumerate(front_knots):
            y0, y1 = low + setback, high - setback
            x = nose + front_variation[i] * (1.0 + grain_shift)
            z = height - (lost_height[i] * channel if chipped else 0.0)
            x += lost_span[i] * channel if chipped else 0.0
            vertices.append((x, y0 + (y1 - y0) * along, z))
        # Narrow joints remain flat against neighboring blocks.
        vertices.extend((
            (GOING - 0.015 - end_cut, high - setback, height),
            (GOING - end_cut, high - 0.013 - setback, height),
            (GOING - end_cut, low + 0.012 + setback, height),
            (GOING - 0.018 - end_cut, low + setback, height),
        ))
    ring_size = len(front_knots) + 4
    faces = [tuple(reversed(range(ring_size))), tuple(range(len(vertices) - ring_size, len(vertices)))]
    face_materials = [0, 0]
    for ring in range(len(profiles) - 1):
        first = ring * ring_size
        for index in range(ring_size):
            next_index = (index + 1) % ring_size
            faces.append((first + index, first + next_index, first + next_index + ring_size, first + index + ring_size))
            face_materials.append(1 if chipped and ring >= 2 and index in (3, 4, 5) else 0)
    block = mesh(name, vertices, faces, surfaces, face_materials)
    bevel(block, 0.0028 if chipped else 0.0037)
    return block


def seam(surfaces):
    low, high = 0.072, 0.081
    verts = [(x, y, z) for z in (0.005, 0.146) for x, y in ((0.005, low), (0.313, low),
                                                               (0.313, high), (0.005, high))]
    return mesh("Recessed dry bedding joint", verts,
                [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)],
                surfaces, [2] * 6)


def create_uvs(obj):
    mesh_data = obj.data
    uv0 = mesh_data.uv_layers.new(name="UV0")
    # Uniform metric texel density. Use planar charts without remapping their size.
    # UV1 is a separate unique atlas for possible asset-specific bakes/lightmaps.
    for face in mesh_data.polygons:
        axis = max(range(3), key=lambda component: abs(face.normal[component]))
        u, v = ((1, 2), (0, 2), (0, 1))[axis]
        for index in face.loop_indices:
            vertex = mesh_data.vertices[mesh_data.loops[index].vertex_index].co
            uv0.data[index].uv = (0.5 + vertex[u] / UV_METRES_PER_TILE, 0.5 + vertex[v] / UV_METRES_PER_TILE)
    uv1 = mesh_data.uv_layers.new(name="UV1")
    mesh_data.uv_layers.active = uv1
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=1.1345, island_margin=0.021)
    bpy.ops.object.mode_set(mode="OBJECT")
    mesh_data.uv_layers.active_index = 0
    mesh_data.uv_layers[0].active_render = True


def make_variant(name, surfaces, broken=False):
    pieces = [
        slab("First dressed ashlar tread stone", -WIDTH * 0.5, 0.076, surfaces, broken, 0.03),
        slab("Second dressed ashlar tread stone", 0.081, WIDTH * 0.5, surfaces, False, -0.09),
        seam(surfaces),
    ]
    bpy.ops.object.select_all(action="DESELECT")
    for piece in pieces:
        piece.select_set(True)
    bpy.context.view_layer.objects.active = pieces[0]
    bpy.ops.object.join()
    result = bpy.context.object
    result.name = name
    result.data.name = name
    result["module_snap_cm"] = (GOING * 100, 0, RISE * 100)
    result["orientation"] = "At grade; +X upstairs; Y spans 120 cm width."
    result["UV0"] = "Uniform planar projection with 2.4 metres per texture repeat."
    result["UV1"] = "Packed unique lightmap or bake atlas."
    result["collision"] = "Visual only; use gameplay-configured stair or ramp collision."
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    create_uvs(result)
    return result


def review_scene(scene, objects):
    mat = material("Review neutral backdrop", (0.051, 0.058, 0.066), (0.051, 0.058, 0.066), 0.86)
    for index, variant in enumerate((0, 1, 0, 1)):
        item = objects[variant].copy()
        item.name = f"Preview tread {index + 1}"
        bpy.context.collection.objects.link(item)
        item.hide_render = False
        item.hide_viewport = False
        item.location = (index * GOING, 0, index * RISE)
        if index:
            bpy.ops.mesh.primitive_cube_add(size=1.0, location=(index * GOING + 0.17, 0, index * RISE / 2))
            foundation = bpy.context.object
            foundation.name = "Preview-only foundation"
            foundation.dimensions = (0.300, 1.165, index * RISE)
            foundation.data.materials.append(mat)
    for item in objects:
        item.hide_render = True

    bpy.ops.mesh.primitive_plane_add(size=40)
    bpy.context.object.data.materials.append(mat)
    point = Vector((0.58, 0, 0.295))
    bpy.ops.object.camera_add(location=(-1.945, -3.0, 1.98))
    camera = bpy.context.object
    camera.rotation_euler = (point - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 2.37
    scene.camera = camera
    for location, strength, size, tint in [
        ((-1.84, -2.29, 2.38), 380, 2.08, (1.0, 0.83, 0.67)),
        ((1.33, 2.3, 2.53), 295, 2.17, (0.71, 0.82, 1.0)),
    ]:
        bpy.ops.object.light_add(type="AREA", location=location)
        light = bpy.context.object
        light.data.energy = strength
        light.data.shape = "DISK"
        light.data.size = size
        light.data.color = tint
        light.rotation_euler = (point - light.location).to_track_quat("-Z", "Y").to_euler()
    scene.world = bpy.data.worlds.new("Material review environment")
    scene.world.color = (0.115, 0.13, 0.147)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 22
    scene.cycles.use_denoising = True
    scene.render.resolution_x, scene.render.resolution_y = 1050, 800
    preview = ROOT.parents[1] / "Saved" / "Artifacts" / "DungeonStairStudy.png"
    preview.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(preview)
    bpy.ops.render.render(write_still=True)


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.file_preview_type = "NONE"
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    surfaces = [
        material("StairStudy_DressedStone", (0.105, 0.11, 0.107), (0.30, 0.297, 0.274), 0.82, 33),
        material("StairStudy_FracturedStone", (0.14, 0.141, 0.128), (0.385, 0.359, 0.304), 0.86, 53),
        material("StairStudy_DryJoint", (0.048, 0.05, 0.047), (0.15, 0.147, 0.122), 0.91, 65),
    ]
    intact = make_variant(NAMES[0], surfaces)
    broken = make_variant(NAMES[1], surfaces, broken=True)
    originals = [intact, broken]
    collection = bpy.data.collections.new("Interchangeable stair treads")
    scene.collection.children.link(collection)
    for obj in originals:
        for owner in list(obj.users_collection):
            owner.objects.unlink(obj)
        collection.objects.link(obj)
    broken.location.y = 1.44
    bpy.ops.object.select_all(action="DESELECT")
    intact.select_set(True)
    bpy.context.view_layer.objects.active = intact
    source = ROOT / "DungeonStairStudy.blend"
    bpy.ops.wm.save_as_mainfile(filepath=str(source))

    paths = []
    for obj in originals:
        obj.location = (0, 0, 0)
        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        path = ROOT / f"{obj.name}.fbx"
        bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, object_types={"MESH"},
                                apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                                axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE")
        paths.append(path)
    if "--preview" in sys.argv:
        review_scene(scene, originals)
    return source, paths


def verify(source, paths):
    bpy.ops.wm.open_mainfile(filepath=str(source))
    assert len(bpy.data.collections["Interchangeable stair treads"].objects) == 2
    assert all(mat.node_tree.nodes.get("Principled BSDF") for mat in bpy.data.materials if mat.name.startswith("StairStudy_"))
    print("VERIFIED editable Blender source with both tread variants and PBR material graphs", flush=True)
    for path in paths:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(path))
        item = bpy.data.objects[path.stem]
        assert len(bpy.context.scene.objects) == 1 and len(item.data.materials) == 3
        assert all(item.data.uv_layers.get(channel) is not None for channel in ("UV0", "UV1"))
        assert all(-0.00001 <= value <= 1.00001 for uv in item.data.uv_layers["UV1"].data for value in uv.uv)
        assert item.matrix_world.translation.length < 0.0001
        bounds = [item.matrix_world @ Vector(vertex) for vertex in item.bound_box]
        assert abs(min(point.z for point in bounds)) < 0.0001
        assert abs(max(point.z for point in bounds) - RISE) < 0.001
        assert abs(item.dimensions.y - WIDTH) < 0.001
        assert abs(max(point.x for point in bounds) - GOING) < 0.001
        item.data.calc_loop_triangles()
        triangles = len(item.data.loop_triangles)
        assert triangles < 2200
        dims = tuple(round(axis, 4) for axis in item.dimensions)
        print(f"VERIFIED {path.name}: {dims} m; {triangles} triangles; UV0/UV1; floor pivot; three slots", flush=True)


if __name__ == "__main__":
    verify(*build())
