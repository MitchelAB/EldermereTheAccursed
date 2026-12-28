# Eldermere The Accursed · v0.1.1 playtest

This Windows Development release covers the M8 Farmer and Unbound Void route only. It stops at the first resident. Dialogue, costume, mannequin characters, the stag stand-in and the reused crypt are provisional.

## Start and resume

Open **Scripts → Play Demo 0.1.1.cmd**. The first run creates a new profile. Select an empty slot with Up or Down, type a name using letters, optionally use Left or Right for difficulty and Tab for cloth, then press Enter. The same launcher reuses the most recently created v0.1.1 profile. F12 continues its selected autosave. F11 opens its latest manual save. Neither action deletes the other stream.

For a new set of three slots, run `& './Scripts/Play Demo 0.1.1.cmd' -Fresh` from the repository in PowerShell. Prior profiles stay under `Saved/Demo-0.1.1/Profiles/Player-*/Saved/EldermereDemo`. The original **Play Demo.cmd** still points at the M8 install and Saved/DemoPlayer. Never use that install as a staging directory. Run one game per profile.

- Left click ground to move. Scroll to zoom. Point and press Space to dodge. Follow the gold distance marker and press E near the byre and the traveller. Lead the traveller into the wood and run to the clearing after the attack.
- In the crypt, E grants Void Bolt. Aim at a creature and press right mouse to cast. Approach the seal from the west with an unobstructed shot. The west steps also lead to an optional cache. Clear both guardians and approach the eastern marker to challenge the stag. Avoid gold warnings. H and M use draughts.
- After victory press E to claim the conduit. I opens the pack and Q changes equipment. Leave by the west steps. Follow the road to the resident and press E. Tab opens the spell book after the first grant. Click a control on the right and press the replacement key. Escape cancels binding or closes a panel before pausing.
- F10 saves outside combat and cinematics. Enter after defeat retries the checkpoint with full resources. Esc pauses and provides the character menu. Leaving discards unsaved actions. J toggles hints and K reduces flashes after creation. These are session settings. Bright surfaces and scene transitions remain.
- F9 shows local map, milestone, smoothed frame timing and last record issue during play. Capture the screen with the objective visible and note what you pressed when reporting an issue. Local logs are under the profile’s Saved/Logs. No reporting service is used.
- Default output is 3440 × 1440 borderless, 75% TSR, 120 FPS cap. `-Native` selects 100% input. `-Light` retains the old reduced-load preset. `-FullHistory` restores the engine preset’s original TSR history for comparison. The pause options also switch between 75% and native input.

## Build in an isolated checkout

Follow [the prerequisites](../README.md#build-from-a-fresh-checkout) with UE 5.9. Use separate build and play directories so a new cook never overwrites an existing package.

```powershell
# In the clean build checkout
./Scripts/PrepareRig.ps1
./Scripts/Build.ps1 -Package -Valemere
./Scripts/DemoTest.ps1 -Name StableRoute
./Scripts/DemoTest.ps1 -Name StableRecovery -Recovery
./Scripts/DemoTest.ps1 -Name After75 -Measure -Scale 75
./Scripts/DemoTest.ps1 -Name After100 -Measure -Scale 100
./Scripts/DemoTest.ps1 -Name StableCapture -Capture -Scale 75
# In the play checkout, substituting the build checkout directory
./Scripts/Stage011.ps1 -WindowsPackage '<build checkout>/Saved/ValemereBuild/Windows'
```

Stage011 checks every copied file with SHA-256 before publishing Windows and SHA256.txt under Saved/Demo-0.1.1. It refuses an existing release directory. Automated runs use disposable Route-* profiles. A staged package can be tested with `-WindowsPackage` on DemoTest. Logs and screenshots remain local and outside Git.

## What changed

- Fixed the retry source. An active manual timeline can no longer silently jump to a later autosave on retry. Selection now identifies the occupied slot, backup, damaged record or newer format. Loading checks non-finite resources, entitlement and inventory consistency and identity mismatches. The ELD1 format and immutable generations are unchanged.
- The traveller follows sampled player footsteps around turns and faces horizontally on slopes. Returning from an interrupted escort restores the companion. This still uses a lightweight follower, without independent path planning or full crowd collision.
- The scaled guardian and stag had inherited a 90 cm mesh origin offset, burying their feet by 16.2 and 37.8 cm. The adjusted offset preserves the floor plane. The existing attack clip now starts near contact, in the final 0.42 seconds of the stag warning. Spent creatures no longer intercept pointer picks. The fall still uses the prototype mesh animation.
- The cinematic camera offset now participates in obstruction checks. Stationary sight checks stop after fades settle. The objective projection caches its ground hit. Locomotion avoids copying a full skeleton into the gesture mesh every frame. Dead units stop thinking, and their mesh tick stops after the death clip. Reduced flashes omit projectile lights, bursts and hit lighting and dim the projectile material.
- New contextual hints show movement, activation, actual bound cast input, optional altar and pause/save controls. The pre-grant bar shows interaction, and the key menu explains its unlock. Invalid spell swaps give feedback. Entering a scene closes the pack and grimoire. Leaving the pause panel for character selection warns of unsaved progress.
- The history change is confined to the standalone story. It retains TSR, the display resolution, the selected input scale, effects and shadow presets. Film detail, especially thin foliage in motion, can be less stable than at 200% history. Check that trade-off in motion with the optional comparison flag.

## Scope and source record

- M8 baseline `5f38c5f200526e43544b5ea59e87eb598d7417c6`. Reproducible section profiler `22e205d039fc7652a9a1f7783ab6471cc33fb12b` adds test-only sampling and dwell time. The playtest executable comes from `d17b7d238d2d17a9a354190642ad87ba2789637f`. No changed Unreal assets, campaign content, balance values or project templates.
- Scripts changed in DemoTest.ps1, Play011.ps1, Play Demo 0.1.1.cmd and Stage011.ps1. Module changes in EldermereTheAccursed.Build.cs, Arcana.cpp, CastingBar.cpp, DemoJourney.cpp/.h, Grounds.cpp/.h, JourneyCheck.cpp, JourneyCombat.cpp, JourneyOpening.cpp, JourneySave.cpp, JourneyStag.cpp, JourneySurface.cpp, RangeMenu.cpp and SpellEffects.cpp. Documentation in README, Demo, Roadmap, DevelopmentLog and this report. See `git diff --name-only 5f38c5f..d17b7d2` for file paths.
- The first-person archive remains at `baed84a8920b0d2df394eca23cc3c3681b7e2a3f`. No migration or edits to the design packages. Further development awaits playtest feedback.

## Verification and remaining limits

Editor and Win64 Development both compiled against UE 5.9. UAT completed the full two-map cook and Windows package, with zero cook warnings or errors. UBT noted the newer-than-preferred MSVC 14.52 toolchain and the installed Fab plugin's dependency warning. Testing used the packaged game with offscreen input automation. This is not a human sign-off.

| Check | Evidence | Limit |
|---|---|---|
| D01 | Built both targets, cooked both maps and staged the Windows package from the isolated M8 worktree. | Original install and first-person archive retained. |
| D02–D05 | StableRoute completed the Farmer, opening, escort, flight, fall, grant, live targets, optional cache, miss and seal retry. Escaped with the expected loadout. | Script drives destinations and marks through game code. Free exploration and arbitrary detours still need human coverage. |
| D06–D08 | Stag exercised all four patterns. The unclaimed 205 XP victory reloaded without a live boss. E twice produced one reward. Equipping before escape and revoking and re-equipping after escape were checked. | Placeholder stag and attack animation. No human difficulty or timing sign-off. |
| D09 | StableRoute passed with 16 auto generations. StableRecovery passed with 18, plus a separate Threshold manual record, an independent new character and a reserved future-format slot. Tested interruptions of Dawn, ambush, fall and live boss, death at stage 13, full resource retry with the prior inventory, stale pending file, corrupt newest fallback, future file preservation and invalid entitlement. F11 returned to 85 XP and a retry stayed on that timeline. Slot 3 created Elm with separate identity and difficulty. Slot 1 F12 restored Ash with 205 XP, 21 gold and rune access. | Automated interruption by in-process map reload and bad-file injection. No operating-system power cut, simultaneous writes, disk exhaustion or hardware-failure simulation. |
| D10–D11 | Four-slot gating and spell access checks, countryside landmarks and resident interaction completed. | No subsequent campaign, multiplayer or extra spells in scope. |
| D12 | Packaged route, projected first enemy pick, dodge, cast, E interactions, pause clock freeze and resume, J and K toggles and middle mouse binding persistence through config reload, reserved E rejection and original binding restoration. The recovery run kept reduced flashes on during combat. | The driver sets the binding row directly and uses game functions for most movement and aiming. It cannot certify physical mouse and keyboard ergonomics, photosensitivity, subtitle reading speed, camera comfort or every display format. |

All seven packaged practice regressions passed (V011Walk, V011Action, V011Cast, V011Bond, V011Restart, V011Trail, V011Details). Follow the [README practice checks](../README.md#test-the-staged-game) with V011 as the log prefix. Walk rendered at 860 × 360, 50% scale, the other six ran headless. The isolated test harness started with a new worktree. Only the dedicated key persistence pair shares a practice directory.

For an A/B repeat, build profiling commit 22e205d separately and pass its staged Windows path to the current DemoTest.ps1 using `-WindowsPackage`. Use `-Measure -Scale 75` and `-Measure -Scale 100` once per package using the log names below. The v0.1.1 package used the default build path. The historic trace flag is excluded from the final test commands.

Stage011 verified 41 files. The Windows launcher started the interactive build with -Fresh, confirmed a responding process and logged L_ValemereStudy stage 0. The separate StableCapture pass exited 0 with 19 PNGs at 3440 × 1440 at 75% TSR. Static captures showed legible subtitles on dark backing and the labelled creation slots, escort objective and contextual controls without text collisions. The seal capture includes a temporary reserved-key notification from the automated bind test. The first enemy remains dark against the crypt floor. Check legibility while moving, waypoint clarity on detours, the placeholder fall, antler contact timing, and the west steps during the human run.

## Comparable performance runs

Windows 11, Ryzen 7 5700X, RTX 5060 8 GB, 32 GB RAM. Windows Development, D3D12, 3440 × 1440 output, scalability 3 for shadows, textures and effects, TSR at 75% or 100% scene resolution. Offscreen, sound, motion blur, dynamic resolution, VSync, frame cap, CSV and screenshots off for the comparison. Each run had a fresh profile. No applications were closed by the developer. Other load is sampled aggregate Windows 3D engine use outside the game at roughly 8.5 second intervals. It can miss bursts. Runs below are individual measurements, not a guarantee on other hardware or under concurrent gaming.

| Run | FPS | Mean ms | P95 ms | P99 ms | Worst ms | Over 16.67 ms | Other load |
|---|---:|---:|---:|---:|---:|---:|---:|
| M8TSR75 | 130.25 | 7.68 | 8.86 | 9.33 | 22.68 | 4 / 7766 | 1–1% |
| StableTSR75 | 166.96 | 5.99 | 7.14 | 7.58 | 22.00 | 2 / 9881 | 1–2% |
| CleanM8100 | 91.76 | 10.90 | 12.43 | 12.86 | 23.16 | 8 / 5505 | 1–3% |
| Clean011100 | 109.55 | 9.13 | 10.66 | 11.12 | 22.65 | 7 / 6499 | 1–1% |

The route aggregate uses M8's original frame interval method. It includes saves during play and excludes locked sequences, creation, settlement and the first 1.5 s of each world. The section breakdown includes creation, awakening and settlement, excludes transitions and reports the earlier and later measurements side by side. All sections share the same profiling code. Render-thread elapsed time includes waits and can track the GPU. Do not add these overlapping columns. Frame intervals are not end-to-end input latency.

### M8 → v0.1.1 at 75% TSR

| Area | FPS | Mean ms | P95 ms | Game ms | Render ms | GPU ms | Draws |
|---|---:|---:|---:|---:|---:|---:|---:|
| Creation | 121.01 → 153.34 | 8.26 → 6.52 | 9.20 → 7.31 | 1.80 → 1.57 | 8.26 → 6.52 | 7.83 → 6.08 | 667 → 665 |
| Village | 119.72 → 150.11 | 8.35 → 6.66 | 9.10 → 7.52 | 1.76 → 1.82 | 8.37 → 6.67 | 7.93 → 6.22 | 747 → 747 |
| Woodland | 122.72 → 154.71 | 8.15 → 6.46 | 9.02 → 7.32 | 1.70 → 1.67 | 8.15 → 6.46 | 7.69 → 6.00 | 574 → 574 |
| Crypt | 137.53 → 178.60 | 7.27 → 5.60 | 8.03 → 6.34 | 1.66 → 1.56 | 7.28 → 5.60 | 6.65 → 4.90 | 237 → 237 |
| Combat | 135.86 → 174.52 | 7.36 → 5.73 | 8.12 → 6.42 | 1.82 → 1.68 | 7.37 → 5.73 | 6.80 → 5.01 | 246 → 246 |
| Stag | 137.30 → 177.01 | 7.28 → 5.65 | 8.06 → 6.36 | 1.66 → 1.49 | 7.28 → 5.65 | 6.79 → 4.98 | 272 → 272 |
| Countryside | 119.47 → 151.96 | 8.37 → 6.58 | 9.15 → 7.36 | 1.84 → 1.66 | 8.37 → 6.58 | 7.89 → 6.12 | 538 → 536 |
| Settlement | 116.19 → 145.89 | 8.61 → 6.85 | 9.29 → 7.57 | 1.75 → 1.67 | 8.61 → 6.85 | 8.14 → 6.38 | 756 → 756 |

### M8 → v0.1.1 at native input

| Area | FPS | Mean ms | P95 ms | Game ms | Render ms | GPU ms | Draws |
|---|---:|---:|---:|---:|---:|---:|---:|
| Creation | 85.44 → 99.42 | 11.70 → 10.06 | 12.57 → 10.83 | 1.66 → 1.63 | 11.70 → 10.06 | 10.98 → 9.30 | 663 → 662 |
| Village | 83.42 → 97.82 | 11.99 → 10.22 | 12.81 → 11.04 | 1.79 → 1.74 | 12.01 → 10.25 | 11.29 → 9.55 | 747 → 748 |
| Woodland | 85.83 → 100.92 | 11.65 → 9.91 | 12.55 → 10.77 | 1.68 → 1.65 | 11.65 → 9.91 | 10.94 → 9.19 | 575 → 576 |
| Crypt | 97.54 → 117.56 | 10.25 → 8.51 | 11.02 → 9.25 | 1.65 → 1.59 | 10.26 → 8.52 | 9.57 → 7.81 | 237 → 237 |
| Combat | 96.11 → 115.48 | 10.41 → 8.66 | 11.26 → 9.35 | 1.81 → 1.66 | 10.42 → 8.67 | 9.70 → 7.95 | 246 → 245 |
| Stag | 96.65 → 116.45 | 10.35 → 8.59 | 11.15 → 9.36 | 1.66 → 1.54 | 10.35 → 8.59 | 9.64 → 7.86 | 272 → 272 |
| Countryside | 84.30 → 99.03 | 11.86 → 10.10 | 12.65 → 10.93 | 1.65 → 1.61 | 11.86 → 10.10 | 11.15 → 9.38 | 538 → 535 |
| Settlement | 82.23 → 96.08 | 12.16 → 10.41 | 12.95 → 11.05 | 1.65 → 1.52 | 12.16 → 10.41 | 11.46 → 9.70 | 756 → 756 |

### Investigation

The earlier [combat study](Prototype.md) reported 81.86 FPS native and 113.88 at 75%. [Valemere](Valemere.md) recorded 71.39 and 96.91. Their routes and effects differ from this one. The original M8 report's native and TSR figures were 17.12 and 58.58. In this pass, the **same M8 code** under heavy concurrent GPU use measured 15.48 FPS native (64.59 ms mean, 88.20 P95) and 16.48 at 75% (60.68 ms mean, 83.21 P95). Other 3D samples ranged from 42 to 82%. At low external load M8 itself exceeds 60 FPS. External contention explains much of the reproducible difference. Prior sessions did not capture enough competing-load data for exact attribution.

Separate 420-frame GPU CSV probes sampled rows 55–405 at 75%. Loaded M8 spanned part of the opening as well as creation. With low competing load both samples were in creation. The local memory budget reported by the CSV increased from about 1,860 to 7,127 MB. M8's TSR pass fell from 48.25 ms under contention to 3.18 ms at low load. At low load v0.1.1 took 1.57 ms there, reducing total GPU time in this sample from 7.66 to 6.06 ms. RHI listed a colour history texture at 309.06 MB before and 80.63 MB after, metadata at 77.63 and 20.25 MB. These are individual resource sizes, not total working set savings.

Shadow depths measured 0.88 → 0.89 ms, lights 0.55 → 0.55, opaque base pass 0.60 → 0.61, fog 0.08 → 0.08 and SSAO 0.55 → 0.56. A static opening with no flying spells still exhibited the slowdown. No material or lighting simplifications were justified. The section probes counted draw calls, sight fades, encounter units and active shots. The existing masked fade, shadowless local lights and bounded Niagara bursts remain. No isolated per-material, translucency, particle or skeletal GPU timing is claimed.

**Trace limitation.** Before75, CleanM875 and Clean01175 with Unreal's optional CSV GPU flags completed gameplay and wrote profiling data but failed the process-exit check. Both clean traces returned 777003 after the shutdown log. UE 5.9 identifies that code as CrashReporterCrashed. The original loaded run did not print its numeric exit code. No underlying exception was established. These are diagnostic samples only. The optional trace flags were removed from the runner and never used by the launcher. All four comparative runs above require exit 0 and independent save checks. Retest separately before using engine CSV tracing again.
