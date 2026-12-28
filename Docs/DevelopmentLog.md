# ARPG development log

## Minimal project baseline

The first-person prototype is preserved at `archive/first-person` commit `baed84a8920b0d2df394eca23cc3c3681b7e2a3f`. GitHub reported the same commit as the local archive. The ARPG starts separately from the previous main tip, `33aca1d`, with the owner requesting selective reuse.

The new title is Eldermere The Accursed. The project descriptor, game and editor targets and runtime module use `EldermereTheAccursed`. The only module dependencies are Core, CoreUObject and Engine. Engine maps provide temporary startup defaults. No prototype gameplay, authored levels, input mappings or save migrations were added.

Both Win64 Development Editor builds succeeded in the isolated checkout. The first used the original module identifier before the title change. The second verified the renamed project.

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/.tools/arpg-foundation/WarlockStory.uproject' -NoHotReload -MaxParallelActions=3
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' EldermereTheAccursedEditor Win64 Development '-Project=E:/Codex/.tools/arpg-foundation/EldermereTheAccursed.uproject' -NoHotReload -MaxParallelActions=3
```

UnrealBuildTool flagged MSVC 14.52 as newer than its preferred toolchain and reported the bundled Fab plugin's undeclared ToolsetRegistry dependency. Neither blocked compilation. No runtime, packaging, graphics or multiplayer results are claimed for the new project.

## Stage 0 · Isolated baseline

Started arpg/solo-prototype from af2a9b5 in E:/Codex/.tools/ARPG. git bundle create with main and archive/first-person, git bundle verify, git clone --bare into .tools/BeforeARPG/restore.git, git fsck --full --no-dangling and both restored tips matched. 1,183 files copied and individually rehashed with Get-FileHash, including AGENTS.md, local saves, settings and Blender recovery. Same disk safety copy, not an off-site backup. No writes to original profiles.

Both UE 5.9 Development builds passed (MSVC 14.52 nonpreferred and bundled Fab dependency warnings). Local editor manifest lists only EldermereTheAccursed. Commands from the isolated root, with $ep set to F:/EpicGames/UE_5.9/Engine and $p the absolute project path

- Build.bat EldermereTheAccursedEditor Win64 Development "-Project=$p" -NoHotReload -MaxParallelActions=4
- Build.bat EldermereTheAccursed Win64 Development "-Project=$p" -NoHotReload -MaxParallelActions=4
- UnrealEditor-Cmd.exe $p "-ExecutePythonScript=$PWD/Scripts/SeedGrounds.py" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -NullRHI -DDC=NoShared -NoSound -NoSplash (one time only). The comma-separated option needed PowerShell quoting. Verified floor, both materials and map reopen in Seed.log. Disabled Android file server in configuration and removed its generated token before staging.
- RunUAT.bat BuildCookRun as in Scripts/Build.ps1 -Package. Cook and stage passed, Delivery.log. Scripts/Smoke.ps1 -Editor -Name SeedGame -Headless succeeded with the new map. The initial script parameter conflicted with PowerShell's reserved null variable and was renamed before running.

- Scripts/Smoke.ps1 -Name SeedNull -Headless passed in the staged Win64 game. SeedPackage rendered offscreen and reached map start and shutdown, with a long exit still under review.

SeedPackage subsequently completed with exit 0. Allow time for first-run shader teardown.

## Walk and see

Ran ./Scripts/PrepareRig.ps1 and the editor build. Same Python command as SeedGrounds with DressGrounds.py and LightPass.py, substituting -RenderOffscreen -AllowCommandletRendering for -NullRHI because the material editing API needs rendering. The first NullRHI material run failed. LightPass corrected excessive blue point lighting discovered on Walk2 and added a lintel. After **any** level save run the SeedGrounds command with RefreshNavigation.py instead to strip the stale generated Recast actor so the game creates a dynamic one. Walk1 could not route, Walk2 passed after refresh. Walk3 and Walk4 isolated the recurrence after the lighting save. Pixel picking was within 3 cm, pathing was unavailable.

Walk5 passed the expanded traversal suite with ./Scripts/Smoke.ps1 -Editor -Name Walk5 -Width 1720 -Height 720 -Extra @("-WalkCheck","-ReviewDir=$PWD/Saved/Review","-LogCmds=`"LogNavigation Verbose,LogTemp Verbose`""). UE editor Development build passed. Verified torch colours and exposure visually in Walk-0.png.

## Cast in motion

Editor Development build passed. ./Scripts/Smoke.ps1 -Editor -Name Cast1 -Width 1720 -Height 720 -Extra @('-CastCheck') passed. CastRestart with -Extra @('-CastCheck','-ReadKeys') verified fresh-process settings. Test keys use a separate restart-only directory. Duplicates swap, reserved commands are rejected. Timing samples grant nothing outside their process. Provisional timings commit mana at release. Charged and ritual entries auto-release at duration. Sustained entries can maintain a continuous effect until cancelled or complete. All can move. A copied walking skeleton layers a temporary two-arm casting gesture. No ordinary melee.
Cast2 repeated Cast1 after adding continuous contact timing and checking the integrated sustained duration. Passed with no project C++ warnings.

## Prove three bonds

Restored scoped content from baed84a with git restore --source=baed84a --worktree -- and explicit art paths. Scanned binary package references, then added missing Niagara and grave materials. Initial build rejected an implicit TObjectPtr Niagara conversion. Explicit Get fixed it. Court1 -Editor standalone smoke passed. Bonds1 passed starter and resource checks but failed servant contact after the door. Changed melee sight and movement to check the static world independently of the hero capsule. Fixed M_Wool's skeletal mesh usage flag via Scripts/ClothUsage.py using the LightPass command. Bonds2 encountered variable timing in Chaos. Moved stones into view and isolated fixed-step correctness from unrestricted profiling. Bonds3 caught a crash accessing a Niagara component after auto-destruction. Removed the second cleanup call.

Bonds4 passed ./Scripts/Smoke.ps1 -Editor -Name Bonds4 -Width 1720 -Height 720 -Extra @('-BondCheck',"-ReviewDir=$PWD/Saved/Review",'-benchmark','-fps=60','-benchmarkseconds=60'). All eight starter entries, 16 loaded Niagara systems, three passives, corrupted Blood toll, death, direct and stronger corpse raises, capacity, dismissal, pursuit and combat passed. At 0.16 simulation seconds the two props moved at 1003.2 and 257.8 cm/s. The servant crossed the gate and reduced the target from 112 to 79.1 HP. These are provisional settings.

## Windows verification

After 6f70daf, added melee separation, a fixed stone hint, panel hit blocking, varied call locations and transient Soul lighting by profile. Disabled screenshot readbacks in the performance sample. ./Scripts/Build.ps1 -Package built editor and game targets, cooked and staged successfully. FullCook.log shows BuildCookRun 124.29 seconds. ./Scripts/Validate.ps1 -Label Windows starts sequential tests. The packaged WindowsBonds passed, with the servant at (235,-603) when the beast dropped to 79.1 HP. Captures made in the packaged game supersede earlier editor standalones.

WindowsNative 3440 × 1440 at 100% returned 81.86 FPS mean, 12.22 ms mean and 14.50 ms P95. WindowsTSR 75% returned 113.88 FPS mean, 8.78 ms mean and 10.84 ms P95. Both logged method 4 and 23 releases. See Prototype.md for distributions. WindowsTraverse, WindowsCast and WindowsRestart all passed. WindowsRestart exited 0 following about 78 seconds in teardown with another standalone session running. The cause of the delay is unconfirmed. The playtest was left alone.
WindowsReel repeated the packaged bond check at a fixed 30 Hz. Blender 5.3.1 encoded 214 frames at 15 fps to Saved/Review/Range.mp4 (2,138,644 bytes). No camera or desktop recording was used.

## Playtest corrections · Escape and combat motion

Escape used to close the book or interrupt an active cast, otherwise it did nothing. The controller now requests world pause in normal gameplay, using Escape to back out of submenus first. Actions and keyboard shortcuts are consumed while paused. The options cover TSR 100/75%, overhead bars, damage numbers and a link to the grimoire. Leaving the pause panel for the grimoire resumes time. Reset practice is local only. Quit requires confirmation.

The player's layered pose now animates the spine, neck, both shoulders, elbows and wrists through gather, push and recovery. The player turns to aim at rest. Moving casts retain pathing. Raised servants wind and rake with a torso turn. The beast uses the source animation's contact frame (12 of 33) and plays through the end of its recovery. All motion tuning remains provisional.

Action1 -Editor -ActionCheck opened the pause menu but the time equality assertion failed. The test stored Unreal's double-precision clock in a float. Corrected the test to preserve double precision and log the measured delta.
Action2 then passed in standalone. MotionBuild compiled both targets and staged fresh binaries alongside the previous playtest using ./Scripts/Build.ps1 -Package -ActionPatch. ./Scripts/CheckActions.ps1 -ActionPatch -Label Motion passed MotionAction, MotionCast, MotionBond and MotionWalk. Game delta was zero over 0.45 ticker seconds. The hand moved 89.4 cm from rest and 90.0 cm back. Attack clip time at contact was 0.41 s and 0.87 s during follow-through. The launch scripts now select ActionBuild. No process was closed.

## 2026-12-28 · dev/arpg-combat-range readiness check

Fresh isolated checkout at the source snapshot named in the [review guide](../README.md). Follow the build and test command blocks there to reproduce. Prepared 26 local engine dependencies. Built Win64 Development Editor and game with UE 5.9, cooked and packaged successfully. MSVC 14.52 was flagged as non-preferred. Zen retried a refused connection successfully during staging. ReviewWalk passed offscreen at 860 × 360 with 50% requested resolution scale. The initial NullRHI attempt failed at screen picking because no usable viewport was available. ReviewAction, ReviewCast, ReviewBond and ReviewRestart passed with NullRHI, including restart binding persistence. Each final check reported TRIAL PASS and process exit 0.

Source and content hashes were checked against the local prototype. Five generated art previews were excluded. No gameplay changes, interactive visual sign-off or fresh performance capture. See README for historical measurements and limitations.
