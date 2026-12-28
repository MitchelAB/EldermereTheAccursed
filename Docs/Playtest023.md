# Playable Demo v0.2.3

## Play

Use **Scripts/Play Demo 0.2.3.cmd**. The first launch creates a dedicated player profile under Saved/Demo-0.2.3/Profiles. Relaunch to return to it. For another isolated run add `-Fresh`. No profile from a previous build is selected automatically.

Choose the Farmer and either bond. The robbery, awakening and fall use the regular gameplay camera. Walk or hold the cursor towards the arch when control returns. The first spell still arrives inside the crypt. With the Crimson Sovereign, hold a valid target and listen for the rush. Release, dodge or lose contact to stop the channel.

Open the world map with G. The actual key appears below the minimap. Esc → Settings → World map cycles through unused bindings and remembers the choice. Drag, scroll, press Home to centre and Esc to close. Discovery follows the character's traversed navigation surface. Point at known markers for names. The crypt and countryside have separate sheets. No fast travel.

After the stag, press E to collect the conduit. Follow the marker to the robe stand. Press E at the stand to take and wear the robes. I opens the pack. B or its button switches clothing, Q handles the conduit. The robe has no combat stats. Escape is still possible without equipping it.

## Save compatibility

The confirmed victory milestone is the entitlement, independent of the existing conduit claim. The explicit pickup stores one stable AccursedMantle01 ID and the worn flag in the same checked ELD1 snapshot. The reader accepts older ELD1 snapshots missing both fields as unclaimed, retains validation of partial and contradictory records and does not modify the source snapshot. For a legacy review, **copy** an old profile into a separate test directory and use the new executable with `-EldermereDemo` and `-UserDir` pointing at the copy. A victorious character already outside can claim the item in the pack. A manual rollback restores the older point in time, including the old wardrobe and exploration.

## Build

Use UE 5.9 and the installed C++ toolchain. Run `./Scripts/PrepareRig.ps1` followed by `./Scripts/Build.ps1 -Package -Valemere` in a clean worktree. Copy the staged Windows folder under Saved/Demo-0.2.3. The two supplied mesh assets already include CPU access. After reauthoring them, run Scripts/PrepareCollapse.py through the Unreal Python commandlet before cooking again. [Storyboard and beat sheet](Storyboard023.md).

## Presentation and provenance

The mantle is original procedural tailoring attached to the existing animated skeleton at pelvis, torso and head. It reuses the project's woven costume material and the installed Unreal mannequin driver. The fall splits the original Fold and Cartway render sections at the actual trigger, locks movement, deactivates the old collision during the locked shot, and reconstructs the surface as separately falling pieces above a lined opening. The crypt loads during darkness. The fracture and garment are limited to the demo. The staged shot does not implement general terrain destruction. Cloth follows the rig without full cloth simulation.

Original procedural Foley and the Drain source are generated in C++. The channel uses persistent filter state between audio blocks, modulated low-frequency suction and a contact pulse. Magic costs, damage, sustain eligibility, healing and recovery caps remain unchanged. The atlas batches horizontal spans from the existing per-character survey when opened. Panning and zooming cannot write discovery bits. No new paid resources, lore or wider progression.


## Local verification on 28 December 2026

Win64 Development, UE 5.9. The v0.2.2 control run reached the settlement with the intact-floor problem visible. Its older capture harness missed two requested stag frames. During development a single-section break lost the road and leaked sky. The final build includes both mesh layers and lines the opening. Both bond recordings show the collapse, the crypt landing and progression to the settlement.

Commands from the isolated worktree follow. The initial fracture compile errors were corrected. Cook used the available editor module and existing levels. The final game binary was rebuilt and staged into that cook. The 41 delivered files matched the staged package by SHA-256. Generated builds, profiles, review media, logs and third-party rig dependencies stay outside Git.

```powershell
./Scripts/PrepareRig.ps1
$engine='F:/EpicGames/UE_5.9/Engine'
& "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/EldermereTheAccursed.uproject" -run=pythonscript "-script=$PWD/Scripts/PrepareCollapse.py" -nullrhi -unattended
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/RunUAT.bat' BuildCookRun "-project=$PWD/EldermereTheAccursed.uproject" -platform=Win64 -clientconfig=Development -nocompile -nocompileeditor -skipbuildeditor -skipbuild -nop4 -unattended -cook "-stagingdirectory=$PWD/Saved/Build023" "-map=/Game/Prototype/L_ArcaneTestingGrounds+/Game/Valemere/L_ValemereStudy+/Game/Crypt02/L_BriarhavenCrypt" -stage -pak -NoDebugInfo -utf8output *> Saved/Cook023.txt
& "$engine/Build/BatchFiles/Build.bat" EldermereTheAccursed Win64 Development "-Project=$PWD/EldermereTheAccursed.uproject" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=4
Copy-Item -LiteralPath Binaries/Win64/EldermereTheAccursed.exe -Destination Saved/Build023/Windows/EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe
$win="$PWD/Saved/Build023/Windows"
./Scripts/DemoTest.ps1 -WindowsPackage $win -Name CrimsonFilmD -Cine023 -FixedCapture -Capture -Sound -Width 1280 -Height 720 -Crimson
./Scripts/DemoTest.ps1 -WindowsPackage $win -Name VoidFilmD -Cine023 -FixedCapture -Capture -Sound -Width 1280 -Height 720
./Scripts/DemoTest.ps1 -WindowsPackage $win -Name Time023 -Measure -Crimson
```

The film runs passed with 20 consistent autosaves apiece. They exercised quest and minimap hit tests, opening and closing the atlas, input capture, zoom and centring without revealing extra cells, boss victory, separate equipment claims, changing back into the Farmer outfit, re-equipping, escape and arrival. The normal-speed performance pass was separate. The local gallery in Saved/Demo-0.2.3/Review/index.html links both 1× edits. Scripts/Reel023.py assembles the frame samples at 20 Hz in Blender with the actual generated cue buffers. The review mix omits narration and ambience. Timed frames and the isolated Drain source were reviewed. The sound mix and visual quality still need owner review.

Packaged practice checks used Scripts/Smoke.ps1 with `-PresentationBuild -Width 1720 -Height 720` and `-Extra @('-ActionCheck','-benchmark','-benchmarkseconds=90','-fps=60')`, substituting CastCheck, BondCheck and WalkCheck. Action, casting and bond passed headless. Walk could not project cursor positions under NullRHI and passed in the rendered rerun. The campaign checks use disposable profiles.

Both packaged introductions reached the resident. Both recovery runs passed with 22 consistent autosaves each. The Crimson exploration check completed 412.5 m over a saved crossing, 26 movement orders and 30 tiles. It found 648 reachable points among 667 grid samples. That probe does not certify every boundary or steep slope.

```powershell
$delivery="$PWD/../../Saved/Demo-0.2.3/Windows" # from .tools/Demo02
./Scripts/DemoTest.ps1 -WindowsPackage $delivery -Name FinalRed023 -Crimson -Recovery
./Scripts/DemoTest.ps1 -WindowsPackage $delivery -Name FinalVoid023 -Recovery
./Scripts/DemoTest.ps1 -WindowsPackage $delivery -Name MarchFinal023 -Crimson -March
./Scripts/DemoTest.ps1 -WindowsPackage $win -Name FittingVoid -RobeFitting -Capture -FixedCapture -Width 1280 -Height 720
./Scripts/DemoTest.ps1 -WindowsPackage $win -Name FittingMarch -RobeFitting -Crimson -Capture -FixedCapture -March -Width 1280 -Height 720
```

Recovery checked interruption of the prologue, encounter and fall, death before victory, boss restart, unclaimed victory restore, manual timeline rollback, inventory state, independent characters and preservation of unsupported records. The saved crossing checks the restored position and the discovered cell. The fitting harness was compiled separately after freezing the owner build. Only the automated test driver changes. It temporarily displays the mantle in the crypt before victory because the regular demo has no mandatory fight after the pickup. It leaves item ownership, combat and the save transaction untouched. The first Crimson fitting reached the resident but its capture check failed because sustained Drain reused the screenshot ID at two stag telegraphs. The updated capture driver reserves the Drain image only once.

The Void fitting and corrected Crimson fitting passed. Both missing stag frames and ChartRestored.png were present on the rendered Crimson march. The early robe shots are labelled separately from the ordinary route in the gallery.

## Performance

One uncapped offscreen Crimson run on the RTX 5060 at 3440 × 1440 with 75% TSR, quality 3 shadows, effects and textures, dynamic resolution and motion blur off. The 15,950-frame journey sample averaged 152.92 FPS (6.54 ms), p95 7.69 ms and p99 8.30 ms. Fourteen late frames included a 183.16 ms hitch. Other applications accounted for 3–9% in 17 sampled 3D engine readings. These are automated route samples. The player launcher caps at 120 FPS. The route summary skips story locks, initial warm-up and settlement. Section samples use their own windows.

| Section | Mean FPS | Mean ms | p95 ms | GPU ms |
|---|---:|---:|---:|---:|
| Creation |143.97|6.95|7.72|6.56|
| Village |133.67|7.48|8.28|6.63|
| Woodland |145.02|6.90|8.03|6.41|
| Crypt |157.75|6.34|7.30|5.49|
| Combat |157.05|6.37|7.45|5.53|
| Stag |154.17|6.49|7.37|5.64|
| Countryside |142.07|7.04|8.03|6.03|
| Settlement |140.94|7.10|8.13|6.42|

## Remaining review

Check the attack contact and pace by eye, both camera limits, off-axis approaches to the arch, cloth edges in extreme poses and the mix on the owner's speakers. Drain is a player-centred 2D loop with a 0.37 initial volume multiplier and a pulse range of 0.33–0.44. Its level does not attenuate with camera distance. No live old player profile was opened. New-save recovery and interrupted encounters were exercised. A death while dressed after victory and the migration of existing historical characters need separate verification. The section averages do not rule out stalls on other routes. Owner acceptance remains open. Wider v0.3 work stays on hold.
