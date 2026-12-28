# Briarhaven creature assets · playable demo v0.2

## Provenance and scope

| Runtime destination | Authoring source and rights | Dependencies and changes |
| --- | --- | --- |
| `/Game/Stag02/SK_Stag02`, its skeleton and seven `AN_Stag02_*` sequences | Original project work by Codex, 28 December 2026, v0.2. [Blender source](../Assets/Stag02/Stag02.blend) and [generator](../Scripts/Stag02.py). | New quadruped, 24 joints, 27,128 triangles, one tiling UV set, point colours and two sections. Uses the project Tarn FBX conventions and pose baking approach. Anatomy, rigs, motion and paint authored here. |
| `/Game/Stag02/SK_Tarn02` | Original archived project creature from [BeastRevision](../Assets/BeastRevision/BeastRevision.blend) and [TarnBeastMotion](../Assets/TarnBeastMotion/README.md), per [registry](AssetRegistry.md). [Crypt variant](../Assets/Stag02/Tarn02.blend). | Same 21-joint bind, 20,600 triangles, original weights, UVs and animations. New variegated pelt, pale brow, aged bone, glowing eyes and two material sections. Requires `/Game/WarlockStory/Dev/Highland/Beast/SK_TarnBeast_Skeleton` and the existing Tarn clips. Preserve the practice originals. |
| `/Game/Stag02/M_Stag02`, `M_Tarn02`, `M_Cinder02` | Original project shader graphs and HLSL in [Stag02Import.py](../Scripts/Stag02Import.py). | UE 5.9 material nodes. Vertex pigment and UV-based brushed grain, distance-filtered using pixel derivatives. Static emissive accents on eyes and corruption. No texture downloads. |

All sources are local. No external URL, paid content, new third-party asset licence or attribution requirement applies. These project assets may ship with the game under existing project and engine terms. Internal reference pixels are absent. Blender 5.3.1 and the supplied project Python code are authoring dependencies only. The FBX exports sit beside the editable sources. Only Unreal packages are needed at runtime.

## Animation contract

The stag faces +X with a stationary root on the ground. Bind dimensions are 192.94 × 190.36 × 239.36 cm. At 1.42× actor scale the crown is about 340 cm high. Keep the original gameplay capsule and foot offset of −90/scale relative to the capsule centre. The antlers have no collision or damage authority.

| Clip | Intervals at 30 fps | Role |
| --- | ---: | --- |
| Idle | 96 | Looped breathing, ear twitch and head turn with planted feet. |
| Run | 18 | Diagonal trot at 265 cm/s before scale. Available as a loop. The short charge uses its own clip. |
| Attack | 33 | Lateral antler sweep. |
| Charge | 33 | Lowered crown and bounding legs. Movement is driven by the existing encounter. |
| Stomp | 33 | Rear and simultaneous forefoot landing. |
| Hazard | 33 | Head toss at the cast cue. The delayed rupture keeps its separate damage timer. |
| Death | 45 | One-shot recoil, knees folding and final resting pose. |

The four attacks use zero-based sample 12 of 33 intervals, Blender frame 13, 0.4 s authored. Play at 0.4/0.42 speed for the existing 0.42 s lead and allow another 0.735 s to finish. Authority retains hit tests, damage, recovery and death. Switching to idle on the contact tick and restarting the strike would break this alignment.

## Rebuild and evidence

From the project root, PowerShell commands are

```powershell
$blender='C:/Program Files/Blender Foundation/Blender 5.3/blender.exe'
& $blender -b -t 3 --python-exit-code 1 -P Scripts/Stag02.py -- preview
& $blender -b -t 3 --python-exit-code 1 -P Scripts/Stag02Check.py
& $blender -b -t 3 --python-exit-code 1 -P Scripts/Stag02.py -- proofs-only
```

Generation and [FBX reimport checks](../Scripts/Stag02Check.py) passed on 28 December 2026. The initial check used an incorrect 127 cm reach expectation for the skull joint. The corrected test measures the actual outermost mesh point at impact, 266.35 cm at encounter scale, and separately verifies head lowering. Tests cover bind matrices, UVs, pigments, weight sums, sections, sample counts, root and loop stability, foot contact, trot stance speed, stomp landing, collapse settling and compatibility with the original Tarn bind. Flight phases clear the ground by up to 1.13 cm during the trot and 2.59 cm during the charge. Blender reports a future deprecation for setting material nodes explicitly.

Use the editor's Python script runner with rendering enabled. The first headless attempt could not compile materials with NullRHI. The rendering-enabled run recorded `STAG02 IMPORT PASS` in `Saved/Logs/Stag02ImportB.log`, including the expected seven clip durations. It saved 13 Unreal assets. UE 5.9 warned about the future deprecation of the material usage setter. Equivalent import command from the project root

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' "$PWD/EldermereTheAccursed.uproject" "-ExecutePythonScript=$PWD/Scripts/Stag02Import.py" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -NoCompile -RenderOffscreen -AllowCommandletRendering -DDC=NoShared -NoSound -NoSplash
```

Supplementary Blender proofs show [crown and stance](../Assets/Stag02/Crown.png), [strike and collapse](../Assets/Stag02/Strikes.png), [trot, charge and cast](../Assets/Stag02/Stride.png) and [crypt Tarn](../Assets/Stag02/Crypt.png). These previews use vertex colours under neutral studio lights. They omit Unreal's brush shader, room light and combat effects.

Gameplay review still needs both zoom limits, legibility against the crypt, transitions between the four attacks, terrain contact, possible mesh intersections during extreme poses, defeat visibility and frame timings. The meshes have one authored detail level. The fast charge is an in-place bound and cannot guarantee a fixed stride length over variable dash distances. Owner review remains open.
