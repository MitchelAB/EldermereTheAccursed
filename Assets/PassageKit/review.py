# Blender proof of the generated architecture. Run CheckPassageGeometry.cmd first.
# The floor, wall backing, lights and shader approximations are offline context only.
from pathlib import Path
import bpy
from mathutils import Vector

source = Path(__file__).resolve().parent
out = source.parents[1] / "Saved/Artifacts/PassageKit"


def finish(name, rgb, roughness, metal=0):
    m = bpy.data.materials.new(name)
    m.diffuse_color = (*rgb, 1)
    if not m.use_nodes:
        m.use_nodes = True
    tree = m.node_tree
    shader = tree.nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metal
    coords = tree.nodes.new("ShaderNodeTexCoord")
    noise = tree.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = 14 if name!="Water" else 3
    noise.inputs["Detail"].default_value = 4
    noise.inputs["Roughness"].default_value = .74
    tree.links.new(coords.outputs["Object"],noise.inputs["Vector"])
    ramp = tree.nodes.new("ShaderNodeValToRGB")
    for element,value,pos in zip(ramp.color_ramp.elements,(.25,1.55),(.23,.75)):
        element.position = pos
        element.color = (*[c*value for c in rgb],1.)
    tree.links.new(noise.outputs["Fac"],ramp.inputs[0])
    tree.links.new(ramp.outputs[0],shader.inputs["Base Color"])
    bump = tree.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = .4
    bump.inputs["Distance"].default_value = .012 if name!="Water" else .057
    tree.links.new(noise.outputs["Fac"],bump.inputs["Height"])
    tree.links.new(bump.outputs["Normal"],shader.inputs["Normal"])
    return m


def load_kit(file,materials):
    points,faces,indices,parts = [],[],[],{}
    keys = list(materials)
    for line in file.read_text().splitlines():
        if line.startswith("usemtl "):
            mat = keys.index(line[7:])
        elif line.startswith("v "):
            points.append(tuple(float(c) for c in line.split()[1:]))
        elif line.startswith("f "):
            faces.append(tuple(int(v)-1-base for v in line.split()[1:]))
            indices.append(mat)
        elif line.startswith("o "):
            if parts:
                base += len(points)
                points,faces,indices = [],[],[]
            else:
                base = 0
            parts[line[2:]] = (points,faces,indices)
    for label,(pts,polys,slots) in parts.items():
        mesh = bpy.data.meshes.new(label)
        mesh.from_pydata(pts,[],polys)
        for m in materials.values():
            mesh.materials.append(m)
        mesh.polygons.foreach_set("material_index", slots)
        mesh.update()
        ob = bpy.data.objects.new(label,mesh)
        bpy.context.scene.collection.objects.link(ob)
        # Weld triangle seams for editing. Preserve sharp, flat-faceted mouldings.
        import bmesh
        bm = bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=.00001)
        bm.to_mesh(mesh)
        bm.free()
        uv = mesh.uv_layers.new()
        for poly in mesh.polygons:
            normal = poly.normal
            axis = Vector((0,1,0)) if abs(normal.x)>.8 else Vector((1,0,0))
            tangent = (axis-normal*axis.dot(normal)).normalized()
            bitangent = normal.cross(tangent)
            for k in poly.loop_indices:
                p = mesh.vertices[mesh.loops[k].vertex_index].co
                uv.data[k].uv = (p.dot(tangent)/2.4,p.dot(bitangent)/2.4)


def context(scene,mats):
    collection = bpy.data.collections.new("Offline framing only")
    scene.collection.children.link(collection)
    def box(position,size,mat):
        bpy.ops.mesh.primitive_cube_add(size=1,location=position)
        ob=bpy.context.object
        scene.collection.objects.unlink(ob)
        collection.objects.link(ob)
        ob.dimensions=size
        ob.data.materials.append(mats[mat])
        bevel=ob.modifiers.new("Worn edge","BEVEL")
        bevel.width=.013
        bevel.segments=2
    box((0,15.5,-.11),(18,7,.2),"Paving")
    box((0,15.5,4.48),(18,7,.2),"Stone")
    box((0,18.96,2.2),(18,.2,4.4),"Side")
    box((0,12,2.2),(11.2,.38,4.4),"Side")
    box((8.85,15.5,2.2),(.4,7,4.4),"Stone")
    box((-2.95,16.8,2.15),(.37,4.15,4.5),"Stone")
    for i in range(8):
        x=-7.4+i*2.2
        box((x,18.47,2.04),(.38,.48,4.09),"Stone")
        box((x,18.47,.32),(.56,.68,.64),"Stone")
        box((x,15.5,4.13),(.31,6.65,.32),"Stone")
    def light(location,target,color,power,size):
        data=bpy.data.lights.new("Gallery study","AREA")
        data.energy=power
        data.color=color
        data.shape='DISK'
        data.size=size
        ob=bpy.data.objects.new(data.name,data)
        collection.objects.link(ob)
        ob.location=location
        ob.rotation_euler=(Vector(target)-ob.location).to_track_quat('-Z','Y').to_euler()
    light((.8,16.3,2.27),(1.,18.,1.25),(.42,.64,1.),185,1.6)
    light((6.5,15.,2.5),(4.8,18.5,1.5),(1.,.46,.17),410,1.)
    light((-1.5,14.,2.8),(-.1,15.6,1.2),(1.,.61,.36),130,2)
    cam=bpy.data.objects.new("Gallery review",bpy.data.cameras.new("Review"))
    collection.objects.link(cam)
    cam.location=(-1.88,13.28,1.58)
    cam.rotation_euler=(Vector((2.65,16.72,1.67))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=21
    scene.camera=cam


for kind in ("Crypt","Fortress","BuriedSettlement"):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.world=bpy.data.worlds.new("Night")
    scene.world.color=(.01,.012,.02)
    mats={k:finish(k,*values) for k,values in {
        "Stone":((.26,.228,.177),.81),"Side":((.195,.173,.136),.8),
        "Paving":((.16,.146,.13),.66),"Oak":((.174,.079,.032),.69),
        "Iron":((.109,.113,.135),.43,.73),"Bronze":((.4,.203,.068),.42,.69),
        "Recess":((.006,.004,.003),.92),"Slate":((.069,.085,.093),.62),
        "Water":((.009,.031,.034),.13)}.items()}
    load_kit(out/(kind+".obj"),mats)
    context(scene,mats)
    scene.render.engine="CYCLES"
    scene.cycles.device="CPU"
    scene.cycles.samples=4
    scene.cycles.max_bounces=2
    scene.cycles.use_denoising=True
    scene.render.resolution_x=800
    scene.render.resolution_y=400
    scene.render.resolution_percentage=100
    scene.render.filepath=str(out/(kind+".png"))
    scene.render.image_settings.file_format="PNG"
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type="NONE"
    bpy.ops.wm.save_as_mainfile(filepath=str(source/(kind+".blend")),compress=True)
    bpy.ops.render.render(write_still=True)
