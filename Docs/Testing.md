# Local test procedure

## v0.3 solo

Follow [Beyond](Beyond.md) for controls and [Review03](Review03.md) for exact checks, limitations and profiling. All automation must use disposable Route directories. Never supply owner saves to test fixtures. For distribution verify the two frozen ZIPs against [their own manifests](PrivatePlaytests03.md).

For the current build use the [v0.2.3 route, wardrobe, atlas and timing checks](Playtest023.md). Use disposable profiles. Keep the performance pass separate from rendered screenshot collection.

Use PowerShell 7 from this worktree with the local UE 5.9 installation. Scripts/Smoke.ps1 creates an isolated user folder for every process. The checks run inside a standalone game world. A nonzero process exit, load failures or missing TRIAL PASS fail the run. Read Saved/Logs/<name>.log for individual assertions. Screenshots are written only when ReviewDir is supplied.

```powershell
./Scripts/PrepareRig.ps1
./Scripts/Build.ps1
./Scripts/Smoke.ps1 -Editor -Width 1720 -Height 720 -Name Traverse -Extra @('-WalkCheck',"-ReviewDir=$PWD/Saved/Review")
```

WalkCheck projects a known point back through the actual viewport, validates the path, rejects out-of-bounds and wrong floors and checks the HUD exclusion. It drives the character through a gate and back, climbs and descends both approaches, checks occluder counts, endpoints, zoom, dodge cooldown, lock and obstacle sweep. No keyboard movement input is mapped. Inspect rendered captures for actual visibility. The scripted checks do not use physical mouse or keyboard hardware.

After saving the development level, run Scripts/RefreshNavigation.py via UnrealEditor-Cmd as recorded in DevelopmentLog.md. Repeat traversal on the packaged game before distribution. Run ./Scripts/Report.ps1 'current status' to rebuild Development.html.

## Cast in motion

Run ./Scripts/Smoke.ps1 -Editor -Name Casting -Width 1720 -Height 720 -Extra @('-CastCheck') followed by the same command with -Name Restart -Extra @('-CastCheck','-ReadKeys'). These two checks share only Saved/Review/KeyRestart for preferences. The first uses four synthetic timing entries. They have no campaign content, damage or unlock effects. The second checks the persisted middle mouse and V assignments. The ordinary play profile is separate.

## Windows package

Run ./Scripts/Build.ps1 -Package and then ./Scripts/Validate.ps1 -Label Windows from PowerShell. This calls the nested staged game executable. The traversal, casting and bond checks use -benchmark -fps=60 -benchmarkseconds=90 for deterministic time. They intentionally bypass human hardware events. The bond tests populate, switch and reload training profiles only. Forced slot and candidate-list injection simulates a malicious gear grant. There is no implemented inventory, NPC casting system, or campaign save round trip here.

PerfCheck is independent and unrestricted. It ignores the first five seconds and records monotonic wall times for about twenty seconds per setting. The test uses a moving melee encounter with two initial servants, active enemies, repeated attacks, damage numbers, multiple Niagara systems and resource replenishment. The camera stays by the gate. Rendering is offscreen with sound, VSync, motion blur and dynamic resolution off. Screen percentages 100 and 75 use TSR. CPU and GPU presentation latency are not independently timed.

The optional final test captures every second frame of the fixed 30 Hz bond run. Scripts/Reel.py uses local Blender 5.3 in background mode to encode these actual Unreal images. No video capture during measurement. Use a new label for repeats to keep logs and clip sequences distinct.

## Pause and attack patch

After a full cook and a change confined to C++, use ./Scripts/Build.ps1 -Package -ActionPatch to stage a new copy under Saved/ActionBuild/Windows with the existing cooked data. ./Scripts/CheckActions.ps1 -ActionPatch -Label Motion checks the staged game. It drives FInputKeyEventArgs through the real controller, waits using a core ticker while paused, verifies the simulation time, tests interaction blocking, enters options, toggles overhead bars, resumes and checks hand positions, beast contact and recovery. It also repeats casting, the three bonds with a 30 Hz recording, and traversal. The grimoire and rebinding take Escape priority. Physical pointer clicks, quit confirmation and window-manager behaviour remain manual acceptance checks.

## Valemere

From the isolated ARPG worktree in PowerShell 7 with the local UE 5.9 template subset prepared, run the following. The normal build uses the saved .umap and .uasset files. Regeneration is unnecessary.

```powershell
./Scripts/Build.ps1 -Package -Valemere *> Saved/Logs/CraftBuild.log
./Scripts/VerifyVale.ps1 -Label Craft
./Scripts/VerifyVale.ps1 -Label Craft -RangeOnly
./Scripts/Report.ps1 'Local Valemere review'
./Scripts/CheckValeReport.ps1 -Label Craft
```

The first check uses the staged game at 3440 × 1440, automatic zoom changes, an isolated temporary user folder, no audio and offscreen D3D rendering. Images uses a fixed 35 Hz simulation with 16 capture points. Native and TSR run separately with real elapsed time, VSync, motion blur and dynamic resolution disabled. The game records the measured resolution and CVar settings. Require a pass in each log. Movement uses the normal route solver, ground traces and projected cursor checks for unobstructed on-screen destinations. Validate 21 stops, height variation, at least one camera fade and both zoom limits. A fade count records frames with any faded object, not hidden player frames. Walk-time samples start after the first two stops and include camera settling. These are game frame intervals, not isolated GPU times or presented frames.

The RangeOnly switch checks the courtyard in the same package. It tests pause, attacks, navigation, casting and all three bonds independently from the terrain route. Physical mouse feel, the visibility of every spur, combat under every tree and visual sign-off require separate review.

## Magic revision · deferred acceptance plan

After explicit implementation permission, verify all 42 IDs and fixed roles, four freely assigned standards, affinity and rune restrictions, moving casts, cancellation and cooldown-only NPCs. Test misses, repeated targets, simultaneous capped gains, combat regeneration, curse successes and per-cast limits, selected undead upgrades and one-time summon payments. Check Drain investment, mana and health ticks, reversal and HP exemption. Separate high from extreme lethal casting costs. Verify one harvest per corpse, timed Sight, Ward and Link cooldowns, no recursive damage and nine individually gated ultimates. Verify six pairs, atomic consumption, averages, owner credit and saved discovery. Test the generator grant once at fusion activation, no extra cost or chaining and no duplicate grant on later hits. Live cooperative cases await separate authorisation. Defer final introductory assertions until Q37. No revised gameplay test is claimed.

## Low-load checks and next material experiment

Run ./Scripts/CheckMagicDesign.ps1 with the supplied handover present. This compares the local design and source catalogues without starting Unreal. CheckValeShader.py accepts a Windows SDK dxc.exe path. It compiles standalone pixel shader wrappers using the material generator on the CPU. It does not start Unreal, render pixels or time a GPU.

The packaged visual pass uses the committed ValePaint.py. Scripts/Experiments/ValePaint.patch is an unapplied optimisation candidate for that script. In a separate scratch worktree after GPU work is permitted, repeat a warm unchanged run, check and apply the candidate there, regenerate materials, recook and compare identical camera stops and both rendering scales under the same load. Compare the screenshot pairs and frame-time percentiles. Do not assume the shader is the bottleneck or replace the verified package until the comparison supports it.

### Roadside study · rendering disabled

Run from the isolated worktree. Blender generators write their corresponding editable assets. Use a working copy for regeneration. Run ValeDressing under plain Python for a read-only placement check. The Unreal import is guarded against overwriting unknown map edits. See [architecture](TechnicalArchitecture.md).

```powershell
$root=(Get-Location).Path
$b='C:/Program Files/Blender Foundation/Blender 5.3'
$py="$b/5.3/python/bin/python.exe"
$ue='F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$p="$root/EldermereTheAccursed.uproject"
& "$b/blender.exe" --background --factory-startup --threads 1 --python-exit-code 1 --python Scripts/ValeRoadside.py -- --verify
& "$b/blender.exe" --background --factory-startup --threads 1 --python-exit-code 1 --python Scripts/ValeBanks.py
& $py -B Scripts/ValeDressing.py
$common=@('-NullRHI','-NoSound','-NoSplash','-unattended','-DDC=NoShared','-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False')
& $ue $p "-ExecutePythonScript=$root/Scripts/ValeDressing.py" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities @common "-abslog=$root/Saved/Logs/RoadsideImport2.log"
& $ue $p /Game/Valemere/L_ValemereStudy -game -ValeCheck -ResX=1720 -ResY=720 -ForceRes -windowed -benchmark -fps=35 -benchmarkseconds=100 "-UserDir=$root/Saved/Review/Profile-$([guid]::NewGuid().ToString('N'))" @common "-abslog=$root/Saved/Logs/RoadsideWalk.log"
& $py -B Scripts/ValeSurvey.py
& "$b/blender.exe" --background --factory-startup --threads 1 --python-exit-code 1 --python Scripts/ValeRoadsideViews.py
./Scripts/Report.ps1 'Roadside study · Six meshes imported. The updated Unreal map passed the 21-stop headless walk. Visual review and repackaging are pending.'
./Scripts/CheckValeReport.ps1
```

On the development PC the Unreal processes ran hidden at BelowNormal priority with affinity mask 12. Confirm NullDrv in each log, six meshes and three blockers in the import log, then 21 distinct route stops and a pass in RoadsideWalk.log. The fixed simulation step is not a frame rate measurement. Report validation also requires the prior Craft evidence on this workstation.

### Crypt and workyard verification

Reuse the paths, common arguments and low-priority process settings in the roadside section. The first two commands regenerate the original project assets and are unnecessary for checking a saved map. On an already dressed level the Unreal script only verifies. ApproachImport3.log recorded the initial successful save. Run the same command again with ApproachVerify.log for the read-only check.

```powershell
& "$b/blender.exe" --background --factory-startup --threads 1 --python-exit-code 1 --python Scripts/ValeWorkyard.py -- --verify
& "$b/blender.exe" --background --factory-startup --threads 1 --python-exit-code 1 --python Scripts/ValeThreshold.py
& $py -B Scripts/ValeApproach.py
& $ue $p "-ExecutePythonScript=$root/Scripts/ValeApproach.py" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities @common "-abslog=$root/Saved/Logs/ApproachVerify.log"
& $ue $p /Game/Valemere/L_ValemereStudy -game -ValeCheck -ResX=1720 -ResY=720 -ForceRes -windowed -benchmark -fps=35 -benchmarkseconds=100 "-UserDir=$root/Saved/Review/Profile-$([guid]::NewGuid().ToString('N'))" @common "-abslog=$root/Saved/Logs/ApproachWalk.log"
& "$b/blender.exe" --background --factory-startup --threads 1 --python-exit-code 1 --python Scripts/ValeRoadsideViews.py
& $py -B Scripts/ValeSection.py
./Scripts/Report.ps1 'Valemere · Fitted crypt steps and three workyard props imported. Collision and the 21-stop route passed with rendering disabled. Stair traversal and visual review pending.'
./Scripts/CheckValeReport.ps1
```

The stair check uses three visibility traces per tread at the centre and ±78 cm across. It ignores TallBlock actors for ground selection like the runtime cursor, then tests the closed door independently. The headless route is a separate regression test and does not reach the door. No rendered evidence is implied by the SVG drawings.

### Village well and southern footpath

Use the same working directory, Blender, Python, UE, project and common arguments as the roadside check. On the development PC Blender used one thread and the hidden Unreal processes used BelowNormal priority and affinity mask 12. Run generation only in an authoring copy. The saved map is already dressed.

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' EldermereTheAccursedEditor Win64 Development "-Project=$p" -NoHotReload -MaxParallelActions=1 -NoUBA
& "$b/blender.exe" --background --factory-startup --threads 1 --python-exit-code 1 --python Scripts/ValeWell.py -- --verify
& "$b/blender.exe" --background --factory-startup --threads 1 --python-exit-code 1 --python Scripts/ValeWattle.py -- --verify
& "$b/blender.exe" --background --factory-startup --threads 1 --python-exit-code 1 --python Scripts/ValeGreenStones.py
& $py -B Scripts/ValeGreen.py
& $ue $p "-ExecutePythonScript=$root/Scripts/ValeGreen.py" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities @common "-abslog=$root/Saved/Logs/GreenImport3.log"
$route=@('/Game/Valemere/L_ValemereStudy','-game','-ValeCheck','-ResX=1720','-ResY=720','-ForceRes','-windowed','-benchmark','-fps=35','-benchmarkseconds=100')
& $ue $p @route -ValeDetails "-UserDir=$root/Saved/Review/Profile-$([guid]::NewGuid().ToString('N'))" @common "-abslog=$root/Saved/Logs/GreenDetails.log"
& $ue $p @route "-UserDir=$root/Saved/Review/Profile-$([guid]::NewGuid().ToString('N'))" @common "-abslog=$root/Saved/Logs/GreenWalk.log"
& $py -B Scripts/ValeSurvey.py --green
& "$b/blender.exe" --background --factory-startup --threads 1 --python-exit-code 1 --python Scripts/ValeRoadsideViews.py
./Scripts/Report.ps1 'Valemere · Southern footpath open. Five meshes imported. Both walks passed with graphics disabled, including the crypt ascent and descent. Rendered review and repackaging pending.'
./Scripts/CheckValeReport.ps1
```

Expect 29 stops, 25 walkable ground hits and stair contacts at stops 20, 21 and 22 in GreenDetails.log. GreenWalk.log must still pass 21 stops. The fixed timestep is for simulation checks only. Keep any future detail screenshots in a separate ReviewDir to avoid overwriting the original timed-route gallery.
