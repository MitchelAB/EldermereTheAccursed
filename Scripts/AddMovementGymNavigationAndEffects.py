"""Author the cover, navigation bounds, and non-canon spell effect material."""

import unreal


def create_effect_material():
    folder = "/Game/WarlockStory/Dev/Effects"
    name = "M_FixtureSpellEffect"
    if unreal.EditorAssetLibrary.does_asset_exist(f"{folder}/{name}"):
        return

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = asset_tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Could not create the fixture spell material.")

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    graph = unreal.MaterialEditingLibrary
    color = graph.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -350, -100)
    color.set_editor_property("parameter_name", "EffectColor")
    color.set_editor_property("default_value", unreal.LinearColor(0.35, 1.0, 1.0, 1.0))
    opacity = graph.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -350, 150)
    opacity.set_editor_property("parameter_name", "Opacity")
    opacity.set_editor_property("default_value", 0.8)
    if not graph.connect_material_property(color, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Could not connect fixture effect color.")
    if not graph.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY):
        raise RuntimeError("Could not connect fixture effect opacity.")
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError("Could not save the fixture spell material.")


def add_navigation_fixture():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not levels.load_level("/Game/WarlockStory/Maps/L_MovementGym"):
        raise RuntimeError("Could not load L_MovementGym.")

    existing = actors.get_all_level_actors()
    changed = False
    if not any(actor.actor_has_tag("TestEnemyNavigationCover") for actor in existing):
        cover = actors.spawn_actor_from_class(
            unreal.StaticMeshActor, unreal.Vector(-520.0, -850.0, 90.0), unreal.Rotator()
        )
        cover.set_actor_label("Test Enemy Navigation Cover")
        cover.set_editor_property("tags", [unreal.Name("TestEnemyNavigationCover")])
        mesh = cover.get_editor_property("static_mesh_component")
        mesh.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Cube"))
        mesh.set_collision_profile_name("BlockAll")
        cover.set_actor_scale3d(unreal.Vector(0.65, 1.7, 1.8))
        changed = True

    if not any(actor.actor_has_tag("TestEnemyNavigationBounds") for actor in existing):
        volume = actors.spawn_actor_from_class(
            unreal.NavMeshBoundsVolume, unreal.Vector(-625.0, -775.0, 200.0), unreal.Rotator()
        )
        volume.set_actor_label("Test Enemy Navigation Bounds")
        volume.set_editor_property("tags", [unreal.Name("TestEnemyNavigationBounds")])
        _, extent = volume.get_actor_bounds(False)
        if min(extent.x, extent.y, extent.z) <= 0:
            raise RuntimeError("The navigation volume has no brush bounds.")
        volume.set_actor_scale3d(unreal.Vector(700.0 / extent.x, 650.0 / extent.y, 300.0 / extent.z))
        changed = True

    if changed and not levels.save_current_level():
        raise RuntimeError("Could not save the navigation fixtures.")


if __name__ == "__main__":
    add_navigation_fixture()
    create_effect_material()
    unreal.log("Movement gym navigation and fixture spell effects are ready.")
