"""Author the arena's original sprite shaders and cookable Niagara systems."""

import unreal


FOLDER = "/Game/WarlockStory/Dev/Effects/Niagara"
EMITTERS = "/Niagara/DefaultAssets/Templates/Emitters"
DEV = "/Game/WarlockStory/Dev"

COMMON = """
float2 p = UV * 2.0 - 1.0;
float r = length(p);
float angle = atan2(p.y, p.x);
float edge = 1.0 - smoothstep(0.65, 0.99, r);
"""

# Each shader supplies an independent silhouette, palette and motion treatment.
PROFILES = (
    ("GravityGrab", "OmnidirectionalBurst", False, (0.21, 0.80, 1.40), False, """
        float arc = exp(-43.0 * abs(r - 0.49));
        return saturate((arc * (0.65 + 0.35 * cos(angle * 3.0)) + 0.34 * exp(-8.0 * r)) * edge);
    """),
    ("GravityHold", "SingleLoopingParticle", True, (0.12, 0.57, 1.25), False, """
        float t = Clock * 2.2;
        float outer = exp(-50.0 * abs(r - 0.72)) * smoothstep(-0.45, 0.4, cos(angle * 3.0 - t));
        float inner = exp(-65.0 * abs(r - 0.52)) * smoothstep(-0.18, 0.55, cos(angle * 2.0 + t * 1.5));
        return saturate(outer * 0.78 + inner * 0.48 + 0.15 * exp(-9.0 * r));
    """),
    ("GravityThrow", "DirectionalBurst", False, (0.26, 0.67, 1.40), False, """
        float axis = abs(p.x + 0.21 * p.y * p.y);
        float streak = exp(-16.0 * axis) * (1.0 - smoothstep(0.4, 0.94, abs(p.y)));
        return saturate(streak * (0.82 + 0.18 * cos(15.0 * p.y + Clock * 11.0)));
    """),
    ("VoidRift", "SimpleSpriteBurst", False, (0.53, 0.095, 1.20), False, """
        float2 warped = float2((p.x + 0.26 * sin(p.y * 4.5 + Clock * 1.3)) * 2.5, p.y * 1.1);
        float seam = exp(-10.0 * abs(length(warped) - 0.64));
        return saturate(seam * (0.62 + 0.38 * sin(2.0 * angle + Clock)) * edge);
    """),
    ("NecromancyMist", "OmnidirectionalBurst", False, (0.16, 0.83, 0.53), True, """
        float eddies = 0.58 + 0.23 * sin(9.0 * p.x + sin(6.0 * p.y - Clock))
                            + 0.14 * sin(9.0 * p.y + Clock * 2.0);
        return saturate(exp(-3.6 * r * r) * eddies * edge * 0.6);
    """),
    ("BloodTendrils", "DirectionalBurst", False, (0.81, 0.045, 0.065), True, """
        float tendril = exp(-21.0 * abs(p.x - 0.32 * sin(p.y * 5.5 + Clock * 2.0)));
        float drop = exp(-24.0 * dot(p - float2(0.0, -0.2), p - float2(0.0, -0.2)));
        return saturate((0.73 * tendril * edge + drop * 0.55) * edge);
    """),
    ("ShadowSmoke", "OmnidirectionalBurst", False, (0.075, 0.048, 0.14), True, """
        float plume = length(float2(p.x + 0.21 * sin(p.y * 4.0 - Clock), p.y * 0.88));
        float threads = 0.65 + 0.35 * sin(10.0 * plume - angle * 2.0 - Clock * 4.0);
        return saturate(exp(-2.0 * plume * plume) * threads * edge * 0.78);
    """),
    ("SoulWisps", "DirectionalBurst", False, (0.27, 1.05, 1.17), False, """
        float spine = exp(-13.0 * abs(p.x - 0.45 * p.y * p.y));
        float bead = exp(-17.0 * dot(p - float2(0.0, 0.24), p - float2(0.0, 0.24)));
        return saturate((spine * 0.55 + bead * 0.75) * edge);
    """),
    ("EventHorizon", "OmnidirectionalBurst", False, (0.49, 0.10, 1.48), False, """
        float twist = sin(3.0 * angle + 7.0 * r - Clock * 4.0);
        float rim = exp(-28.0 * abs(r - 0.63 + twist * 0.11));
        return saturate(rim * edge);
    """),
    ("Nullification", "SimpleSpriteBurst", False, (0.47, 0.54, 0.86), False, """
        float ring = exp(-40.0 * abs(max(abs(p.x), abs(p.y)) - 0.68));
        float slash = exp(-24.0 * abs(p.x + p.y)) * edge;
        return saturate(ring * 0.75 + slash * 0.43);
    """),
    ("DeathsGrasp", "DirectionalBurst", False, (0.40, 0.96, 0.48), True, """
        float palm = 1.0 - smoothstep(0.12, 0.24, length((p + float2(0.0, 0.25)) * float2(0.8, 1.0)));
        float fingers = 0.0;
        [unroll] for (int i = 0; i < 4; ++i)
        {
            float x = -0.24 + 0.16 * i;
            float reach = 0.56 - 0.12 * abs(1.5 - i);
            fingers = max(fingers, (1.0 - smoothstep(0.035, 0.07, abs(p.x - x - p.y * x * 0.35)))
                * smoothstep(-0.3, -0.13, p.y) * (1.0 - smoothstep(reach, reach + 0.10, p.y)));
        }
        return saturate(max(palm, fingers) * edge);
    """),
    ("BloodDominion", "OmnidirectionalBurst", False, (1.12, 0.035, 0.10), True, """
        float branches = exp(-17.0 * abs(sin(5.0 * angle + 2.8 * r - Clock * 2.0)));
        return saturate(branches * edge * smoothstep(0.09, 0.39, r));
    """),
    ("WitheredAura", "SingleLoopingParticle", True, (0.42, 0.95, 0.39), False, """
        float ribs = exp(-17.0 * abs(sin(9.0 * p.y + 2.5 * p.x * p.x + Clock)));
        return saturate(ribs * edge * smoothstep(0.09, 0.31, abs(p.x)) * 0.65);
    """),
    ("SovereignAura", "SingleLoopingParticle", True, (1.25, 0.09, 0.14), False, """
        float crown = exp(-26.0 * abs(r - (0.63 + 0.12 * cos(5.0 * angle - Clock))));
        return saturate(crown * edge + 0.22 * exp(-10.0 * abs(p.x - p.y)) * edge);
    """),
)


def load_required(path):
    asset = unreal.load_asset(path)
    if not asset:
        raise RuntimeError(f"Missing asset {path}.")
    return asset


def save(asset):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError(f"Could not save {asset.get_path_name()}.")


def make_sprite(name, tint, translucent, shape):
    name = f"M_{name}Particle"
    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = load_required(path)
        if name == "M_GravityHoldParticle":
            add_hold_clearance(material)
        return material
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, FOLDER, unreal.Material, unreal.MaterialFactoryNew()
    )
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT if translucent else unreal.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("used_with_niagara_sprites", True)
    graph = unreal.MaterialEditingLibrary

    def node(kind, x, y):
        return graph.create_material_expression(material, kind, x, y)

    def connect(source, output, target, field):
        if not graph.connect_material_expressions(source, output, target, field):
            raise RuntimeError(f"Could not connect {name}.{field}.")

    uv = node(unreal.MaterialExpressionTextureCoordinate, -610, -90)
    clock = node(unreal.MaterialExpressionTime, -610, 70)
    sprite = node(unreal.MaterialExpressionParticleColor, -610, 220)
    mask = node(unreal.MaterialExpressionCustom, -350, -90)
    inputs = []
    for key in ("UV", "Clock"):
        item = unreal.CustomInput()
        item.set_editor_property("input_name", unreal.Name(key))
        inputs.append(item)
    mask.set_editor_property("inputs", inputs)
    mask.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    mask.set_editor_property("code", COMMON + shape)
    connect(uv, "", mask, "UV")
    connect(clock, "", mask, "Clock")
    opacity = node(unreal.MaterialExpressionMultiply, -70, 30)
    connect(mask, "", opacity, "A")
    connect(sprite, "A", opacity, "B")
    color = node(unreal.MaterialExpressionConstant3Vector, -70, -180)
    color.set_editor_property("constant", unreal.LinearColor(*tint, 1.0))
    if not graph.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY):
        raise RuntimeError(f"Could not assign opacity for {name}.")
    if not graph.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError(f"Could not assign tint for {name}.")
    if name == "M_GravityHoldParticle":
        add_hold_clearance(material)
    else:
        save(material)
    return material


def add_hold_clearance(material):
    graph = unreal.MaterialEditingLibrary
    opacity_field = unreal.MaterialProperty.MP_OPACITY
    opacity = graph.get_material_property_input_node(material, opacity_field)
    if isinstance(opacity, unreal.MaterialExpressionMultiply):
        inputs = graph.get_inputs_for_material_expression(material, opacity)
        mask = next((item for item in inputs if isinstance(item, unreal.MaterialExpressionCustom)), None)
        if not mask or not graph.connect_material_property(mask, "", opacity_field):
            raise RuntimeError("Could not connect the sustained Gravity mask.")
    field = unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET
    if graph.get_material_property_input_node(material, field):
        save(material)
        return
    camera = graph.create_material_expression(material, unreal.MaterialExpressionCameraPositionWS, -620, 420)
    world = graph.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -620, 550)
    offset = graph.create_material_expression(material, unreal.MaterialExpressionCustom, -335, 420)
    inputs = []
    for key in ("Eye", "World"):
        item = unreal.CustomInput()
        item.set_editor_property("input_name", unreal.Name(key))
        inputs.append(item)
    offset.set_editor_property("inputs", inputs)
    offset.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    # Put the translucent rings in front of the stone's surface while keeping them centered on it.
    offset.set_editor_property("code", "return normalize(Eye - World) * min(47.0, distance(Eye, World) * 0.26);")
    if not graph.connect_material_expressions(camera, "", offset, "Eye"):
        raise RuntimeError("Could not connect Gravity hold eye position.")
    if not graph.connect_material_expressions(world, "", offset, "World"):
        raise RuntimeError("Could not connect Gravity hold world position.")
    if not graph.connect_material_property(offset, "", field):
        raise RuntimeError("Could not assign Gravity hold clearance.")
    save(material)


def create_system(profile):
    name, emitter, attached, tint, translucent, shape = profile
    asset_name = f"NS_{name}"
    path = f"{FOLDER}/{asset_name}"
    material = make_sprite(name, tint, translucent, shape)
    template = load_required(f"{EMITTERS}/{emitter}")
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        if not attached:
            return
        system = load_required(path)
    else:
        system = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            asset_name, FOLDER, unreal.NiagaraSystem, unreal.NiagaraSystemFactoryNew()
        )
    if not system or not unreal.WarlockStoryNiagaraAuthoring.configure_system(system, template, material, attached):
        raise RuntimeError(f"Could not compile {asset_name}.")
    save(system)
    unreal.log(f"Compiled and saved {asset_name}.")


def update_fixture_profiles():
    school = unreal.WarlockStoryMagicSchool
    for name, effect, tint in (
        ("Bolt", school.VOID, (145, 85, 225)),
        ("Lance", school.SHADOW, (98, 87, 135)),
        ("Spark", school.SOUL, (112, 218, 231)),
        ("Pulse", school.NECROMANCY, (105, 203, 151)),
        ("Burst", school.BLOOD, (217, 52, 75)),
    ):
        spell = load_required(f"{DEV}/DA_Fixture{name}")
        spell.set_editor_property("effect_school", effect)
        spell.set_editor_property("tracer_color", unreal.Color(r=tint[0], g=tint[1], b=tint[2], a=255))
        save(spell)


if __name__ == "__main__":
    for profile in PROFILES:
        create_system(profile)
    update_fixture_profiles()
    unreal.log("Arcane Niagara assets and five fixture presentation profiles are ready.")
