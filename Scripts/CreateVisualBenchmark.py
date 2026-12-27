"""Build an isolated first-person lighting, material, and Niagara benchmark."""

from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
import CreateArcaneNiagaraEffects as arcane

ROOT = Path(__file__).resolve().parents[1]
FOLDER = "/Game/WarlockStory/Dev/VisualBenchmark"
KIT = "/Game/WarlockStory/Dev/ArcaneKit"
MAP = f"{FOLDER}/L_VisualBenchmark"
GRAPH = unreal.MaterialEditingLibrary


def deliver(name, kind, factory):
    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return arcane.load_required(path)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, kind, factory)
    if not asset:
        raise RuntimeError(f"Could not create {path}.")
    return asset


def imported(name, filename, options=None):
    path = f"{FOLDER}/{name}"
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.filename = str(filename)
        task.destination_path = FOLDER
        task.destination_name = name
        task.automated = True
        if options:
            task.options = options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return arcane.load_required(path)


def node(material, kind, x, y):
    return GRAPH.create_material_expression(material, kind, x, y)


def connect(a, b, field, output=""):
    if not GRAPH.connect_material_expressions(a, output, b, field):
        raise RuntimeError(f"Could not connect {field}.")


def output(expression, field):
    if not GRAPH.connect_material_property(expression, "", field):
        raise RuntimeError(f"Could not connect {field}.")


def scalar(material, value, y):
    expression = node(material, unreal.MaterialExpressionConstant, 0, y)
    expression.set_editor_property("r", value)
    return expression


def vector(material, value, y):
    expression = node(material, unreal.MaterialExpressionConstant3Vector, 0, y)
    expression.set_editor_property("constant", unreal.LinearColor(*value, 1.0))
    return expression


def material(name):
    return deliver(name, unreal.Material, unreal.MaterialFactoryNew())


def stone_materials():
    source = ROOT / "Assets" / "GothicStoneTextures"
    types = unreal.MaterialSamplerType
    compression = unreal.TextureCompressionSettings
    properties = unreal.MaterialProperty
    maps = (
        ("BaseColor", compression.TC_DEFAULT, True, types.SAMPLERTYPE_COLOR, properties.MP_BASE_COLOR),
        ("Roughness", compression.TC_MASKS, False, types.SAMPLERTYPE_MASKS, properties.MP_ROUGHNESS),
        ("NormalDX", compression.TC_NORMALMAP, False, types.SAMPLERTYPE_NORMAL, properties.MP_NORMAL),
    )
    textures = []
    for name, setting, srgb, sampler, field in maps:
        texture = imported(f"T_BenchmarkStone_{name}", source / f"T_GothicDressedStone_{name}.png")
        texture.set_editor_property("compression_settings", setting)
        texture.set_editor_property("srgb", srgb)
        arcane.save(texture)
        textures.append((texture, sampler, field))

    results = {}
    for label, axes in (("Cross", "gb"), ("Side", "rb"), ("Floor", "rg")):
        surface = material(f"M_BenchmarkStone{label}")
        GRAPH.delete_all_material_expressions(surface)
        world = node(surface, unreal.MaterialExpressionWorldPosition, -700, 0)
        mask = node(surface, unreal.MaterialExpressionComponentMask, -510, 0)
        for axis in "rgb":
            mask.set_editor_property(axis, axis in axes)
        connect(world, mask, "Input")
        uv = node(surface, unreal.MaterialExpressionDivide, -320, 0)
        uv.set_editor_property("const_b", 240.0)
        connect(mask, uv, "A")
        for index, (texture, sampler, field) in enumerate(textures):
            sample = node(surface, unreal.MaterialExpressionTextureSample, 0, index * 200)
            sample.set_editor_property("texture", texture)
            sample.set_editor_property("sampler_type", sampler)
            connect(uv, sample, "Coordinates")
            if field == properties.MP_ROUGHNESS:
                roughness = node(surface, unreal.MaterialExpressionComponentMask, 220, index * 200)
                roughness.set_editor_property("r", True)
                connect(sample, roughness, "Input")
                output(roughness, field)
            else:
                output(sample, field)
        arcane.save(surface)
        results[label] = surface
    return results


def detail_surface(name, base, roughness, metallic, grain=False, glow=False):
    result = material(name)
    GRAPH.delete_all_material_expressions(result)
    color = vector(result, base, 0)
    properties = unreal.MaterialProperty
    if grain:
        world = node(result, unreal.MaterialExpressionWorldPosition, -650, 0)
        variation = node(result, unreal.MaterialExpressionCustom, -400, 0)
        value = unreal.CustomInput()
        value.set_editor_property("input_name", unreal.Name("Position"))
        variation.set_editor_property("inputs", [value])
        variation.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
        variation.set_editor_property("code", """
            float w = Position.y + Position.x * 0.37;
            float z = Position.z;
            float grain = sin(1.6 * w + 2.8 * sin(0.039 * z) + 1.5 * sin(0.29 * w + 0.024 * z));
            float split = pow(saturate(0.5 + 0.5 * grain), 9.0);
            return 0.81 + 0.09 * sin(0.23 * w + 1.7 * sin(0.024 * z)) - 0.15 * split;
        """)
        connect(world, variation, "Position")
        result_color = node(result, unreal.MaterialExpressionMultiply, 250, 0)
        connect(color, result_color, "A")
        connect(variation, result_color, "B")
        color = result_color
    output(color, properties.MP_BASE_COLOR)
    output(scalar(result, roughness, 130), properties.MP_ROUGHNESS)
    output(scalar(result, metallic, 250), properties.MP_METALLIC)
    if glow:
        output(vector(result, (2.5, 0.91, 0.24), 380), properties.MP_EMISSIVE_COLOR)
    arcane.save(result)
    return result


def effect(name, tint, shape):
    sprite = material(f"M_{name}")
    GRAPH.delete_all_material_expressions(sprite)
    sprite.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    sprite.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    sprite.set_editor_property("used_with_niagara_sprites", True)
    uv = node(sprite, unreal.MaterialExpressionTextureCoordinate, -600, 0)
    clock = node(sprite, unreal.MaterialExpressionTime, -600, 140)
    mask = node(sprite, unreal.MaterialExpressionCustom, -380, 0)
    inputs = []
    for key in ("UV", "Clock"):
        value = unreal.CustomInput()
        value.set_editor_property("input_name", unreal.Name(key))
        inputs.append(value)
    mask.set_editor_property("inputs", inputs)
    mask.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    mask.set_editor_property("code", arcane.COMMON + shape)
    connect(uv, mask, "UV")
    connect(clock, mask, "Clock")
    output(mask, unreal.MaterialProperty.MP_OPACITY)
    output(vector(sprite, tint, -125), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    arcane.save(sprite)
    system = deliver(f"NS_{name}", unreal.NiagaraSystem, unreal.NiagaraSystemFactoryNew())
    template = arcane.load_required(f"{arcane.EMITTERS}/SingleLoopingParticle")
    if not unreal.WarlockStoryNiagaraAuthoring.configure_system(system, template, sprite, True):
        raise RuntimeError(f"Could not compile {name}.")
    arcane.save(system)
    return system


def create_effects():
    return (
        effect("BenchmarkVoidBolt", (0.42, 0.19, 0.80), """
            float wobble = 0.075*sin(p.x*13.0+Clock*11.0);
            float d = length(float2((p.x-0.22)*1.55,(p.y-wobble)*5.2));
            float seam = exp(-16.0*abs(d-0.58));
            float trail = exp(-16.0*abs(p.y-wobble)) * smoothstep(0.3,0.8,-p.x);
            return saturate((0.82*seam+0.42*trail)*edge);
        """),
        effect("BenchmarkSustainedRift", (0.15, 0.08, 0.34), """
            float q = p.x+0.09*sin(p.y*11.0+Clock*1.7)+0.035*sin(p.y*29.0-Clock*2.6);
            float seam = exp(-41.0*abs(q)) * (0.42+0.58*pow(abs(sin(p.y*17.0-Clock*2.0)),2.0));
            float vapor = exp(-12.0*abs(q))*0.22*(0.6+0.4*sin(p.y*28.0+q*17.0-Clock));
            return saturate((seam+vapor)*edge);
        """),
        effect("BenchmarkAreaAftermath", (0.22, 0.10, 0.43), """
            float2 q=float2(p.x,(p.y+0.26)*3.4);
            float d=length(q);
            float a=atan2(q.y,q.x);
            float phase=frac(Clock*0.43);
            float shock=exp(-55.0*abs(d-lerp(0.26,0.94,phase))) * (1.0-phase);
            float fractures = pow(saturate(sin(a*13.0+d*11.0)),8.0) * exp(-abs(d-0.46)*7.0);
            return saturate((shock*0.7+fractures*0.42)*edge);
        """),
    )


def create_level(stone, materials, systems, door):
    world_levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not (world_levels.load_level(MAP) if unreal.EditorAssetLibrary.does_asset_exist(MAP) else world_levels.new_level(MAP)):
        raise RuntimeError(f"Could not load {MAP}.")
    placed = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}

    def place(kind, name, at, pitch=0.0, yaw=0.0):
        actor = placed.get(name)
        if not actor:
            actor = actors.spawn_actor_from_class(kind, unreal.Vector(*at), unreal.Rotator(pitch=pitch, yaw=yaw))
            if not actor:
                raise RuntimeError(f"Could not place {name}.")
            actor.set_actor_label(name)
        else:
            actor.set_actor_location(unreal.Vector(*at), False, True)
            actor.set_actor_rotation(unreal.Rotator(pitch=pitch, yaw=yaw), True)
        return actor

    cube = arcane.load_required("/Engine/BasicShapes/Cube")
    oak, iron, bronze = materials

    def mesh(name, asset, at, surface, size=(1.0, 1.0, 1.0), yaw=0.0, solid=True):
        actor = place(unreal.StaticMeshActor, name, at, yaw=yaw)
        visual = actor.static_mesh_component
        visual.set_static_mesh(asset)
        visual.set_collision_profile_name("BlockAll" if solid else "NoCollision")
        actor.set_actor_scale3d(unreal.Vector(*size))
        if surface:
            for slot in range(visual.get_num_materials()):
                visual.set_material(slot, surface)
        return actor

    def solid(name, at, dimensions, surface):
        return mesh(name, cube, at, surface, tuple(value / 100.0 for value in dimensions))

    place(unreal.PlayerStart, "First-person benchmark start", (-416, -16, 100))
    solid("Stone paving", (66, 0, -16), (1530, 728, 32), stone["Floor"])
    for side in (-1, 1):
        solid(f"Long masonry wall {side}", (-64, 331 * side, 172), (1110, 36, 344), stone["Side"])
        solid(f"Far arch flanking wall {side}", (465, 204 * side, 162), (54, 203, 324), stone["Cross"])
        solid(f"Low plinth {side}", (88, 240 * side, 7), (126, 96, 14), stone["Floor"])
        solid(f"Weathered oak beam {side}", (37, 308 * side, 153), (21, 24, 306), oak)
    for index, x in enumerate((-245, 37, 259)):
        solid(f"Overhead oak tie {index}", (x, 0, 317), (22, 657, 24), oak)
    for side in (-1, 1):
        solid(f"Shallow gallery canopy {side}", (240, 257 * side, 339), (565, 148, 31), stone["Floor"])
    solid("Rear gallery closure", (779, 0, 150), (34, 680, 300), stone["Cross"])
    solid("Stone lintel above the arch", (465, 0, 325), (55, 280, 52), stone["Cross"])
    arch = arcane.load_required(f"{KIT}/SM_PracticeEscapePortal")
    mesh("Existing gothic arch scale reference", arch, (459, 0, 0), stone["Cross"], (0.72, 1.02, 0.96), 0.0, False)
    door_actor = mesh("Damaged oak leaf", door, (325, 222, 0), None, solid=False)
    for index, slot in enumerate(door.get_editor_property("static_materials")):
        label = str(slot.get_editor_property("imported_material_slot_name")).lower()
        door_actor.static_mesh_component.set_material(index, iron if "iron" in label else oak)
    lantern = arcane.load_required("/Game/WarlockStory/Dev/CoopAdmission/SM_CoopWaystation")
    lamp = mesh("Existing lantern for material scale", lantern, (118, -228, 14), None, (0.68, 0.68, 0.68), -90, False)
    for index, slot in enumerate(lantern.get_editor_property("static_materials")):
        label = str(slot.get_editor_property("imported_material_slot_name")).lower()
        lamp.static_mesh_component.set_material(index, bronze if "amber" in label else iron if "iron" in label else stone["Cross"])

    def point(name, at, tint, intensity, radius):
        component = place(unreal.PointLight, name, at).get_component_by_class(unreal.PointLightComponent)
        component.set_mobility(unreal.ComponentMobility.MOVABLE)
        component.set_editor_property("light_color", unreal.Color(r=tint[0], g=tint[1], b=tint[2], a=255))
        component.set_editor_property("intensity", intensity)
        component.set_editor_property("attenuation_radius", radius)
        component.set_editor_property("source_radius", 16.0)

    point("Local warm lantern", (77, -172, 150), (255, 169, 101), 20.0, 260.0)
    point("Cool light beyond the arch", (636, -6, 244), (210, 216, 223), 12.0, 325.0)
    point("Warm grazing light for the oak door", (258, 157, 172), (245, 199, 156), 8.0, 220.0)
    point("Neutral bounce toward the foreground", (-186, 22, 198), (210, 209, 200), 5.0, 340.0)
    sunlight = place(unreal.DirectionalLight, "Raking overcast light", (0, 0, 500), -51, 139)
    sun = sunlight.get_component_by_class(unreal.DirectionalLightComponent)
    sun.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun.set_editor_property("light_color", unreal.Color(r=235, g=225, b=208, a=255))
    sun.set_editor_property("intensity", 0.71)
    fill = place(unreal.SkyLight, "Sky bounce fill", (0, 0, 390)).get_component_by_class(unreal.SkyLightComponent)
    fill.set_mobility(unreal.ComponentMobility.MOVABLE)
    fill.set_editor_property("intensity", 0.16)
    fill.set_editor_property("real_time_capture", True)
    place(unreal.SkyAtmosphere, "Overcast atmosphere", (0, 0, 0))
    fog = place(unreal.ExponentialHeightFog, "Restrained distance haze", (0, 0, 0))
    fog_component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fog_component.set_editor_property("fog_density", 0.006)
    fog_component.set_volumetric_fog(True)
    grading = place(unreal.PostProcessVolume, "Benchmark exposure and bloom", (18, 0, 0))
    grading.set_editor_property("unbound", True)
    post = grading.get_editor_property("settings")
    post.set_editor_property("override_bloom_intensity", True)
    post.set_editor_property("bloom_intensity", 0.18)
    post.set_editor_property("override_auto_exposure_bias", True)
    post.set_editor_property("auto_exposure_bias", -1.0)
    post.set_editor_property("override_color_saturation", True)
    post.set_editor_property("color_saturation", unreal.Vector4(0.82, 0.81, 0.76, 0.91))
    grading.set_editor_property("settings", post)

    bolt = place(unreal.WarlockStoryBenchmarkBolt, "Void Bolt moving presentation sample", (68, -46, 137))
    component = bolt.get_component_by_class(unreal.NiagaraComponent)
    component.set_asset(systems[0])
    component.set_variable_vec2("User.HoldDiameter", unreal.Vector2D(105, 70))
    for name, at, size, system in (
        ("Sustained rupture presentation sample", (358, -68, 139), (129, 192), systems[1]),
        ("Area spell aftermath presentation sample", (264, 116, 65), (258, 125), systems[2]),
    ):
        actor = place(unreal.NiagaraActor, name, at)
        component = actor.get_component_by_class(unreal.NiagaraComponent)
        component.set_asset(system)
        component.set_variable_vec2("User.HoldDiameter", unreal.Vector2D(*size))
    if not world_levels.save_current_level():
        raise RuntimeError("Could not save the visual benchmark.")
    unreal.log("Saved the isolated gothic lighting and Niagara benchmark.")


def main():
    if "-WarlockBenchmarkLayoutOnly" in unreal.SystemLibrary.get_command_line().split():
        def existing(prefix, labels):
            return [arcane.load_required(f"{FOLDER}/{prefix}{label}") for label in labels]

        create_level(
            dict(zip(("Cross", "Side", "Floor"), existing("M_BenchmarkStone", ("Cross", "Side", "Floor")))),
            (detail_surface("M_BenchmarkOak", (0.15, 0.092, 0.052), 0.82, 0.0, grain=True),
             *existing("M_Benchmark", ("Iron", "Lantern"))),
            existing("NS_Benchmark", ("VoidBolt", "SustainedRift", "AreaAftermath")),
            arcane.load_required(f"{FOLDER}/SM_BenchmarkTimberDoor"),
        )
        return
    source = ROOT / "Assets" / "VisualBenchmark" / "SM_BenchmarkTimberDoor.fbx"
    options = unreal.FbxImportUI()
    options.import_as_skeletal = False
    options.import_materials = False
    options.import_textures = False
    door = imported("SM_BenchmarkTimberDoor", source, options)
    arcane.save(door)
    stone = stone_materials()
    oak = detail_surface("M_BenchmarkOak", (0.15, 0.092, 0.052), 0.82, 0.0, grain=True)
    iron = detail_surface("M_BenchmarkIron", (0.102, 0.086, 0.075), 0.63, 0.83)
    flame = detail_surface("M_BenchmarkLantern", (0.32, 0.14, 0.04), 0.65, 0.0, glow=True)
    create_level(stone, (oak, iron, flame), create_effects(), door)


if __name__ == "__main__":
    main()
