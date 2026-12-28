# Eldermere The Accursed · v0.2 interface review

Open [Play Demo 0.2 UI.cmd](../Scripts/Play%20Demo%200.2%20UI.cmd) in the staged Windows checkout. The new installation uses its own Saved/Demo-0.2-UI/Profiles/Player-<GUID> directory. A first launch creates fresh slots. Run `./Scripts/Play02.ps1 -InterfaceBuild -Fresh` to start another isolated profile without deleting any characters. The unmodified [previous installation](Demo02.md) remains on the older launcher. This is a review build. The owner decides visual acceptance.

## What to try

1. The opening screen combines a main menu with the three character records. Use the chevrons or Up and Down to pick a slot. For an empty slot type a name, change difficulty with Left and Right, cycle clothing with Tab, then press Enter. The Farmer and Unbound Void bond remain fixed for this demo. At an occupied slot use F12 for continuation or F11 for a manual save. Damaged or newer records use the existing validation path.
2. Click to move, use the wheel for zoom and Space to dodge. Use E or click the nearby interaction button. Follow the objective and gold direction marker. Watch life and mana change after the fall and during combat. Locked sockets have a padlock. The XP track uses the existing 100 XP level increments.
3. Press Tab after learning Void Bolt. Select a standard slot in the bar and click an eligible spell. Alternatively use Left and Right to pick a slot, Up and Down to pick a spell and Enter to assign. Click a binding and press a valid key. Esc cancels a pending rebind. The ultimate remains unavailable. Combat and pre-escape restrictions still apply.
4. Press I or select the pack. Inspect the hover text on the conduit, draughts, coins and experience line. H and M use supplies as before. After victory claim the conduit with E and equip with Q or the item control. Its rune remains dormant until escape. Removing the item revokes Soul Strike. Re-equipping makes it available under the usual rules.
5. Esc closes a panel or cancels casting before pausing. In settings try 75% and 100% TSR, enemy health bars, damage numbers, hints, reduced flashes, minimal HUD and larger subtitles. J and K still control hints and effects. Minimal HUD hides ornaments, level bar, health and mana globes, shortcuts and the objective panel. Interaction, dialogue and boss warnings remain. Esc remains usable with the HUD hidden.
6. F10 requests a manual record in safety. The pause save button resumes to submit that request. Leaving via Characters discards actions since the last successful save. On death, Enter retries or Esc returns to the records. F9 toggles local diagnostics.

## Architecture

The original campaign used AHUD draw calls in DemoJourney, CastingBar, Grounds and RangeMenu. Some pointer checks used independent screen coordinates. UVellum is now the campaign's native UMG view, with Slate drawing helpers shared by all pages and a frame-local list of the actual interaction rectangles. The game controller still owns input. It maps pixels to the same aspect-aware grid used for rendering. Keyboard input, buttons and the review driver use the same equip, ability, resource and record operations. Inactive pages do not intercept clicks. Screen-space widgets never calculate damage or grant spell access.

- [Vellum.h](../Source/EldermereTheAccursed/Private/Vellum.h) and [Vellum.cpp](../Source/EldermereTheAccursed/Private/Vellum.cpp) provide common typography, tinted panels, rings, dividers, progress and cooldown treatment, page transitions, hover states and navigation. Create a Widget Blueprint child of UVellum and set the controller's PresentationClass to override style defaults. The shipped version is the native class. No generated Widget Blueprint was added. The named style properties cover brass, ivory and the default subtitle size. Complex page layout is still authored in C++.
- [Grounds](../Source/EldermereTheAccursed/Private/Grounds.cpp) creates the widget for rendered story sessions. The original HUD still projects ground warnings, movement, enemy bars and hit numbers. The legacy practice HUD and controls stay separate. [CastingBar](../Source/EldermereTheAccursed/Private/CastingBar.cpp) dispatches input. [RangeMenu](../Source/EldermereTheAccursed/Private/RangeMenu.cpp) retains the pause flow.
- [JourneySave](../Source/EldermereTheAccursed/Private/JourneySave.cpp) installs a simple Slate loading card for packaged map travel where Unreal's movie player is available. There is no artificial minimum time. Startup before the first world is still engine-managed. The save format, validation, eligibility and transaction code are unchanged.
- [JourneyCheck](../Source/EldermereTheAccursed/Private/JourneyCheck.cpp) adds a presentation test restricted to isolated demo checks. It uses target centres from the painted view and a test-only hover coordinate, without moving the desktop pointer. It checks both removing and restoring Soul Strike, assigning it to slot four and back, entering key binding, settings, paused time and resume. The existing isolated recovery driver checks manual load, autosaves, death and independent records. Fixed-step screenshot runs are excluded from timing results.
- [Asset register](AssetRegistry.md) covers original art and Cinzel licensing. [Generation script](../Scripts/Vellum.py) is optional for authoring. The shipping data directory is Content/Vellum, staged as UFS. No external network or asset service is needed to play.

## Reproduction

Use [the Windows prerequisites](../README.md). Run these in a short checkout with UE 5.9 and the locally prepared rig. Tests write fresh profiles and logs. Only stage once into a new installation.

```powershell
./Scripts/PrepareRig.ps1 -Engine F:/EpicGames/UE_5.9
./Scripts/Build.ps1 -Package -Valemere
./Scripts/DemoTest.ps1 -Name UICore
./Scripts/DemoTest.ps1 -Name UIRecovery -Recovery
./Scripts/DemoTest.ps1 -Name UIRelease -Capture -FixedCapture -Interface -Recovery -Scale 75
./Scripts/DemoTest.ps1 -Name UI1080 -Capture -FixedCapture -Width 1920 -Height 1080 -Interface -Scale 75
./Scripts/DemoTest.ps1 -Name UINative -Measure -Scale 100
./Scripts/DemoTest.ps1 -Name UITSR -Measure -Scale 75
./Scripts/Stage02.ps1 -WindowsPackage ./Saved/BriarhavenBuild/Windows -InterfaceBuild
# Substitute the unique UIRelease capture directory printed by DemoTest.
./Scripts/Review02.ps1 -Interface -Frames <UIRelease-folder> -StandardFrames <UI1080-folder> -Native Saved/Logs/UINativeRun.txt -TSR Saved/Logs/UITSRRun.txt -Output Saved/Demo-0.2-UI/Review
```

## Verification

- Both Development targets compiled under Unreal Engine 5.9. The final Win64 three-map cook reported zero errors and zero warnings. BuildCookRun returned success in 46.45 s. UBT separately reported the pre-existing non-preferred MSVC 14.52 toolset and installed Fab plugin dependency warning. The release staging script verified 41 files byte-for-byte with SHA-256. Earlier M8, v0.1.1 and v0.2 installations remain in place.
- **UIFirst** verified the two initial benchmark panels in the packaged game. It finished with 17 consistent autosaves. Frame review prompted a darker XP backing and a stronger divider. Character creation now faces the Farmer towards the camera.
- **UIWide** reached the resident, passed interaction and recovery logic, then failed the image assertion. The attack timing condition had suppressed the death frame when the boss was outside windup. The final capture logic exempts death from that filter.
- **UIRelease** passed at 3440 × 1440, 75% TSR. Verified 43 required PNGs at the requested dimensions, 19 consistent autosaves, a manual threshold snapshot, return to characters, an independent new character, reserved future-format save preservation, fallback from a damaged record, reload and retry with full resources. The death screen and occupied record are visible in frames 44 and 45.
- **UI1080** passed at 1920 × 1080, 75% TSR. Verified 41 required PNGs at those dimensions and 17 consistent autosaves. Both rendered runs reached the first resident. The script tested the inventory tooltip, equipping and removing the conduit, slot four assignment and restoration, binding selection, settings, reduced flash toggle and pause freeze. Reviewed the output at both aspect ratios. The 1080p run omitted recovery by design.
- **UICore** and **UIRecovery** passed separately with 17 and 19 consistent autosaves. **UIVWalk, UIVAction, UIVCast, UIVBond, UIVRestart, UIVTrail and UIVDetails** passed in the original practice maps. These cover traversal, controls, casting, switching practice loadouts, reloading keys and Valemere navigation.
- Review images use fixed 25 ms simulation steps, with the widget layer included. Under Saved/Demo-0.2-UI/Review, open DemoReview.html to compare selected frames at both resolutions. The full image sets are in the original local UIRelease and UI1080 test outputs. No personal saves, logs, captures or build output are in Git.

## What still needs human review

Visual acceptance, physical mouse feel, reading speed, visibility of gold cues against bright backgrounds, and comfort with reduced effects remain open. The test pointer exercises actual widget geometry but cannot assess hand movement or perception. The adaptive layout was checked at two resolutions. Other aspect ratios, Windows scaling overrides and localisation were not exhaustively tested. The Slate loading card runs during blocking travel and has no independent screenshot or duration measurement. No change to initial executable splash, save compatibility, spell catalogue or progression. Minimal HUD and large subtitles are session preferences. Key mapping still uses the existing persistence path.

## Frame-time comparison

Matched the [v0.2 route](Demo02.md#profiling-method) on the Ryzen 7 5700X, RTX 5060 and 32 GB Windows 11 machine at 3440 × 1440. Both are uncapped packaged Development runs, D3D12, TSR with 100% or 75% input, shadow, texture and effects level 3, dynamic resolution and motion blur off. Capture, fixed stepping and interface tour were disabled. These gameplay samples exclude creation, locked opening moments, settlement dwell and initial map warm-up. Per-section timings cover the menu and settlement separately. The automated path does not benchmark leaving a menu open for long periods. GPU counters include overlapping work, and other processes were sampled rather than terminated. Differences include run-to-run variability.

The higher native P99 and number of frames over 16.67 ms warrant attention if hitching is noticeable during play. Other GPU activity varied substantially and these numbers cannot isolate the cost of interface drawing. The extra native repeat was stopped at the owner's request before completion and is excluded. Further performance checks are deferred until after human playtesting.

### Native · earlier build → UI

| Run | Frames | FPS | Mean ms | P95 ms | P99 ms | Worst ms | Late frames | Other 3D engine samples |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Native02 | 9008 | 102.50 | 9.76 | 11.34 | 11.98 | 46.52 | 11 | 6–11% |
| UINative | 9162 | 103.94 | 9.62 | 11.49 | 18.14 | 46.12 | 160 | 0–34% |

| Area | FPS | Mean ms | P95 ms | Game ms | Render ms | GPU ms | Draws |
|---|---:|---:|---:|---:|---:|---:|---:|
| Creation | 96.50 → 101.39 | 10.36 → 9.86 | 11.54 → 10.65 | 1.84 → 1.50 | 10.36 → 9.86 | 9.56 → 9.28 | 724 → 759 |
| Village | 94.42 → 98.84 | 10.59 → 10.12 | 11.88 → 10.79 | 2.13 → 1.82 | 10.63 → 10.12 | 9.87 → 9.54 | 864 → 926 |
| Woodland | 97.25 → 101.95 | 10.28 → 9.81 | 11.62 → 10.84 | 1.95 → 1.69 | 10.28 → 9.81 | 9.50 → 9.14 | 728 → 763 |
| Crypt | 106.20 → 108.24 | 9.42 → 9.24 | 10.78 → 10.90 | 1.94 → 1.89 | 9.42 → 9.24 | 8.68 → 8.46 | 255 → 321 |
| Combat | 106.92 → 104.43 | 9.35 → 9.58 | 10.58 → 11.19 | 2.04 → 2.09 | 9.36 → 9.58 | 8.61 → 8.78 | 263 → 331 |
| Stag | 101.53 → 101.23 | 9.85 → 9.88 | 11.00 → 16.53 | 1.76 → 1.93 | 9.85 → 9.88 | 9.06 → 8.97 | 260 → 320 |
| Countryside | 95.46 → 95.30 | 10.48 → 10.49 | 11.82 → 17.20 | 1.92 → 2.26 | 10.47 → 10.49 | 9.70 → 9.48 | 621 → 683 |
| Settlement | 92.21 → 95.33 | 10.84 → 10.49 | 11.96 → 12.22 | 1.85 → 1.89 | 10.84 → 10.49 | 10.07 → 9.83 | 886 → 952 |

### 75% TSR · earlier build → UI

| Run | Frames | FPS | Mean ms | P95 ms | P99 ms | Worst ms | Late frames | Other 3D engine samples |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| TSR02 | 13620 | 156.24 | 6.40 | 7.92 | 8.64 | 35.26 | 9 | 6–15% |
| UITSR | 14433 | 165.41 | 6.05 | 7.40 | 8.68 | 34.04 | 8 | 0–30% |

| Area | FPS | Mean ms | P95 ms | Game ms | Render ms | GPU ms | Draws |
|---|---:|---:|---:|---:|---:|---:|---:|
| Creation | 147.74 → 144.91 | 6.77 → 6.90 | 8.16 → 9.88 | 1.70 → 1.90 | 6.77 → 6.90 | 6.27 → 6.46 | 727 → 759 |
| Village | 142.61 → 140.72 | 7.01 → 7.11 | 8.46 → 10.17 | 2.10 → 2.63 | 7.02 → 7.09 | 6.50 → 6.46 | 863 → 925 |
| Woodland | 147.95 → 148.65 | 6.76 → 6.73 | 8.19 → 8.10 | 1.90 → 2.18 | 6.75 → 6.72 | 6.23 → 6.22 | 727 → 762 |
| Crypt | 162.02 → 173.06 | 6.17 → 5.78 | 7.59 → 6.69 | 1.91 → 1.60 | 6.17 → 5.78 | 5.40 → 5.15 | 254 → 319 |
| Combat | 161.70 → 173.81 | 6.18 → 5.75 | 7.63 → 6.54 | 2.02 → 1.64 | 6.18 → 5.75 | 5.38 → 5.10 | 262 → 331 |
| Stag | 155.58 → 165.68 | 6.43 → 6.04 | 7.75 → 6.97 | 1.71 → 1.57 | 6.43 → 6.03 | 5.63 → 5.38 | 259 → 320 |
| Countryside | 145.95 → 155.35 | 6.85 → 6.44 | 8.14 → 7.50 | 2.01 → 1.68 | 6.85 → 6.44 | 6.34 → 6.01 | 621 → 686 |
| Settlement | 137.37 → 149.40 | 7.28 → 6.69 | 8.51 → 7.63 | 1.88 → 1.61 | 7.28 → 6.69 | 6.73 → 6.28 | 886 → 952 |
