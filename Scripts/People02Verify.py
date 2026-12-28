"""Round-trip the exported wardrobe through Blender without editing local assets."""
from pathlib import Path
import bpy
import json

root=Path(__file__).resolve().parents[1]/'Assets'/'People02'
data=json.loads((root/'People02.json').read_text())
assert len(data['parts'])==60
assert {p.stem for p in root.glob('*.fbx')}==set(data['parts'])
bpy.ops.wm.read_factory_settings(use_empty=True)
for name,spec in data['parts'].items():
    bpy.ops.import_scene.fbx(filepath=str(root/(name+'.fbx')),use_anim=False)
    obj,=bpy.context.selected_objects
    mesh=obj.data
    assert len(mesh.materials)==1 and len(mesh.uv_layers)==2,name
    assert set(p.material_index for p in mesh.polygons)=={0},name
    assert len(mesh.polygons)==spec['tris'],name
    assert all(0<=int(item.uv.x)<len(data['palette']) for item in mesh.uv_layers[0].data),name
    coords=[obj.matrix_world@v.co for v in mesh.vertices]
    points=[(100*x,-100*y,100*z) for x,y,z in coords]
    for i in range(3):
        assert abs(min(p[i] for p in points)-spec['min'][i])<.01,name
        assert abs(max(p[i] for p in points)-spec['max'][i])<.01,name
    obj.select_set(False)
print('People02 FBX PASS 60 parts, one slot per part, 2 UV sets, expected pigment range, triangle counts and bounds.')
