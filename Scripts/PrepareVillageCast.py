"""Bake one local neutral head. Pass -VillageAttacker for the second performer."""
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CreateHighlandWalk import DEST, imported, load
attacker='-VillageAttacker' in u.SystemLibrary.get_command_line()
role='Assailant' if attacker else 'Escort'
root='/Game/WarlockStory/Dev/Cast/'
lib=u.EditorAssetLibrary
hood=imported("VillageKit/RainWear","SM_VillageRainHood")
for i,slot in enumerate(hood.get_editor_property("static_materials")):
    hood.set_material(i,load(DEST+'/Servant/M_Worn'+str(slot.get_editor_property('material_slot_name'))))
assert u.EditorAssetLibrary.save_loaded_asset(hood,False)
sub=u.get_editor_subsystem(u.MetaHumanCharacterEditorSubsystem)
asset=root+('MH_Assailant' if attacker else 'MH_VillagerWool')
if attacker and not lib.does_asset_exist(asset):
    assert lib.duplicate_asset('/MetaHumanCharacter/Optional/Presets/Victor',asset)
char=load(asset)
assert sub.try_add_object_to_edit(char)
u.log('CAST readiness '+str(sub.can_build_meta_human(char,False)))
sub.assemble_for_preview(char)
actor=sub.spawn_meta_human_actor(char)
face=next(m for m in actor.get_components_by_class(u.MeshComponent) if m.get_name()=="Face")
for bone in ('FACIAL_L_Eye','FACIAL_R_Eye','FACIAL_C_LowerLipRotation','FACIAL_C_Jaw'):
    u.log('CAST landmark '+bone+' '+str(face.get_socket_transform(bone,u.RelativeTransformSpace.RTS_COMPONENT).translation))
head=root+'SM_'+role+'Face'
if not lib.does_asset_exist(head):
    dyn=u.DynamicMesh()
    opts=u.GeometryScriptCreateNewStaticMeshAssetOptions()
    opts.enable_collision=False
    opts.enable_recompute_tangents=True
    u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(face.skeletal_mesh_asset,dyn,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
    assert dyn.get_triangle_count()>0
    out,result=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dyn,head,opts)
    assert out and lib.save_loaded_asset(out,False)
r=u.RenderingLibrary

for param in ("Basecolor","Normal"):
    name=root+"T_"+role+param
    if lib.does_asset_exist(name): continue
    tex=face.get_material(0).get_texture_parameter_value(param)
    normal=param=="Normal"
    fmt=u.TextureRenderTargetFormat.RTF_RGBA8 if normal else u.TextureRenderTargetFormat.RTF_RGBA8_SRGB
    rt=r.create_render_target2d(actor,1024,1024,fmt)
    canvas,size,ctx=r.begin_draw_canvas_to_render_target(actor,rt)
    try:
        canvas.draw_texture(tex,u.Vector2D(),size,u.Vector2D(),u.Vector2D(1,1),u.LinearColor(1,1,1,1),u.BlendMode.BLEND_OPAQUE,0,u.Vector2D())
    finally:
        r.end_draw_canvas_to_render_target(actor,ctx)
    compression=u.TextureCompressionSettings.TC_NORMALMAP if normal else u.TextureCompressionSettings.TC_DEFAULT
    out=r.render_target_create_static_texture2d_editor_only(rt,name,compression)
    u.log('CAST '+str(out))
    assert out and lib.save_loaded_asset(out,False)
