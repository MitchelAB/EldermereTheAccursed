from pathlib import Path
import bpy as b
for name in ['Ram','Stag','Spider']:
 b.ops.wm.read_factory_settings(use_empty=True)
 b.ops.import_scene.fbx(filepath=str(Path(__file__).resolve().parent/('SK_'+name+'.fbx')),use_anim=False)
 m=next(o for o in b.context.scene.objects if o.type=='MESH')
 for g in m.vertex_groups:
  if g.name.startswith(('Hoof','Heel','Ankle')):
   pts=[m.matrix_world@v.co*100 for v in m.data.vertices if any(w.group==g.index and w.weight>.5 for w in v.groups)]
   print(name,g.name, min(pts,key=lambda p:p.z) if pts else 'empty')
 print('UV',len(m.data.uv_layers),[(min(u.uv[i] for u in m.data.uv_layers.active.data),max(u.uv[i] for u in m.data.uv_layers.active.data)) for i in (0,1)] if m.data.uv_layers else '')