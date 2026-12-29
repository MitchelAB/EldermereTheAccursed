# ARPG development log

## 29 December 2026 · Beyond the Crypt

Fast-forwarded main from d14906e to 9bc61eb. Reviewed all nine active design files and compatible art, resource and previous solo requirements. Completed [private distribution checks](PrivatePlaytests03.md) before population. No MP or archive merge.

- c59e5d1 packaging. fe59f83 environment kit and landscape materials. Blender 5.3.1 headless Scripts/CrossingKit.py generated nine meshes. NullRHI could not import the materials. UnrealEditor-Cmd -run=pythonscript -script=Scripts/CrossingImport.py -AllowCommandletRendering -RenderOffscreen -unattended -nosound succeeded. Scripts/CrossingIcons.py generated 18 emblems. See [registry](AssetRegistry.md).
- a0f45ff post-resident play, services, equipment, spell choice, encounters, saves, UI and route driver. 5e51d5d refines notices, displayed costs and rollback tests. Renamed a shadowed wind filter variable to fix compilation. A capture step incorrectly advanced from 42 to 43. An explicit continuation to step 1 restored the route tests.
- [Commands and results](Review03.md) cover Win64 build and cook, legacy import, both bonds, recurrence, rollback and performance. [Launch guide](Beyond.md). Binaries, captures and test profiles stay local. Human visual, sound and external network checks pending.

## 28 December 2026 · 0.2.3

Integrated 6ebff33 in isolation from the two-player preview. Revised the [woodland beats](Storyboard023.md), rebuilt the local arch break, gave Drain a flowing contact sound and added the survey-backed atlas and post-stag mantle. [Build steps, checks, timings and review limits](Playtest023.md). Both packaged intros reached the settlement. The launcher and disposable tests use separate roots. Earlier builds and player profiles remain intact. Owner review is pending.

## 28 December 2026 · 0.2.2

Integrated the approved Crimson Sovereign and Valemere expansion on the existing demo worktree, fast-forwarded from fcd30b3. Kit and icon 6768d54, integrated game and test harness e11395b. [Commands and controls](Guide022.md) · [Measured results, failures and remaining work](Review022.md). The versioned launch path and staged Windows files are separate from v0.2.1. No first-person archive changes or player-profile conversions. Owner review remains pending.

## Minimal project baseline

The first-person prototype is preserved at `archive/first-person` commit `baed84a8920b0d2df394eca23cc3c3681b7e2a3f`. GitHub reported the same commit as the local archive. The ARPG starts separately from the previous main tip, `33aca1d`, with the owner requesting selective reuse.

The new title is Eldermere The Accursed. The project descriptor, game and editor targets and runtime module use `EldermereTheAccursed`. The only module dependencies are Core, CoreUObject and Engine. Engine maps provide temporary startup defaults. No prototype gameplay, authored levels, input mappings or save migrations were added.

Both Win64 Development Editor builds succeeded in the isolated checkout. The first used the original module identifier before the title change. The second verified the renamed project.

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/.tools/arpg-foundation/WarlockStory.uproject' -NoHotReload -MaxParallelActions=3
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' EldermereTheAccursedEditor Win64 Development '-Project=E:/Codex/.tools/arpg-foundation/EldermereTheAccursed.uproject' -NoHotReload -MaxParallelActions=3
```

UnrealBuildTool flagged MSVC 14.52 as newer than its preferred toolchain and reported the bundled Fab plugin's undeclared ToolsetRegistry dependency. Neither blocked compilation. No runtime, packaging, graphics or multiplayer results are claimed for the new project.

## Magic Resource Revision v1.1 · documentation integration

Fast-forwarded `main` from `af2a9b5` through the v1.0 submission at `fe40d54` to `864fac10dad9d484f51fed69864674aa96f18145`. Read the seven files under [the design package](GameDesign/magic_resource_revision/README.md), repository instructions and project documentation. Compared the ARPG and art handovers with the relevant retained GDD, first chapter, entity and magic records on `archive/first-person` at `baed84a`. Used read-only archive inspection. No branch or content migration took place.

The [requirements index](RequirementsIndex.md) records the approved single learned spell in the introductory dungeon, later acquisition and the preserved resource model. Q35's automatic Soul Strike and the earlier Q37 expansion no longer apply. [Open decisions](OpenDecisions.md) separate the three proposed starters, replacement gates, Drain recovery and balance from approved rules. Updated the [roadmap](Roadmap.md) and future intake instructions. The prototype's older practice grants have no authority over campaign acquisition.

Verification used `git fetch --no-tags origin refs/heads/main:refs/remotes/origin/main`, `git merge --ff-only origin/main`, `git diff fe40d54..864fac1` and `git show archive/first-person:<path>`. PowerShell checks matched all 42 standard spells by school against the archive and confirmed the resource table was unchanged from v1.0. Checked 21 NPC rows, nine ultimates by bond, three passives and six fusion pairs. All recommended starters have generator roles. Relative links resolved. The incoming package, Unreal project, assets, archive and isolated prototype were left unchanged. No compile, playtest or GPU work was needed for documentation only.

## 28 December 2026 · Introductory Dungeon & Spell Acquisition v1.0

Fast-forwarded local `main` from `97558c6` to `5097657a9287d1e1b52c1cc0b83fdbf576cea9cb` with `git fetch origin main` and `git merge --ff-only origin/main`. The incoming change added only the 15 [framework documents](GameDesign/introductory_dungeon/README.md). Reviewed all 15 alongside the seven [Magic Resource Revision v1.1 files](GameDesign/magic_resource_revision/README.md), project instructions, requirements, roadmap and log. Compared the ARPG conversion rules and read the archived GDD, confirmed requirements, first chapter, village routing, Black Dawn, campaign setup, entity and magic records using `git show archive/first-person:<path>` at `baed84a`.

Updated AGENTS.md, [requirements](RequirementsIndex.md), [open decisions](OpenDecisions.md) and [roadmap](Roadmap.md). The [supersession register](GameDesign/introductory_dungeon/SupersessionRegister.md) resolves the earlier starter recommendations, multi-spell puzzles, flight and camera conflicts, separate layouts, passive and corruption timing, second-phase responses, slot timing, second spell eligibility and entrance-only recovery. Kept compatible magic and lore. Q182 confirms a shared recovery ledger while cap treatment and balancing stay open. Boss victory and surface escape require separate consistent saves. Q174 requires an architecture review before a decision. No engine change was approved.

Documentation checks used read-only Python comparisons and `git diff --check`. All 213 answers in sections A–H matched the register in sequence and text. Checked seven profession assignments against the archive, the 21 possible profession/bond pairs, nine entity/boss pairings, three starter roles and passive mappings, 42 resource classifications, six recipes and local Markdown links. Verified unchanged supplied packages, Unreal files, archive tip and isolated prototype at `016fde0`. Preserved the existing local subagent-limit edit separately.

[AT01–AT16](GameDesign/introductory_dungeon/AcceptanceTests.md) are future criteria. No gameplay tests, build, migration, profile changes or benchmarks were performed for this documentation pass. Farmer, Briarhaven and the Unbound Void form the first route only after the architecture decision and explicit implementation approval.

## Preserved development branch history through b33fba2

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

## Valemere · first environmental build

Read C:/WarlockStory_Handover/art_direction/README.md and inspected approved_environment.webp. Verified SHA-256 on both copies. The WebP remains internal and outside Content and Git. Updated the active branch's AGENTS.md, visual authority and roadmap. Blender 5.3 --background --factory-startup --python-exit-code 1 --python Scripts/Valemere.py wrote an editable library, FBX and placement manifest after a tuple unpacking correction. ValeImport.py and ValeMap.py ran in the UE 5.9 Python commandlet with -NullRHI and ValePaint.py with -RenderOffscreen -AllowCommandletRendering. All 16 meshes imported and the 96 × 76 m study opened. The initial -ValeCheck reached five stops including both zoom limits before the north path hit a house footprint. Visual review identified overly bright roof variation, angular pine silhouettes and an overlapping directional-light priority. First build retained as an incremental checkpoint.

## Valemere · route and visual corrections

Reworked site placement, roof variation, fir branches, lighting priorities and the angle of the ruined arch. The first regeneration was stopped by the level protection check. Verified the saved study before permitting its exact hash. ValeMap2 saved with no transient Recast actor. Vale3 then passed all 21 stops with 752.6 cm of height variation in editor standalone at 1720 × 720. This is an earlier route, before moving the last camera back to include the whole entrance.

Reviewed the captured frames. Branches came through a roof, the outcrops looked capped, the sky showed through at the terrain edge and the stairs caused the crypt to fade from the front. Increased canopy clearance, authored fractured beds of stone, extended the terrain collar and fixed the facade approach test. Rebuilt from checkpoint f1366ab. These changes affect only the study and its presentation.

```powershell
$blender='C:/Program Files/Blender Foundation/Blender 5.3/blender.exe'
& $blender --background --factory-startup --python-exit-code 1 --python "$PWD/Scripts/Valemere.py"
& $blender --background --factory-startup "$PWD/Assets/Valemere/Valemere.blend" --python-exit-code 1 --python "$PWD/Scripts/ValePreviews.py"
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' "$PWD/EldermereTheAccursed.uproject" "-ExecutePythonScript=$PWD/Scripts/ValeRebuild.py" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -RenderOffscreen -AllowCommandletRendering -DDC=NoShared -NoSound -NoSplash "-abslog=$PWD/Saved/Logs/ValeRebuild.log" '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
./Scripts/Build.ps1 -Package -Valemere
./Scripts/VerifyVale.ps1 -Label Valemere
```

These are generation records. Reuse the checked-in assets for normal builds. Regeneration replaces generated meshes and materials. Work in a clean isolated checkout, check in edits first and validate the exact prior level hash before replacing a study. The generator cannot replace an arbitrary map.

Blender 5.3.1 produced 16 FBX files, 2,008 mesh placements, 191 collision entries before edge walls, 19 local lights, one .blend and 16 Cycles previews. Import, paint and map checks passed. UE reported 2,229 actors at save. Development Editor and Game builds succeeded. The build tool flagged the newer MSVC 14.52 compiler and an engine Fab plugin dependency. The Windows cook itself reported zero errors and warnings. BuildCookRun succeeded. The staged ValemereImages pass reached 21 stops with 706.1 cm of vertical variation. Reviewed the roof clearance, both zoom extremes, the arch and the now visible crypt stairs and facade.

ValemereNative and ValemereTSR passed all stops without a measured frame over 16.67 ms. The former averaged 86.98 FPS at 11.50 ms (P99 12.63, max 14.81). The latter averaged 122.98 FPS at 8.13 ms (P99 9.46, max 11.49). See Valemere.md for settings and limits. Unreal logged an unavailable CsvProfilerToolset registration. Timings use the game's monotonic clock independently of that tool.

./Scripts/VerifyVale.ps1 -Label Valemere -RangeOnly passed ValemereAction, ValemereWalk, ValemereCast and ValemereBond in the new package. Pause delta 0.000000000 over 0.45 s, 89.4 cm palm travel, 90.0 cm recovery, beast contact at 0.41 s and recovery at 0.87 s. The automated checks do not exercise the desktop shortcuts, physical mouse feel, user quit confirmation or live large encounters on the trail.

./Scripts/Report.ps1 generates Development.html. ./Scripts/CheckValeReport.ps1 passed the local report asset, import, route, scale, resolution and measurement checks with 46 media references. Logs and previews remain under Saved locally. Authorised stages and the environmental study are ready for owner review. No remote changes.

## Magic Resource Revision v1.0 · design integration only

Read all seven supplied Markdown files including README in C:/WarlockStory_Handover/magic_resource_revision alongside 13 magic_system files, seven arpg_conversion files, art_direction/README.md and its internal reference. Copied the revision unchanged to the isolated worktree. ./Scripts/CheckMagicDesign.ps1 passed seven SHA-256 comparisons, 42 matching spell names by school and role and six matching recipe pairs. Only Oblivion's Remains contains a generator. This is a document check. No runtime resource, tuning or introductory loadout change was made. Sanguine Drain addition approved, further scope gated by Q37. See MagicSystem.md and OpenDecisions.md.

## Valemere · cottage and roadside detail

Kept the previous local views under Saved/Review/BeforeCraft for comparison. Built a new Blender source and 16 FBX exports, with six geometry revisions to Hall, Byre, Cartway, Beacon, Crypt and Ruin. Updated the triangle inventory. Repeated the Valemere.py and ValePreviews.py Blender commands above. Both exited successfully. Compared Layout.json against the prior Git version. Sites, blockers, lights, start and palette remained identical. Repeated the UE Python commandlet above with Scripts/ValeRefresh.py and Saved/Logs/ValeRefresh.log. Import, paint and level byte comparison passed. L_ValemereStudy.umap retained SHA-256 0B9E99ED3723AEE2AC04CB6647B9F92E5B5E649A84E7A28A19FF5B77257A790E.

./Scripts/Build.ps1 -Package -Valemere *> Saved/Logs/CraftBuild.log succeeded for the editor and game targets. The Windows cook reported zero errors and warnings. The existing MSVC preference and engine Fab dependency warnings appeared outside the cook. No C++, spell tuning, source packages, campaign data or original backups were edited. The first report check rejected a stale commit list as intended. Regenerated the interim report with the current local branch and checked it against the previous Valemere logs.

./Scripts/VerifyVale.ps1 -Label Craft and ./Scripts/VerifyVale.ps1 -Label Craft -RangeOnly completed with exit 0. The image pass recorded 706.1 cm of vertical range. Both timed walks and the capture walk reached all 21 stops. Checked 16 ultrawide PNGs, the settlement comparison and both zoom limits. Native 71.39 FPS, 14.01 ms mean, 16.90 ms P99 and 36/2,303 over budget. At 75% TSR 96.91 FPS, 10.32 ms mean, 13.39 ms P99 and 0/3,114 over budget. Native performance regressed relative to the prior run. No controlled attribution. Action, Walk, Cast and Bond passed. See Valemere.md for measured settings and limitations.

At the owner's request, further rendering and GPU load tests paused. No user game or desktop process was closed. One GPT-6.3 Astra medium subagent prepared an optional shader optimisation. Saved its exact diff as Scripts/Experiments/ValePaint.patch and verified the live generation source still matches f0616fa. git apply --check Scripts/Experiments/ValePaint.patch passed. Ran this offline CPU check on both versions.

```powershell
& 'C:/Program Files/Blender Foundation/Blender 5.3/5.3/python/bin/python.exe' -B Scripts/CheckValeShader.py 'C:/Program Files (x86)/Windows Kits/10/bin/10.0.26100.0/x64/dxc.exe'
```

Both surface and soil passed DXC ps_6_6. This checks syntax and does not verify Unreal integration, image parity or GPU speed for the candidate. Expanded ./Scripts/CheckMagicDesign.ps1 also confirmed 21 NPC rows, nine ultimate names by bond and three passive names. ./Scripts/Report.ps1 and ./Scripts/CheckValeReport.ps1 -Label Craft passed with 48 media references, current captures, updated inventory and gameplay evidence.

### 28 December 2026 · Valemere roadside study

* Added the Blender subagent's loaded cart, blank waypost and broken wheel. Built six exposed banks, 110 ferns and 14 root runs in three terrain groups. The six meshes total 26,505 exported triangles. Added three simple blockers. No source gameplay changes or C++ build.
* Shared the terrain functions between generation and placement. Compared 79,605 half-metre grid points against 3f311b0 with exact agreement. Moved a verge away from a branch of the path, fixed the bank verification scene reset and repositioned the cart after the first site showed 17 cm variation. Final maximum sampled support penetration was under 5 cm for each prop. Blender FBX reimport, script parsing and placement checks passed.
* [Commands and evidence checks](Testing.md#roadside-study--rendering-disabled). The initial Unreal startup failed before map edits with a TNotNull error using extra -NoShaderCompile -NoAsyncLoadingThread -corelimit=2 -MaxWorkerThreads=2 options. Retried without those options. RoadsideImport2.log recorded both six meshes with three blockers and map save success. Authoring warnings included TextureGraph and Recast. A separate headless game process with an isolated profile passed all 21 stops, 705.7 cm elevation and 1,152 obscured frames in RoadsideWalk.log. This establishes navigation on that route only.
* Updated the local report with a measured route diagram and three mesh projections. Report check passed. Existing screenshots, launchers and GPU timings still refer to the earlier package. No new renders, packaging or GPU benchmark while the owner plays. Verify visual grounding, obstruction fading and cost before rollout.

### 28 December 2026 · Fitted crypt and cottage workyards

Measured the old bottom tread at 96 cm above the hillside at its centre, with 62 cm of air below the stone. Replaced the level's crypt mesh with a reversible variant with nine split stone steps, kerbs and grounded masonry. Imported the Blender subagent's woodpile, chopping block and rain tub. Placement checks put all sampled supports within 2.6 cm of the triangulated terrain after rejecting a steeper site. Blender source and FBX reloads passed.

[Commands](Testing.md#crypt-and-workyard-verification). ApproachImport.log failed on an unavailable Python break_hit_result binding before the level save. Switched to HitResult.to_tuple(). ApproachImport2.log exposed the existing door blocker overlapping the last tread centre by 3.5 cm. Matched the existing cursor filter and tested the door separately. ApproachImport3.log confirmed map save and 27 collision probes. Updated the deprecated trace enum to ECC_VISIBILITY. ApproachVerify.log confirmed the same door and probes after reload without writes, with maximum centre-line height error reported as 0.0000 cm. ApproachWalk.log passed all 21 headless stops across 705.7 cm elevation with a fresh profile. Report checks passed for the drawings, imports and logs. No C++ edits, compilation, new screenshots, package or GPU measurements. Actual stair traversal, visible foot placement and graphics review remain open.

### 28 December 2026 · Well court and southern footpath

Moved the southern fence and blocker off the approach, leaving at least 1.08 m clearance from the sampled centre line. Replaced one lantern and well, moved seven tufts and added 74 well flags and 19 approach stones. The first paving check found a 7.36 cm high stone sample at the fence. Lowered the rubble and verified both paving groups and the three Blender subagent assets by reopening the sources and reimporting the FBXs.

[Commands and test procedure](Testing.md#village-well-and-southern-footpath). GreenBuild and GreenFloorBuild succeeded with the existing compiler preference and Fab dependency warnings. GreenImport and GreenImport2 could not get a positive terrain hit in the editor commandlet with either trace mode. Kept residual obstruction checks in the editor and added mandatory positive ground checks to the game test. GreenImport3 recorded five imports, correct lantern alignment, fence collision and map save. The game loaded the saved map with NullRHI and an isolated profile for each route.

* GreenDetails.log passed 29 stops, 859.7 cm elevation range, all 25 ground traces and three walkable CryptSlope contacts including the descent.
* GreenWalk.log passed the original 21 stops with 705.7 cm elevation range. The report validator checked both logs, the new geometry drawings, route plan and imports.
* No gameplay changes outside the optional test. No graphics profiling, new rendered views or repackaging while the owner plays. Character contact is a collision check. Foot animation, visual scale and shading remain unreviewed.

## 2026-12-28 · dev/valemere-exploration readiness check

Fresh isolated checkout at the source snapshot named in the [review guide](../README.md). Follow the build and test command blocks there to reproduce. Prepared 26 local engine dependencies. Built Win64 Development Editor and game with UE 5.9, cooked and packaged successfully. ReviewWalk passed offscreen at 860 × 360 with 50% requested resolution scale. ReviewAction, ReviewCast, ReviewBond and ReviewRestart passed with NullRHI, including restart binding persistence. Each final check reported TRIAL PASS and process exit 0. ReviewTrail passed with 21 stops and 705.7 cm elevation. ReviewDetails passed with 29 stops, 859.7 cm elevation, 25 walkable floor hits and three stair contacts. Both Valemere checks used NullRHI. They validate route traversal and obstruction detection only. The build reported non-preferred MSVC 14.52 and a Fab dependency warning for ToolsetRegistry. Neither prevented packaging.

Source and content hashes were checked against the local prototype. Five generated art previews were excluded. No gameplay changes, interactive visual sign-off or fresh performance capture. See README for historical measurements and limitations.

## 28 December 2026 · M1 · Merged range and Valemere

Fetched main and both refs, saved the local two-agent rule, created safety/pre-demo-main-0c5b773 and used git merge --no-ff --no-commit origin/dev/valemere-exploration. Merge 0fbb09a has parents 0c5b773 and b33fba2. Resolved five text conflicts by retaining current design, restoring the agent rule and preserving practice notes separately. Verified git diff against both parents for all 30 design files and prototype content respectively. Archive unchanged at baed84a. In a clean detached worktree ran ./Scripts/PrepareRig.ps1, ./Scripts/Build.ps1 -Valemere -Package, then the README Smoke.ps1 sequence with M1 labels. Win64 editor/game and packaging passed. Walk, Action, Cast, Bond, Restart, Trail and Details all returned exit 0. Fresh profiles isolate practice. Non-preferred MSVC warning. No new performance claims. See [demo notes](Demo.md) for launch steps, scope and limitations.

## 28 December 2026 · M2 · Opening and campaign isolation

Added DemoJourney, JourneyOpening, JourneySave, JourneyCheck, the demo scripts, controller, HUD, range and casting guards, config and module dependencies. Read archived routing, Black Dawn continuity and compatible spell rules. Used the merged assets and local Epic template. No new external content. Full ./Scripts/Build.ps1 -Valemere -Package and ./Scripts/DemoTest.ps1 -Name M2 passed with an isolated new character, gameplay-camera sequence, task, escort, flight, fall and travel at 70 HP / 100 MP. The first build diagnosed include ordering despite linking. Fixed headers and precision warnings. Rebuilt using ./Scripts/Build.ps1 -Game and staged the hash-verified Win64 Development executable over the unchanged cook. ./Scripts/DemoTest.ps1 -Name M2B passed. This same compile, executable refresh and test procedure applies to subsequent code-only builds unless otherwise stated. See [demo notes](Demo.md) for launch steps, scope and limitations.

## 28 December 2026 · M3 · Single-slot Void Bolt and crypt combat

JourneyCombat, opening, HUD, spell impacts and check driver now enforce starter access. Initial M3 test incorrectly expected one usable slot at the farm. Fixed that assertion. Both M3B and M3Mana (-Recovery) passed on the code-only Windows refresh. Verified dodge before acquisition, practice selection isolation, one usable slot, wall rejection, miss without credit, creature kill and XP. Isolated depleted-mana test finished at 24 MP with the provisional cap. Full death and backup tests follow later. See [demo notes](Demo.md) for launch steps, scope and limitations.

## 28 December 2026 · M4 · Crypt seal and combat gallery

Updated JourneyCombat, DemoJourney, JourneyCheck and SpellEffects. Rebuilt and staged the code-only package. ./Scripts/DemoTest.ps1 -Name M4 passed. The walk reached the elevated altar and persisted its loot, missed and retried the non-enemy seal, crossed the gate, defeated two foes and committed the gallery checkpoint at 85 XP. No direct save edits or practice grants. See [demo notes](Demo.md) for launch steps, scope and limitations.

## 28 December 2026 · M5 · Corrupted Stag and saved Void Hunger

Added JourneyStag and updated JourneyCombat, DemoJourney and JourneyCheck. ./Scripts/DemoTest.ps1 -Name M5 passed after the code-only Windows build. Four distinct attack warnings fired in one encounter. The victory snapshot stored 205 XP, passive and entitlement together. HP remained 25.8 and MP 100. A repeated claim attempt did not duplicate gold or grant a second spell. Save interruption and full branch coverage remain separate tests. See [demo notes](Demo.md) for launch steps, scope and limitations.

## 28 December 2026 · M6 · Checkpoint recovery, inventory and surface escape

Updated JourneySave, DemoJourney, JourneyOpening and JourneyCheck. The normal M6 route passed. The first backup runs timed out at death. Corrected the test driver and invalidated stale source timestamps in the isolated worktree. The same timestamp issue meant the earlier M2B run reused the M2 executable. Later builds recompiled the controller and route. ./Scripts/DemoTest.ps1 -Name M6C and ./Scripts/DemoTest.ps1 -Name M6Retry -Recovery both passed. Death at stag restored a pre-boss snapshot with full pools and rolled back consumed loot. Tested ignored pending file, corrupt latest, unsupported future version, failed illegal entitlement validation, manual save gating, unclaimed victory reload, no duplicate rewards, separate escape save, fourth slot assignment and unequip revocation. These are simulated storage failures, not power loss tests. See [demo notes](Demo.md) for launch steps, scope and limitations.

## 28 December 2026 · M7 · Valemere descent and first resident

Added JourneySurface and updated objectives, test automation and capture options. Code-only Windows refresh. ./Scripts/DemoTest.ps1 -Name M7 and ./Scripts/DemoTest.ps1 -Name M7Restore -Recovery both returned 0. A new character followed the route through eight surface landmarks, triggered the resident and saved stage 16. Recovery also reloaded an unfinished historical sequence and restarted an interrupted boss attempt. These runs used NullRHI. Graphics and timing are separate. See [demo notes](Demo.md) for launch steps, scope and limitations.

## 28 December 2026 · M8 · Windows demo delivery and scoped acceptance

Full ./Scripts/Build.ps1 -Valemere -Package succeeded on UE 5.9, Win64 Development. Visual Studio compiler 14.52 remained non-preferred and JourneyCombat emitted C4305 colour literal warnings. The code-only timestamp issue is superseded by the full package. Added mouse creation controls and refined the scene, dialogue overlays, crypt bed and readability checks. Added persisted-record assertions and an optional lower-load launcher. Ran the commands in Docs/Demo.md. All seven M8 practice checks passed, including action pause, cast, binding restart, three bonds, walk and both outdoor paths. New campaign and recovery checks passed with 16 and 18 consistent autosaves respectively. Capture completed with 19 local screenshots. Inspected creation, woodland, fall, crypt, boss and arrival. Native and scaled runs completed at 3440 × 1440 under shared GPU load. The isolated build was copied into a new ignored Saved/ValemereBuild in the main workspace and all 41 files matched by hash. No campaign saves or restricted Epic content were committed. Archive remains baed84a. Automated checks cover the standard route, not exhaustive manual acceptance. The additional M8Light run from the main workspace passed with 16 verified autosaves. See the measurement table and D01–D12 results. See [demo notes](Demo.md) for launch steps, scope and limitations.

## 28 December 2026 · v0.1.1 Windows stabilisation

Started at 5f38c5f in an isolated worktree. Recorded separate profiling (22e205d) and gameplay/launcher (d17b7d2) commits. Built the two-map Win64 package. Verified the manual retry stream, independent characters, interruption recovery, reserved controls, pause and accessibility options. Engine CSV probes hit a shutdown failure. Removed that switch and measured clean non-CSV runs separately. The [release record](Stabilisation011.md) has commands, configuration, measurements, D09 and D12 limitations, changed files and outstanding review. Preserve the original player directory. Await owner feedback.

## 28 December 2026 · Playable Demo v0.2

Fetched and fast-forwarded main to c05c69c194d781807c8e66eaada80f544c181651. Reviewed the v0.2 package, art reference locally, prior requirements and v0.1.1 proof. Used dev/demo-02 in a separate worktree. No first-person branch merge. No change to engine, gameplay scope or source design packages.

- db5b4ed adds four articulated character outfits, market and harvest objects, original Tarn and stag assets and clips. 73f4ecb builds the modular kit and nine-area plan. 4a1b462 connects the route, story, equipment, camera, travel, save namespace, visual combat presentation and tests. ebe53ba finishes the cutaway map and makes review coverage explicit.
- Ran PrepareRig for the 26 local UE dependencies. Background Blender 5.3 and the project builders produced the [registered assets](AssetRegistry.md). UE 5.9 commandlets used `UnrealEditor-Cmd.exe <project> -ExecutePythonScript=<script> -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -NoCompile -DDC=NoShared -NoSound -NoSplash`. People02Pose succeeded after dropping an unnecessary plugin argument. Stag material editing needed `-RenderOffscreen -AllowCommandletRendering` after the NullRHI attempt failed. Offscreen People02Import and Stag02Import succeeded. Road02Import and CryptMap ran with `-NullRHI`. The final generator reported 1,372 level actors including collisions and scenery.
- Used [the release commands](Demo02.md#build-and-reproduce). The first package passed CryptFirst, CryptRecovery and BenchmarkArt. Kept its package locally. A second package passed Route02, Recovery02 and Views02 plus all seven practice cases below. The last package changes only non-colliding rock shelves and fog from that version. BuildCookRun returned 0 in 77.25 s. FinalRoute, FinalRecovery and FinalViews passed. 34 required frames captured. The gallery can be regenerated with `./Scripts/Review02.ps1 -Frames <capture-folder> -Native Saved/Logs/Native02Run.txt -TSR Saved/Logs/TSR02Run.txt -Output <new-folder>`.
- Staged from the checkout root with `./Scripts/Stage02.ps1 -WindowsPackage .tools/Demo02/Saved/BriarhavenBuild/Windows`. 41 files verified. Legacy M8 and v0.1.1 executables still present. No owner save used. The release, captures and test logs remain local. [Section timings, scope, limitations and approval status](Demo02.md).

```powershell
$fixed = @('-benchmark','-fps=60','-benchmarkseconds=90')
./Scripts/Smoke.ps1 -Valemere -Name D02Walk -Width 860 -Height 360 -Scale 50 -Extra (@('-WalkCheck') + $fixed)
foreach ($case in 'Action','Cast','Bond') {
    ./Scripts/Smoke.ps1 -Valemere -Headless -Name "D02$case" -Width 1720 -Height 720 -Extra (@("-${case}Check") + $fixed)
}
./Scripts/Smoke.ps1 -Valemere -Headless -Name D02Restart -Width 1720 -Height 720 -Extra (@('-CastCheck','-ReadKeys') + $fixed)
$walk = @('-ValeCheck','-benchmark','-fps=35','-benchmarkseconds=100')
./Scripts/Smoke.ps1 -Valemere -Headless -Name D02Trail -Width 1720 -Height 720 -Extra $walk
./Scripts/Smoke.ps1 -Valemere -Headless -Name D02Details -Width 1720 -Height 720 -Extra ($walk + @('-ValeDetails'))
```

## 28 December 2026 · v0.2 UI review

Worked in the separate dev/demo-02 checkout from 9f8336e. 1fa509e adds original procedural interface art, the licensed heading font and provenance. adde741 adds the UMG presentation, controller integration, camera preview, travel card, isolated launcher and checks. The prior HUD had duplicated layout and pointer arithmetic. Moved screen panels to a native widget with shared hit rectangles. Retained world projection and practice presentation in the controller and HUD. This changes no combat or save rules.

Authoring used the project-local Python packages in Saved/UIAuthor, then `python Scripts/Vellum.py`. Prepared the rig earlier in the v0.2 checkout. First editor compile flagged a Grounds.cpp include order issue, corrected before the full pass. The first packaged benchmark passed. The first full gallery missed the death frame despite successful gameplay checks. Fixed the capture guard and ran both resolutions again. [Build commands, measured results, capture evidence and limitations](Interface02.md). The seven earlier practice invocations were repeated with the UIV prefix. Staged with `./Scripts/Stage02.ps1 -InterfaceBuild -WindowsPackage .tools/Demo02/Saved/BriarhavenBuild/Windows` at the main checkout. No owner profile was opened or converted. Owner review is pending.

## 28 December 2026 · v0.2.1 guided introduction

Merged design 38933e9 into local main at ab4cd9a, retaining the three earlier UI commits. Worked in .tools/Demo02 on dev/demo-02. Verified the archived Hearth files by Git blob hash before committing 03dc519. Implemented the map, checkpoint data, journal, tracker, navigation cues, revised HUD and control handling, voice and skeletal performances in e1ac9a9. The existing EJourney state remains authoritative. Previous installations and campaign profiles were preserved.

[Commands, failures, corrections, stage mapping and results](Guide021.md). Editor and Win64 Development passed. GuideCore and GuideRoute passed with 19 validated autosaves each, including interrupted transitions, death retry, unclaimed reward and separate manual history. All seven practice checks passed. Captured 55 ultrawide frames and collected 45 local review images. The unfocused audio device was muted even though all three cues started. No additional performance benchmark. Human review remains open.
