"""Author trunk collision on the existing non-canon Tarn trail and its partitioned copy."""
import unreal as u

ROOT = "/Game/WarlockStory/Dev/Highland/"


def trunk(mesh):
    body = mesh.get_editor_property("body_setup")
    geometry = body.get_editor_property("agg_geom")
    capsule = u.KSphylElem()
    capsule.set_editor_property("center", u.Vector(0, 0, 215))
    capsule.set_editor_property("radius", 21.0)
    capsule.set_editor_property("length", 440.0)
    geometry.set_editor_property("sphyl_elems", [capsule])
    body.modify()
    body.set_editor_property("agg_geom", geometry)
    body.set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    if not u.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError("Could not save fir")


def update():
    mesh = u.load_asset(ROOT + "SM_TarnFir")
    trunk(mesh)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    partition = u.WorldPartitionBlueprintLibrary
    baseline = None
    for suffix in ("", "_WP"):
        if not levels.load_level(ROOT + "L_TarnTrail" + suffix):
            raise RuntimeError("Trail unavailable")
        if suffix:
            partition.load_actors([row.guid for row in partition.get_actor_descs()])
        trees = [a for a in actors.get_all_level_actors() if isinstance(a, u.StaticMeshActor)
                 and a.static_mesh_component.static_mesh == mesh]
        if not trees or (baseline and len(trees) != baseline):
            raise RuntimeError("Missing trail firs")
        baseline = len(trees)
        changed = 0
        for actor in trees:
            comp = actor.static_mesh_component
            if str(comp.get_collision_profile_name()) == "BlockAll":
                continue
            if str(comp.get_collision_profile_name()) != "NoCollision":
                raise RuntimeError("Custom fir collision")
            actor.modify()
            comp.modify()
            comp.set_collision_profile_name("BlockAll")
            changed += 1
        if changed and not u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True):
            raise RuntimeError("Could not save trail")
        u.log(f"Fir trunks {suffix} count={baseline} changed={changed}")


if __name__ == "__main__":
    update()
