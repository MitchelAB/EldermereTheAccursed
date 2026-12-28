import unreal as u
def info(*args): u.log("PORTRAIT "+" ".join(map(str,args)))
lib=u.EditorAssetLibrary
root='/Game/WarlockStory/Dev/Cast/'
sub=u.get_editor_subsystem(u.MetaHumanCharacterEditorSubsystem)
asset=root+'MH_VillagerStudy'
c=lib.load_asset(asset) if lib.does_asset_exist(asset) else lib.duplicate_asset('/MetaHumanCharacter/Optional/Presets/Walter',asset)
assert c
info(c)
info([n for n in dir(sub) if not n.startswith('_')])
info([n for n in dir(c) if 'rig' in n])
assert sub.try_add_object_to_edit(c)
a=sub.spawn_meta_human_actor(c)
info(a)
for m in a.get_components_by_class(u.MeshComponent): info(m.get_name(),m.bounds if hasattr(m,'bounds') else m.get_material(0))
sub.remove_object_to_edit(c)
