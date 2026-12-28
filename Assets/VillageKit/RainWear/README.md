# Village rain hood study

Original provisional costume for one close character in an isolated review. The Blender preview shows the garment on existing project coat and sleeve meshes. It contains no MetaHuman data. Only the new hood, neck wrap and shoulder cape are exported together.

Run from the project root with Blender 5.3.1.

```powershell
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b --factory-startup -t 3 --python-exit-code 1 -P Assets/VillageKit/RainWear/rain_hood.py
```

This regenerates VillageRainHood.blend, SM_VillageRainHood.fbx and RainHood.png, then reimports the FBX in an empty Blender scene to check the pivot, UV channel, width and material slot order. The source reuses geometry functions from ../clothing_detail.py. Four existing Grave material slot names support the project's worn material assignments. The Blender wool shader is a colour study and will need an Unreal equivalent.

For a future isolated Unreal preview use `imported('VillageKit/RainWear','SM_VillageRainHood')` and `part('VillageRainHood',0,0,146)` in place of the old scaled mantle in the villager review. Keep collision off. Local +X faces forward. The unscaled neck pivot is 146 cm above ground. UV0 uses the same 2.4 m tile convention as the coat. The mesh has 43,020 triangles and needs lower detail versions before crowd use. Check hair, ear, chin, scarf and shoulder clearance on the actual actor at rest and in motion before considering rigging or rollout.
