# Local test procedure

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
