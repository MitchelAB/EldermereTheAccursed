# Eldermere The Accursed · 0.2.1 · Finding the way

Use [Play Demo 0.2.1.cmd](../Scripts/Play%20Demo%200.2.1.cmd) in the staged Windows checkout. First launch creates a fresh profile. Run `./Scripts/Play02.ps1 -Navigation -Fresh` for another independent profile. Characters from the earlier UI, v0.2 and v0.1 releases stay in their own folders. A normal launch resumes the last created profile's character list. Select a slot, type a name and press Enter. Continue with F12 or restore a manual checkpoint with F11 on the character screen.

Click the ground once or hold the left button to follow the cursor. Release finishes the last accepted path. Click a walking pin to route to that waypoint. Combat pins point out targets for manual aiming. A gold diamond marks the current destination or the next bend. The white arrow on the compass shows facing. North is world +X, east is +Y. The camera remains isometric. Use E or the prompt for interactions. Press F for the journal, J for tips and Esc for settings. The minimap and objective panel can be switched independently of each other, hints and the minimal resource HUD. Display options last for this session. Press Tab after acquiring the starter to review the current cast binding. Normal casting uses the right mouse button, dodge uses Space.

## Scope and data ownership

[QuestNavigation](GameDesign/playable_demo_v0.2/QuestNavigation.md) and [PlaytestCorrections](GameDesign/playable_demo_v0.2/PlaytestCorrections.md) at 38933e9 override older no-minimap guidance and the earlier UI globe concept. The original UMG artwork and [motion tracks](Motion02.md) are project work. The resource displays now use horizontal bars. The arch, mill and other destination pins are navigation cues in existing levels. Their titles and the settlement identity remain provisional. There are no new progression gates, rewards or post-settlement objectives.

[JourneyGuide](../Source/EldermereTheAccursed/Private/JourneyGuide.cpp) reads the existing EJourney checkpoint or live encounter plus the existing claimed flag. No quest counters, independent completion flags or inferred kill rewards. The short journal reads the latest seven completed beats in sequence. The following stable keys are existing game states. The actual interaction range or context refines their wording. Recovery rolls the whole snapshot back, including exploration and optional claims.

| Active key | Navigation and condition for advancing |
| --- | --- |
| Dawn | Three seven-second Hearth cues, control returns at the confirmed Farm save |
| Farm | Byre, lift grain with E |
| Request | Well, speak to the neighbour |
| Escort | Mill path, stop at the endpoint and wait for the companion to catch up |
| Ambush | Locked defensive manifestation, interrupted scenes resume at Escort |
| Flight / Fall | Reach the old arch under player control, collapse travels to the breach |
| Arrival | Follow the voice, interact in the whisper chamber to receive Void Bolt |
| First | Find the catacombs, kill the living creature with the starter |
| Seal | Route to the ritual hall firing position, aim at the actual violet seal, wait for impact |
| Gallery | Pass through the opened gate and defeat both guardians |
| Threshold | Enter the Vigil, E checkpoints and activates the encounter |
| Stag | Dodge the telegraphs, defeat the single-phase stag to activate Void Hunger |
| Victory | E claims the guaranteed conduit once. Ascend to the exit even if the claim is pending |
| Surface | Follow the road to the illuminated settlement, speak to the resident |
| Settlement | Journal complete, no continuing destination marker. Resident remains available |

The map has three independent layers for pre-fall exterior, crypt and post-escape exterior. The crypt stair landing shares a continuous walk surface with the passage. The guide queries navigation at the correct vertical extent, limits discovery at closed gates, and omits optional rewards and enemy radar. Connected ground is sampled on a 60 cm grid around the walker using cached nav projections. The road follows the authored ValeTerrain centreline. No second camera or scene capture. Packed exploration uses 15,360 bytes across all three layers before Base64 encoding inside the existing immutable, checksummed record. Legacy records with no chart start unexplored. Missing gameplay fields remain invalid. Progression never reads map bits. Settings and tutorial hints do not suppress contextual keys.

## Reproduce

Use the existing UE 5.9 development checkout and local rig preparation from the [README](../README.md). Prepare a fresh output directory for each staged release.

```powershell
./Scripts/Build.ps1 -Package -Valemere
./Scripts/DemoTest.ps1 -Name GuideRoute -Capture -Interface -Sound -Recovery -Scale 75
./Scripts/Stage02.ps1 -Navigation -WindowsPackage ./Saved/BriarhavenBuild/Windows
./Scripts/Play02.ps1 -Navigation -Fresh
```

## Evidence · 28 December 2026

- The first editor compile caught an obsolete marker reference during the widget migration and an unbraced conditional around a log macro. Corrected both. Editor and game rebuilt. Full three-map cook produced **0 errors, 0 warnings** and BuildCookRun succeeded in 51.90 seconds. UBT separately warned about non-preferred MSVC 14.52 and the installed Fab plugin dependency.
- GuideReview exposed a scripted pause retry when the journal had consumed Esc. The driver now checks that pause once, explicitly checks journal close and separately interrupts the historical scene. Final editor and game targets passed `./Scripts/Build.ps1 -Game`. Re-staging took 39.52 seconds using the same freshly cooked content. Source changes after cooking were C++ only. Final packaging command after the build, from the isolated development checkout

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/RunUAT.bat' BuildCookRun "-project=$PWD/EldermereTheAccursed.uproject" -platform=Win64 -clientconfig=Development -nocompile -nocompileeditor -skipbuildeditor -skipbuild -nop4 -unattended -skipcook "-stagingdirectory=$PWD/Saved/BriarhavenBuild" '-map=/Game/Prototype/L_ArcaneTestingGrounds+/Game/Valemere/L_ValemereStudy+/Game/Crypt02/L_BriarhavenCrypt' -stage -pak -NoDebugInfo -utf8output
./Scripts/DemoTest.ps1 -Name GuideCore -Recovery
$ErrorActionPreference='Stop'
$fixed=@('-benchmark','-fps=60','-benchmarkseconds=90')
foreach($case in 'Action','Cast','Bond'){
    ./Scripts/Smoke.ps1 -Valemere -Headless -Name "Guide$case" -Width 1720 -Height 720 -Extra (@("-${case}Check") + $fixed)
}
./Scripts/Smoke.ps1 -Valemere -Headless -Name GuideRestart -Width 1720 -Height 720 -Extra (@('-CastCheck','-ReadKeys')+$fixed)
$walk=@('-ValeCheck','-benchmark','-fps=35','-benchmarkseconds=100')
./Scripts/Smoke.ps1 -Valemere -Headless -Name GuideTrail -Width 1720 -Height 720 -Extra $walk
./Scripts/Smoke.ps1 -Valemere -Headless -Name GuideDetails -Width 1720 -Height 720 -Extra ($walk + @('-ValeDetails'))
./Scripts/Smoke.ps1 -Valemere -Name GuideWalk -Width 860 -Height 360 -Scale 50 -Extra (@('-WalkCheck') + $fixed)
```

- **GuideCore** passed the automated route through the resident with 19 consistent autosaves. It restored interrupted Dawn, escort and flight, entered with reduced health and no spells, missed the seal before breaking it, visited both side rooms and restored explored cells on the chosen timeline. It checked the boss interrupted mid-fight, a real defeat and full recovery, unclaimed reward reload, duplicate prevention and post-escape spell access. It also restored an earlier manual record after finishing, checked a second character, handled corrupt, incomplete and incompatible fixtures and resumed the original character with the completed objective.
- **Practice** passed Walk, Action, Cast, Bond, Restart, Trail and Details on the same Windows package. Six were headless. Walk ran at 860 × 360. The isolated build had all 41 files verified with SHA-256, then was moved into the previously absent Saved/Demo-0.2.1 at the main checkout.

- **GuideRoute** passed at 3440 × 1440, 75% TSR, normal simulation speed with sound enabled, offscreen. The route recorded 19 consistent autosaves, the independent manual timeline, a second character and all 55 expected original PNGs at those dimensions. The launcher's 120 FPS limit is separate from capture mode. All guide stages logged, with the completed introduction returning no active path. The route exercised move orders, drag threshold rejection, projected picking, the journal, minimap hit rectangle, map and tracker visibility toggles, tutorial hints, spell binding and assignment, conduit equipment and tooltips. Confirmed playback starts for Hearth 0, 1 and 2 at seven-second intervals including the interrupted opening restart. The scene clock paused and resumed. Unreal reported muting the unfocused window. Speaker output, audible continuity and final sound balance remain unverified.
- **Gallery** under Saved/Demo-0.2.1/Review/Review.html. Created with `./Scripts/GuideGallery.ps1 -Frames Saved/Review/Route-64617d21253c459daf0b8a92ff351924 -Output E:/Codex/Saved/Demo-0.2.1/Review` in the development worktree. The 45 selected PNGs are packaged UE screenshots. No concept mockups or editor renders. The local captures, logs, profiles and binaries are excluded from Git. Reviewed opening poses, dialogue and objectives, the first fight, both side rooms, seal, boss, retry, ascent and resident.

## Still to review

The scripted route is repeatable integration evidence. A new player's unaided traversal and owner approval remain open. The driver uses real movement and interaction calls with some known destinations, without controlling a physical mouse. Check held drag around obstacles, focus loss, click feedback, reverse approaches, reading time, the animation transitions and the shoulder slip by eye. The collapse is staged with moving rubble over existing geometry. The awakening burst briefly occludes the actors. The first frame outdoors can have little or no revealed terrain on the steps before the player walks down. The current compass is a coarse walkable-area chart, with no decorative building interiors. The chapter uses one shared outdoor level with distinct exploration layers. Secret loot stays off the map.

Performance target remains 60 FPS at 3440 × 1440. The map caches terrain, limits guide refresh to meaningful changes and uses batched geometry. Neither screenshot collection nor headless checks are representative timing runs. As requested no further frame-rate sweep was run. The [earlier UI measurements](Interface02.md) predate these changes. The impact of this build on frame pacing is still unmeasured.
