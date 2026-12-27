# Tarn beast motion study

These non-canon animation candidates use the original [BeastRevision](../BeastRevision/BeastRevision.blend) mesh. The generator reads the static mesh in its original sweep order. If that order changes, review the skin assignments before regenerating. No changes to the source beast, campaign encounters or shared practice data are required.

![Idle, pursuit and strike poses from the saved Blender file](PoseProof.png)

## Integration

Import `SK_TarnBeast.fbx` first as a skeletal mesh with its own skeleton. Preserve the 185.77 cm bind height, ground pivot and +X facing of the previous static mesh. Reuse GraveHide, GraveShadow, GraveBone and GraveEyes in that order. Each AN file includes a copy of the reference mesh to retain the bind pose. Import only its animation, targeting the new skeleton without updating the reference pose. Keep root motion disabled. Use the character capsule for movement and hit detection.

| Animation | 30 fps samples | Length | Playback |
| --- | ---: | ---: | --- |
| AN_TarnBeast_Idle | 97 | 3.2 s | Loop at rest |
| AN_TarnBeast_Run | 19 | 0.6 s | Loop at 265 cm/s. Scale playback by horizontal speed divided by 265. |
| AN_TarnBeast_Attack | 34 | 1.1 s | Play once per swing. Extension peaks at 0.40 s, Blender frame 13. |

The current Tarn encounter applies damage immediately when the attack is eligible. Playing the full swing from that event would show contact 0.40 s late. Synchronize against an authoritative windup if one is introduced. The animation must never award damage. Check first-person reach, interruption, uneven ground and orientation in the isolated encounter before wider use.

## Local verification

From the repository root in PowerShell with Blender 5.3.1 installed, use

```powershell
& 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe' -b -t 2 --python-exit-code 1 -P Assets/TarnBeastMotion/generate_motion.py
& 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe' -b -t 2 --python-exit-code 1 -P Assets/TarnBeastMotion/check_motion.py -- preview
```

Both final commands exited 0. An initial skeleton-only export reimported with a 1.77 cm left knee reference offset. Including the bind mesh brought the maximum reference joint offset to zero for all three clips. The round trip verified 21 bones, 20,600 triangles, one UV layer, four material names, normalized weights, sample counts, fixed root, endpoint joint positions, stationary planted feet during idle and attack, and the horizontal stance speed of both feet during pursuit. Unreal import, runtime playback, performance and combat synchronization remain unverified.
