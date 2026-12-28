# Eldermere The Accursed · v0.2 Windows review

The opening is playable from a Farmer's binding through the first conversation after escape. This is a visual review candidate. Owner approval remains open. [Opening script](Opening02.md) · [Asset sources](AssetRegistry.md) · [Acceptance contract](GameDesign/playable_demo_v0.2/MilestonesAndAcceptance.md) · [Previous release](Stabilisation011.md).

## Start or resume

Open **Scripts/Play Demo 0.2.cmd** in the staged checkout. Select an empty slot with Up or Down, type a name, choose difficulty with Left or Right and cloth with Tab. Press Enter to commit the permanent Unbound Void bond. F12 continues the selected character. F11 restores a manual record. For a completely new profile, run `./Scripts/Play02.ps1 -Fresh`. No deletion or conversion of previous profiles.

Left click to walk, wheel to zoom and Space to dodge towards the cursor. E lifts the rye, starts conversations, takes offerings, faces the stag and claims the conduit. Aim at a creature or the violet knot and use right mouse once taught. Tab opens spells and binding controls. I opens the pack, Q toggles the conduit, H and M use draughts. J toggles hints, K reduces flashes, F9 shows local diagnostics and F10 saves in safety. Esc cancels an active interaction or panel first, then pauses. Enter retries after defeat.

The launcher defaults to 75% TSR with the desktop-sized borderless window and 120 FPS cap. `-Native` requests 100%, `-Light` selects 58% with reduced quality. Local launch profiles live under Saved/Demo-0.2/Profiles/Player-<GUID>. The story uses Saved/EldermereDemo02 under that profile. v0.1.1, M8, archive and practice state are separate. Retain all of them. Automatic continuation uses the latest *created profile*, then the selected slot.

## Route and sight lines

Nine playable areas connect through 3 m openings in **/Game/Crypt02/L_BriarhavenCrypt**. Seven are on the critical path. Connecting tunnels, steps and the exterior landscape are excluded from that count. The seal gates the gallery. A separate portcullis secures the ascent.

```text
                                   4 Ossuary
                                       |
2 Whisper chamber ----------- 3 Catacombs --------- 5 Ritual hall --- 7 Funeral gallery --- 8 Vigil --- stairs --- 9 Daylight
       |                                               |
1 Breach                                           6 Side vault
```

| Area | Function, checkpoint or interaction | Camera and composition |
|---|---|---|
| 1 Breach | Fall checkpoint with reduced HP and full mana. Leave the collapse on foot. | Broken wall tops and a cool pool of light frame the rubble. |
| 2 Whisper chamber | Approach the voice and use E for the single learned Void Bolt. | A brass burial motif, memorial lights and an open arch orient the player. |
| 3 Catacombs | First weakened Tarn, then a save on clearance. | Benchmark at (-45, 0) m. Piers for cover, urn recesses and warm light against a cold centre. Compare camera arms 800, 1540 and 2150 cm. |
| 4 Ossuary | Optional northern branch, six coins and a health draught. | Follow the intact lamps to the offering behind rows of urns. |
| 5 Ritual hall | Aim Void Bolt at the violet seal. Missing is recoverable. | Flanking piers leave a clear approach. |
| 6 Side vault | Optional southern branch, inscribed lid and mana phial. Each side-room claim saves independently. | Follow the roots and candlelight. |
| 7 Funeral gallery | Defeat both enemies to secure the approach. | A longer nave with broken supports and separate approach angles. |
| 8 Vigil | E renews the safe checkpoint before the arena locks. One continuous phase. Confirmed defeat saves entitlement and Void Hunger together. E claims exactly once. | Broad patterned floor keeps charge, sweep, stomp and rupture warnings visible. |
| 9 Daylight | Climb the ramp under the stairs. Confirmed escape opens four slots, corruption and future co-op eligibility. | An elevated arcade opens into cool light and leads to the Valemere road. |

[Map plan](../Scripts/CryptMap.py) uses hand-set bounds and placements. Seeded wear and rubble never generate a layout at runtime. Dynamic Recast covers the walkable surfaces, raised exit and optional routes. Collision boxes back walls, tombs and piers. Foreground occluders are flagged for the existing sight fade. Non-interactive cutaway rocks and market props have no navigation footprint. Return outside by normal level travel. Settlement still shares the study landscape with the start.

## Build and reproduce

Use a short Windows checkout with UE 5.9 and the character template resources. [Build prerequisites](../README.md). The assets are committed. No Blender re-export is needed.

```powershell
./Scripts/PrepareRig.ps1 -Engine F:/EpicGames/UE_5.9
./Scripts/Build.ps1 -Package -Valemere
./Scripts/DemoTest.ps1 -Name FinalRoute
./Scripts/DemoTest.ps1 -Name FinalRecovery -Recovery
./Scripts/DemoTest.ps1 -Name FinalViews -Capture -FixedCapture -Scale 75
./Scripts/DemoTest.ps1 -Name Native02 -Measure -Scale 100
./Scripts/DemoTest.ps1 -Name TSR02 -Measure -Scale 75
./Scripts/Stage02.ps1 -WindowsPackage ./Saved/BriarhavenBuild/Windows
```

Stage once. The copy verifies SHA-256 of every file and refuses to replace an existing release. These tests create distinct Route profiles. Keep measurement sequential and separate from screenshot capture. See [practice regression commands](../README.md#test-the-staged-game). The package also contains L_ArcaneTestingGrounds and L_ValemereStudy. The default executable alone opens practice.

## Evidence and limits · 28 December 2026

- **V01, V02** · Packaged FinalRoute reached the resident with 17 validated autosaves. Both optional rooms, the sealed door, gallery, arena, ramp and external walk used gameplay routing. The route driver chooses targets and issues actions programmatically. Verify manual wayfinding separately.
- **V03** · FinalViews passed, including 34 required 3440 × 1440 PNGs from the packaged game. The 40 Hz simulation step makes shot timing repeatable. It has no bearing on FPS. The far view exposed a flat underlay, then a blue void, before the final layered stone and shadow pass. The normal and near views show the costume, candles, pillars, floor wear and inlay. The Void Bolt frame includes the notices from automated binding and reduced-flash tests. Visual acceptance is pending.
- **V04, D01** · Win64 Development editor and game compiled. Three maps cooked and staged. Final cook reported zero errors and zero warnings. UBT separately warned about MSVC 14.52 and the installed Fab plugin dependency declaration. The practice traversal, action, cast, bond, key restart, Valemere trail and detail checks all passed on the same code before the last crypt-only fog and rock change.
- **D02–D05** · Passed automated creation, story sequence, travel, pre-grant lockout, slot restrictions, miss accounting, hit recovery, enemy clear, optional loot and seal retry checks. Existing generator ledger and combat rules retained. No new balancing sweep. The driver visits both optional branches and does not cover every possible skip or backtrack.
- **D06–D08** · Passed four stag patterns, arena closure, rejection of combat save and swap, victory without refill, passive and reward entitlement, one claim, equipment revocation and re-equipping. No new permanent spells. Manual review of attack readability, potion use and extreme animation poses remains open.
- **D09** · FinalRecovery passed with 19 validated autosaves, alternate character and independent manual snapshot. Tested cinematic and live encounter reload, full resources on retry, manual checkpoint isolation, no boss respawn after victory, unclaimed recovery, duplicate prevention, bad newest file fallback, pending and incompatible record preservation. Synthetic interruption and file fixtures only. No hard power loss or disk exhaustion test.
- **D10–D11** · Passed the surface unlock, temporary rune access, four slots, landscape traversal and resident interaction. The eligibility record opens no network session.
- **D12, V06** · Automated controls and assistance checks passed, including pause freeze and resume, the shared mana limit, slower combat regeneration, reserved input, restoring the slot binding, hints and reduced effects. See timings below. Human assessment of cues, brightness, subtitles, performance hitches and full mouse interaction remains open.
- **V05** · Five editable Blender files, 94 FBX exports, 99 Unreal assets and a dedicated map added. See the [registry](AssetRegistry.md). No internal benchmark image, engine template package, saved game or packaged executable in Git.

## Presentation still under review

- The historical scene is a symbolic isometric vignette over the study village. The chapter device and subtitles carry the history. There is no bespoke Everlight destruction sequence, recorded narration, finished dialogue sound or facial performance.
- The Farmer, neighbour, stranger and resident use original rigid costume sections following a hidden UE animation driver. Watch shoulder seams, collars, fixed hands and feet. Robbery reactions use staged poses. The breakdown uses moving rock sections and a concealed travel cut over existing ground. No full terrain fracture.
- The Tarn retains existing motion. The stag has authored clips but the in-place charge can slide. Inspect body contact, damage feedback and fixed-cost effects with reduced flashes. Primitive light cores, flat HUD panels and telegraph shapes are still provisional.
- Repeated stone and lamp modules, angular rock strata, the fade at room edges and the stair transition merit an art pass. The first settlement uses awnings, lanterns, provisions and a resident on the same study terrain. Its identity and final geography are open.
- No additional bonds, dungeons, spells, campaign systems or multiplayer work. Stage 7 remains on hold.

## Profiling method

Windows 11, Ryzen 7 5700X, RTX 5060, 32 GB, UE 5.9 Development, D3D12. Offscreen 3440 × 1440, TSR at 100% or 75%, shadows/textures/effects 3, no sound, motion blur, dynamic resolution, VSync or cap. No screenshots or CSV trace during measurement. Aggregate samples exclude opening locks and settlement dwell, with a 1.5 s map warm-up. Section counters group the woodland with the ambush, and the quiet crypt with the ritual, threshold and exit. Game, render and GPU times overlap. Render includes waits. Measurements are spot checks on this PC, with no claim about first-launch loads or all hardware.

Each cell compares the [v0.1.1 measurements](Stabilisation011.md) with the corresponding v0.2 section. Similar settings, different room geometry, camera path, background load and time spent in each section. The old route was shorter. These figures cannot isolate the cost of individual visual changes.

| Run | Frames | FPS | Mean ms | P95 ms | P99 ms | Worst ms | Late frames | Other 3D engine samples |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Clean011100 | 6499 | 109.55 | 9.13 | 10.66 | 11.12 | 22.65 | 7 | 1% |
| Native02 | 9008 | 102.50 | 9.76 | 11.34 | 11.98 | 46.52 | 11 | 6–11% |
| StableTSR75 | 9881 | 166.96 | 5.99 | 7.14 | 7.58 | 22.00 | 2 | 1–2% |
| TSR02 | 13620 | 156.24 | 6.40 | 7.92 | 8.64 | 35.26 | 9 | 6–15% |

### Native · v0.1.1 → v0.2

| Area | FPS | Mean ms | P95 ms | Game ms | Render ms | GPU ms | Draws |
|---|---:|---:|---:|---:|---:|---:|---:|
| Creation | 99.42 → 96.50 | 10.06 → 10.36 | 10.83 → 11.54 | 1.63 → 1.84 | 10.06 → 10.36 | 9.30 → 9.56 | 662 → 724 |
| Village | 97.82 → 94.42 | 10.22 → 10.59 | 11.04 → 11.88 | 1.74 → 2.13 | 10.25 → 10.63 | 9.55 → 9.87 | 748 → 864 |
| Woodland | 100.92 → 97.25 | 9.91 → 10.28 | 10.77 → 11.62 | 1.65 → 1.95 | 9.91 → 10.28 | 9.19 → 9.50 | 576 → 728 |
| Crypt | 117.56 → 106.20 | 8.51 → 9.42 | 9.25 → 10.78 | 1.59 → 1.94 | 8.52 → 9.42 | 7.81 → 8.68 | 237 → 255 |
| Combat | 115.48 → 106.92 | 8.66 → 9.35 | 9.35 → 10.58 | 1.66 → 2.04 | 8.67 → 9.36 | 7.95 → 8.61 | 245 → 263 |
| Stag | 116.45 → 101.53 | 8.59 → 9.85 | 9.36 → 11.00 | 1.54 → 1.76 | 8.59 → 9.85 | 7.86 → 9.06 | 272 → 260 |
| Countryside | 99.03 → 95.46 | 10.10 → 10.48 | 10.93 → 11.82 | 1.61 → 1.92 | 10.10 → 10.47 | 9.38 → 9.70 | 535 → 621 |
| Settlement | 96.08 → 92.21 | 10.41 → 10.84 | 11.05 → 11.96 | 1.52 → 1.85 | 10.41 → 10.84 | 9.70 → 10.07 | 756 → 886 |

### 75% TSR · v0.1.1 → v0.2

| Area | FPS | Mean ms | P95 ms | Game ms | Render ms | GPU ms | Draws |
|---|---:|---:|---:|---:|---:|---:|---:|
| Creation | 153.34 → 147.74 | 6.52 → 6.77 | 7.31 → 8.16 | 1.57 → 1.70 | 6.52 → 6.77 | 6.08 → 6.27 | 665 → 727 |
| Village | 150.11 → 142.61 | 6.66 → 7.01 | 7.52 → 8.46 | 1.82 → 2.10 | 6.67 → 7.02 | 6.22 → 6.50 | 747 → 863 |
| Woodland | 154.71 → 147.95 | 6.46 → 6.76 | 7.32 → 8.19 | 1.67 → 1.90 | 6.46 → 6.75 | 6.00 → 6.23 | 574 → 727 |
| Crypt | 178.60 → 162.02 | 5.60 → 6.17 | 6.34 → 7.59 | 1.56 → 1.91 | 5.60 → 6.17 | 4.90 → 5.40 | 237 → 254 |
| Combat | 174.52 → 161.70 | 5.73 → 6.18 | 6.42 → 7.63 | 1.68 → 2.02 | 5.73 → 6.18 | 5.01 → 5.38 | 246 → 262 |
| Stag | 177.01 → 155.58 | 5.65 → 6.43 | 6.36 → 7.75 | 1.49 → 1.71 | 5.65 → 6.43 | 4.98 → 5.63 | 272 → 259 |
| Countryside | 151.96 → 145.95 | 6.58 → 6.85 | 7.36 → 8.14 | 1.66 → 2.01 | 6.58 → 6.85 | 6.12 → 6.34 | 536 → 621 |
| Settlement | 145.89 → 137.37 | 6.85 → 7.28 | 7.57 → 8.51 | 1.67 → 1.88 | 6.85 → 7.28 | 6.38 → 6.73 | 756 → 886 |

Both measured runs reached the resident and passed 17 autosave checks. The slowest section was settlement, with native GPU time 10.07 ms against 1.85 ms game time. Moving from 100% to 75% reduced that GPU time to 6.73 ms. The rise from 756 to 886 draws there is consistent with additional visible components. The revised crypt averaged 255 native draws and 1.05M primitives compared with 237 draws and 1.51M in the earlier study. The largest native mean regression by section was the stag at +1.26 ms despite a lower draw count. Lighting, effects and screen coverage remain candidates for a GPU capture. The data does not distinguish their costs. All eight averages exceeded 60 FPS. The 46.52 ms and 35.26 ms spikes remain unexplained. Background 3D load was sampled, with no apps closed. Repeat on a quiet desktop before attributing the entire change to content.

## Local review

Open Saved/Demo-0.2/Review/DemoReview.html after staging and running [the gallery collector](../Scripts/Review02.ps1) with the captured folder and timing transcripts. The first three images compare the same camera centre at three distances. Select each to see full resolution. Captures and logs remain outside Git. [Command history](DevelopmentLog.md).
