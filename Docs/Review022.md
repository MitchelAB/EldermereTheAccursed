# 0.2.2 · Windows playtest evidence

[How to play, configure and rebuild](Guide022.md) · [Kit provenance](AssetRegistry.md) · [Sanguine Drain presentation](BloodFlow.md)

Implementation e11395b follows the original art kit 6768d54, on approved design commits cb0691c and fcd30b3. This is the Farmer route through the existing settlement with free exploration beyond. The full regional plan, additional content, multiplayer and Phase 2 Stage 7 remain on hold. Owner visual and gameplay acceptance is open.

## Build and packaging

- Windows Development, Unreal 5.9. Editor and Win64 game compiled. BuildCookRun cooked and staged three maps and the new assets. MarchCook recorded zero cook errors or warnings. The compiler is newer than Unreal's preferred MSVC, and UBT flagged a dependency declaration in the installed Fab plugin.
- After the full cook the boundary test was corrected and several terrain placements moved clear of roads. The final Win64 executable was rebuilt with `Build.bat EldermereTheAccursed Win64 Development -Project=<checkout>/EldermereTheAccursed.uproject -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=4` and staged with that cook. The final packaged walks below used the replacement executable. No content changed after cooking. The final code-only adjustments were compiled for the game target.
- `./Scripts/Stage02.ps1 -CrimsonBuild -WindowsPackage .tools/Demo02/Saved/BriarhavenBuild/Windows` verified all 41 files against SHA-256 before publishing locally to Saved/Demo-0.2.2. Use Scripts/Play Demo 0.2.2.cmd. Normal play uses a dedicated Profiles directory. The binary, previous builds, test output, original reference art and personal settings are outside Git.
- Resolved a unity-build helper name conflict, a driver that rejected an active puzzle cast, integer conversion, shadowing and test include errors. The shader commandlet needed rendering enabled. The first boundary probe landed on a bridge and was corrected to sample open river. The first long north walk found a tower overlapping the destination. Revised footprints and repeated the walk.

A follow-up editor compile from the committed source also passed. Adaptive unity compilation surfaced existing C4305 colour-literal warnings in SpellEffects.cpp. The staged executable remains the same one used for the final packaged walks.

## Automated evidence

The checks run inside the packaged game and inspect committed records. They use direct game orders in fresh test roots. Real mouse feel, voice mix, blink intensity and subjective visual quality require a human playthrough.

| Run | Observed result |
| --- | --- |
| BloodEasy and BloodHard | Both reached the resident with Drain alone on difficulty indices 0 and 2, 17 consistent autosaves each on the Crimson build before terrain integration. |
| BloodArt | On the Crimson build, 3440 × 1440 fixed-step capture with sound enabled. Creature pick, narration pause, reserved keys, bindings, journal, inventory, spell assignment, settings and recovery checks passed. Captured 100 boss frames. |
| VoidFinal and DrainFinal | Both bonds reached the resident with the expanded surface, 19 consistent autosaves each. Manual timeline, interruption, deliberate death, checkpoint recovery, second character with opposite bond, unsupported and damaged records, boss retry, one reward, conduit revocation, explored areas and return to the original character passed. A recreated older Void record loaded with zero Drain mastery. |
| Crimson checks | Empty and distant marks rejected. A temporary opaque blocker prevented contact. Zero mana regenerated to fund a cast. Initial payment, release before contact, cap, cooldown, kill accounting, health bounds, interrupted living gate and retry checked. Victory recorded at 205 XP. The boss has no second phase. |
| Basin2 | Final staged game, `./Scripts/DemoTest.ps1 -Name Basin2 -LongMarch -Crimson`. Creation to resident, through the countryside, save/reload at 111 m north, return. 18 autosaves. |
| MarchCrossing | Void reached the settlement, walked 412.5 m in 93.05 simulation seconds including reload, crossed the central bridge both ways and returned. 18 autosaves. |
| MarchView | Final staged game, both the Crimson introduction and rendered return passed. Collected 26 route stops with the gameplay camera and indoor, village and outdoor captures. |
| Review022 | Action, Walk, Cast and Bond practice checks passed. Three bonds in the separate practice fixture do not unlock the third campaign choice. |

## Scale and traversal

1,000 × 1,000 m envelope, divided into 625 possible 40 m sections. The rising rim begins around ±476 m. The inner 952 m square gives 0.906 km² before the river, architecture, steeper patches, rocks, trunks and agent clearance. A rough walkable estimate is **0.85–0.89 km²**. This assumes about 0.012 km² of river and a further 1–5% occupied or steep terrain. It is a planning estimate, not an exhaustive navmesh census.

The longest packaged walk used 208 successive held-movement orders and covered **4,043.4 m in 894.95 simulation seconds** at the unchanged 4.75 m/s maximum. The character reached X −467.8 to +461.4 m and Y −472.4 to +472.4 m. Recorded actor height ranged from −10.8 to +16.0 m. Of 6,195 distinct 3 m grid samples near stops, 6,072 projected within 38 cm of a nav polygon. Those samples favour roads. Connection was proven by walking between stops. Boundary eligibility rejected open river and an outside coordinate. The route crossed the centre span. The two outer spans, every shoreline collision and every farm approach were not individually walked.

The local Review/Valemere.svg is generated by `python Scripts/MarchAtlas.py <output.svg> <Basin2.log>`. North is up. Ochre marks farmsteads, pale crenellations mark towers and the three bright crossings traverse the river. Cyan dots are recorded stops. The gallery uses 48 captures from BloodArt and 26 from MarchView. The 5 s H.264 sequence is silent and verified at 100 frames, 20 fps. The timing run was separate.

## Performance

One uncapped packaged Development playthrough, RTX 5060 and DX12, 3440 × 1440 output with 75% TSR, history at display resolution, shadow, texture and effects 3, dynamic resolution and VSync disabled. Offscreen, sound disabled, no screenshot writes, actual frame timing. The launcher normally caps at 120. The intro sample omits loading, initial warm-up and locked story scenes. Over 16,933 interactive frames it averaged 163.39 FPS (6.12 ms, p95 7.09 ms, p99 7.62 ms, worst 29.69 ms, 7 over 16.67 ms). Section counters have their own windows and include the applicable staged sequences.

| Section | Average FPS | Mean ms | p95 ms | GPU ms |
| --- | ---: | ---: | ---: | ---: |
| Creation | 150.41 | 6.65 | 7.55 | 6.27 |
| Village | 149.25 | 6.70 | 7.67 | 6.29 |
| Woodland | 154.85 | 6.46 | 7.41 | 6.03 |
| Crypt | 168.48 | 5.94 | 6.82 | 5.28 |
| Combat | 167.03 | 5.99 | 6.79 | 5.31 |
| Stag | 163.25 | 6.13 | 6.94 | 5.46 |
| Escape road | 151.82 | 6.59 | 7.36 | 5.83 |
| Settlement | 146.07 | 6.85 | 7.80 | 6.18 |

The separate outdoor interval within that playthrough covered **412.4 m in 93.15 simulated seconds** with a deliberate save/reload. It averaged **164.61 FPS** over 15,330 frames, mean 6.08 ms, p95 7.16 ms, worst 34.49 ms, zero above 50 ms. Peak process working set reported at stops was 1,525 MiB. This is process memory, not VRAM. The intentional map reload and settling interval are excluded, ordinary tile streaming is included. Other 3D activity sampled at 0–3 across 27 counter readings. A CPU-side editor build check started near the end of the return trip. This was one offscreen run, not a guarantee for visible play, every region or native rendering.

## Remaining review

Blink reduction, camera occlusion at every zoom, continued channel interruption around moving corners, simultaneous mouse steering and subjective contact clarity need hands-on review. The scripted cast tests include a projected creature pick, injected release and a start blocked by real collision. They do not constitute a physical mouse playtest or a post-victory Blood combat test. Some overlapping links can be obscured by close antlers. The river has a static surface pattern with bright directional highlights. Edges, vegetation transitions and farm foundations merit a visual pass. No claim of final balance or art acceptance.

The playable package and review are local. From the checkout, generate the gallery with the parameters in [Guide022](Guide022.md), plus `-TerrainFrames <MarchView directory> -Atlas <Valemere.svg path>`. Run `./Scripts/MarchReview.ps1 -Logs <test log directory> -Long Basin2 -Timing MarchTiming` to produce Playtest.html in the review directory.
