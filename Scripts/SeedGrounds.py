"""One-time import smoke test. Never replaces an existing map."""
import unreal as u

LEVEL = '/Game/Prototype/L_ArcaneTestingGrounds'
lib = u.EditorAssetLibrary
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
stone = u.load_asset('/Game/WarlockStory/Dev/ArcaneKit/SM_ArcaneFloor')
assert stone and stone.get_num_sections(0) > 0
for i in range(len(stone.get_editor_property('static_materials'))):
    assert stone.get_material(i), i
assert not lib.does_asset_exist(LEVEL)
assert levels.new_level(LEVEL)
def spawn(kind, xyz):
    return actors.spawn_actor_from_class(kind, u.Vector(*xyz))
tile = spawn(u.StaticMeshActor, (0,0,0))
tile.static_mesh_component.set_static_mesh(stone)
tile.set_actor_label("Recovered stone paving")
tile.tags = ['PavingProof']
spawn(u.PlayerStart, (0,0,120))
bounds = spawn(u.NavMeshBoundsVolume, (0,0,100))
_, size = bounds.get_actor_bounds(False)
bounds.set_actor_scale3d(u.Vector(2850/size.x,2250/size.y,580/size.z))
light = spawn(u.DirectionalLight,(0,0,500))
light.set_actor_rotation(u.Rotator(pitch=-50,yaw=28),False)
c = light.get_component_by_class(u.DirectionalLightComponent)
c.set_mobility(u.ComponentMobility.MOVABLE)
c.set_editor_property('intensity', 4.0)
assert levels.save_current_level()
assert lib.does_asset_exist(LEVEL)
assert levels.load_level(LEVEL)
assert any(a.actor_has_tag('PavingProof') for a in actors.get_all_level_actors())
u.log('PROOF PASS floor, materials, map save and reload')
