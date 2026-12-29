# Beyond the Crypt • Windows test record

29 December 2026 · [Play guide](Beyond.md) · [Reviewer map](CrossingLayout.svg) · [Private release sizes and SHA-256](PrivatePlaytests03.md)

## Packaging

Windows 11, UE 5.9, Development Win64, VS 18 Community, SDK 10.0.26100. MSVC 14.52.37032 still triggers Unreal's newer-than-preferred compiler warning. The package needs its matching cooked assets. From the solo worktree, set $UE to your UE 5.9 installation folder and choose a new output directory for every preserved release.

```powershell
& "$UE/Engine/Build/BatchFiles/Build.bat" EldermereTheAccursed Win64 Development "-Project=$PWD/EldermereTheAccursed.uproject" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=4
& "$UE/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$PWD/EldermereTheAccursed.uproject" -platform=Win64 -clientconfig=Development -nocompile -nocompileeditor -skipbuildeditor -skipbuild -nop4 -unattended -cook "-stagingdirectory=$PWD/Saved/BeyondBuild" "-map=/Game/Valemere/L_ValemereStudy+/Game/Crypt02/L_BriarhavenCrypt" -stage -pak -compressed -NoDebugInfo -utf8output
```

This assumes the matching editor and compiled tools are available. Content/config cook and stage succeeded in 72 s. Subsequent C++-only changes use the same data with a freshly built inner executable. The development PC's launcher expects Saved/Demo-0.3/Windows. Previous outputs were kept separate. No local player folder is part of this release.

## Reproduction

Use the following from the populated solo worktree with the builds at the paths above. Delete no profiles. For a copy/import probe, supply one known good settled v0.2.3 QA autosave from the corresponding bond, with the robe worn. The driver uses new Route folders and the packaged executable. The visual run advances at a fixed simulation step. The timing run uses real elapsed time.

```powershell
./Scripts/CrossingCheck.ps1 -Name VoidG -Rotation
./Scripts/CrossingCheck.ps1 -Name BloodG -Rotation -Crimson
./Scripts/CrossingCheck.ps1 -Name LegacyG -Crimson -Soul -CopySlot $qaSave
./Scripts/CrossingCheck.ps1 -Name Ultra03 -Capture -Width 3440 -Height 1440
./Scripts/CrossingCheck.ps1 -Name Time03 -Measure -Crimson -Width 3440 -Height 1440
$pkg="$PWD/Saved/BeyondBuild/Windows"
./Scripts/DemoTest.ps1 -Name RecoveryV -Recovery -WindowsPackage $pkg
./Scripts/DemoTest.ps1 -Name RecoveryC -Recovery -Crimson -WindowsPackage $pkg
./Scripts/DemoTest.ps1 -Name ValleyAxes -LongMarch -Crimson -WindowsPackage $pkg
./Scripts/DemoTest.ps1 -Name MarchFinal03 -March -Measure -Crimson -WindowsPackage $pkg
```

## Observations

- RecoveryV and RecoveryC passed with 22 consistent autosaves each, retry, manual history, separate character slots, preservation of unsupported records and arrival at the resident. The launcher import/resume/fresh logic also passed a temporary-root copy test with process creation stubbed.
- ValleyAxes passed the Crimson extended traversal with 24 consistent autosaves. The driver issued 208 orders across 4,040.7 m of simulated travel, crossed the bridge, saved and loaded away from the village and returned. 6,064 of 6,200 navigation samples were reachable. This includes intentionally blocked or off-road samples and is not proof of universal reachability. At the end 30 tiles were resident. This was headless, not a frame-rate measurement.
- Ultra03 passed the complete rendered Void route with UI and map captures. ViewB passed the earlier 1920 × 1080 Crimson route. Other runs used NullRHI except explicit timing or captures. QA can force a predictable offer at eligible sites. Ordinary campaigns retain random gating. The rotation test advances a disposable cooldown only after verifying its saved state.
- Earlier defects included a long-distance test movement order outside the movement limit, illegible capture timing for the journal and a double notification. Short road legs, separate capture frames and suppression of repeated banners address them. A harness step collision introduced during capture refinement was caught by the route assertions.

VoidG and BloodG passed with the final staged binary. Each ran creation through the introduction, postponed and accepted the quest, bought and sold a draught with confirmation, rejected early learning, defeated the cart beasts with the starter, turned in the quest, equipped the ring and verified access when toggling the conduit. The camp registered one native secondary hit per route. After reload the accelerated cooldown led to the shrine, a starter-only victory, 366 XP and two event wins. The pre-quest manual history restored 205 XP and no road rewards. Returning to autosave restored both wins, learned spell and worn ring. LegacyG used a copy from ExtractCrimson, chose permanent Soul Strike and passed without changing the original. These checks do not cover every gear sale or seeded visit.

## Performance

Time03 was one uncapped offscreen Crimson run on the RTX 5060 at 3440 × 1440, 75% TSR, dynamic resolution, VSync, audio and motion blur off. Release launcher cap 120. These samples are from the gameplay integration revision before final presentation and ambience changes. Excludes opening locks, early warmup and most transitions. Historical comparison from [v0.2.3](Playtest023.md), similar settings, different sessions and scene windows. Do not infer an optimisation percentage.

| Window | Frames | Mean FPS | Mean ms | p95 ms | Game ms | GPU ms | Prior FPS where comparable |
|---|---:|---:|---:|---:|---:|---:|---:|
| Village | 2298 | 149.34 | 6.70 | 7.24 | 1.73 | 6.20 | 133.67 |
| Crypt | 13655 | 168.42 | 5.94 | 6.55 | 1.56 | 5.29 | 157.75 |
| Exit | 1212 | 148.93 | 6.71 | 7.33 | 2.06 | 5.94 | 142.07 |
| Market | 2666 | 150.05 | 6.66 | 7.35 | 2.41 | 5.95 | 140.94 |
| Roads | 5870 | 153.69 | 6.51 | 7.19 | 2.27 | 5.71 | — |
| Services | 202 | 148.43 | 6.74 | 7.45 | 1.85 | 6.31 | — |
| Fights | 1219 | 155.40 | 6.43 | 7.09 | 2.26 | 5.62 | — |

An earlier 183 ms outlier recurred immediately after the paused atlas probe (183.7 ms wall gap, game 0.91 ms, GPU 5.77 ms). This matches the scripted pause duration. A 303.7 ms pause occurred on the new atlas check. Neither establishes an ordinary rendering stall. Real CPU hitches remain when multiple test actions flush saves together (54.8 and 65.3 ms) and on level travel/reload (460.7 and 495.6 ms). Retained transactional writes. No claim of hitch-free performance or a native-resolution result.

## Road comparison and delivery

MarchFinal03 · 3440 × 1440, 75% TSR, offscreen and uncapped. The 410 m return trip over the bridge averaged 152.21 FPS, 6.57 ms mean, 7.54 ms p95 and 38.51 ms worst. The earlier run averaged 164.61 FPS. These separate sessions had different background loads. MarchTiming on the earlier terrain recorded 6.08 ms mean, 7.16 ms p95, 34.49 ms worst and 1,525 MB peak process memory. The newer run recorded 14,117 frames, no frames over 50 ms in that window and 1,603 MB peak. Other 3D engine readings ranged from 0 to 5% in 27 samples. Some headless checks overlapped the beginning of the run. The bridge pass used the full cook before the last text/capture edits. The later CrimsonGallery run used the final executable with -CopySlot, -Crimson -Capture -Width 3440 -Height 1440. It passed and provided the captures for Saved/Demo-0.3/Review/index.html. The final Windows folder contains 41 files, 736,033,822 bytes, each compared against staging by SHA-256. Inner executable 861B7836582E9B585F05B074B2EB420B2744F2489E28BA594B1E3BFDC4DC87A2.

## Limits

Automated success does not establish visual or audio acceptance. Review foreground audio blend, readability, both zoom limits, manual mouse interactions, controller focus, rare encounter seeds, abandonment during combat, death inside optional events and terrain corners. Vellum uses real emblems and the existing C++ UMG presentation. Some secondary prompts remain text. The existing character screen remains the entry menu. Distinct hand-authored faces and staffed interiors are not included. More elaborate event variants and production art remain open. No external network or clean-PC claims.
