# Testing

See [DevelopmentLog.md](DevelopmentLog.md) for Phase 0 build results and [README.md](../README.md) for the build command.

In Phase 0, the Win64 Development Editor target compiled and linked. Unreal then loaded the module and exited successfully during a headless project-only package check.

## Phase 1 results

- Passed `WarlockStory.Standalone.Movement` in a separate single-player game process on `L_MovementGym`. The test sent keyboard and mouse events through the player controller, then verified forward movement, right strafe, sprint speed and recovery to walk speed, crouch and camera height, standing, jumping and landing, and mouse yaw and pitch.
- Passed `WarlockStory.Standalone.InteractionAndResources` on the same map. It sent E through the player controller and verified range and facing, a focused prompt, one use while held, health and mana changes, rejected over-budget spending, zero bounds, and refilling.
- The initial movement run used NullRHI. The follow-up passed both tests in a standalone offscreen D3D12 game with the resource HUD assigned. Manual HUD appearance and hardware input capture were outside the automated checks.

## Pending Phase 1 acceptance checks

- Playtest sprint and dodge feel, including under network latency. Check animated body presentation after production assets are available.
- Validate private campaign sessions, the tutorial gate, and 3–4 players when the corresponding systems are available.
- Record mode, client count, reproduction steps, and results. Benchmark frame rate once the environment represents actual gameplay.

## Listen-server smoke test

`Scripts/TestListenServer.ps1` starts one playable listen host and one separate client on loopback. The client automation checks that the host pawn is a simulated proxy and its health and mana are private. It walks to the existing stations and presses E through Enhanced Input. Drain replicates 75 health and 80 mana to the client's HUD data, and Refill returns the client to 100/100. The client cannot mutate those values directly. The runner uses offscreen rendering by default. Use `-Headless` for a NullRHI run without render-thread visibility checks.

## Dodge and input bindings

The standalone and listen-client dodge tests use the actual player controller and digital input. They cover the Q dodge from rest, the cooldown, conflict and invalid-key rejection, Q changing to F, loading the changed key from disk, old-key suppression, a directional dodge on F, and resetting to Q. The save readback uses a unique `WarlockStoryTest_` slot so tests never write the normal settings slot. The listen-client test observes authoritative movement using the same map and host as the station regression.

## Sprint and placeholder body

The standalone and listen-client tests send W, Shift and Ctrl through Enhanced Input and check local walk, sprint, crouch, resumed sprint and released speed. An independent host test checks the remote pawn on the server and verifies that its received sprint request drives the configured speed, that crouch overrides it and that release restores walking speed.

Rendered tests query Unreal's scene-proxy visibility for the current first-person view. Standalone checks that the owner's body is hidden. The listen host and client each check that their own body is hidden and the other participant's body is shown. The tests also check mesh presence, attachment to the character mesh, and collision and overlap flags.

## Phase 2 spell fixture

The standalone and listen-client tests use both mouse buttons and **1** and **2** against the placed dummy. They verify hand hits and cooldown rejection, then cast ability 1 while a hand cools and ability 2 while ability 1 cools. Both ability recasts are rejected during their cooldowns. The tests cover a right-hand recast during ability 2's cooldown, a paid ability 1 miss, and low-mana rejection on all four slots. The listen client reads replicated mana, cooldowns, and shared target health. A separate host observer checks active independent cooldowns, damage, and the remote caster's total mana spend.

## Phase 2 enemy and loadout

The isolated combat fixture starts with full mana and the original spells. It compares Fixture Pulse's nine resisted damage to Fixture Spark's twelve normal damage, checks a server-side equip rejection while Pulse is cooling, and uses keyboard input to open the loadout, select Pulse, swap it into the left hand, and close the panel. The test checks that casting while the panel is open does not spend mana. It then casts the newly equipped Pulse and verifies that the enemy pursues, attacks, and returns to its start after the player retreats. The one-client loopback host independently verifies the equipped spell, damage, attack, and return.

Run `Scripts/TestListenServer.ps1 -CombatFixture` for a fresh loopback combat run. Omit the switch to run the existing movement and spell regressions.

The standalone fixture and listen host check that gym cover blocks the direct line and that Recast finds a complete path around it. The existing pursuit, attack, and return sequence exercises live path following. With rendering enabled the standalone, host, and client also check that accepted casts create local, nonreplicated effects. This check covers effect lifetime during gameplay and delivery to the peer. Appearance is reviewed in play.

## Area targeting and entity access

Run `WarlockStory.BurstFixture.Standalone` on `L_MovementGym` or `Scripts/TestListenServer.ps1 -BurstFixture`. The fixture equips Burst without changing the original starting loadout, damages two exposed dummies, protects a covered dummy and one outside the radius, checks a rejected recast, and confirms a paid miss deals no additional damage. The listen host checks the client cast's authoritative damage and mana.

Run `WarlockStory.EntityRules.Standalone` on the gym. The test checks all school values against each approved entity, an unknown and repeated binding, primary-only restrictions, ultimate membership, and prevention of practice switching outside the arena.

## Arcane Testing Grounds

Use `WarlockStory.ArcaneFixture.Standalone` on `L_ArcaneTestingGrounds`, or `Scripts/TestListenServer.ps1 -ArcaneFixture`. The smoke check covers floor collision, four placed targets, a moving target, and the authority-side practice console. The standalone 1080p test records a three-second quiet-scene wall-clock frame sample after settling. This measurement does not represent a full combat or GPU benchmark.

Run `WarlockStory.GravityFixture.Standalone` on the arena or `Scripts/TestListenServer.ps1 -GravityFixture`. The standalone test checks the starting loadout, Withered King restriction, Crimson Sovereign access, lifting by looking up, throwing, mana, cooldown, and reset. The listen client grabs, raises, and throws the same prop. The host independently checks the authoritative hold and release.

Use rendering for Niagara verification. The Gravity checks observe the live grab, hold and throw systems and check that hold is gone after release. The spellcasting and Burst checks on `L_MovementGym` verify the corresponding four single-target school effects and the Blood area effect while retaining their mana, hit and cooldown assertions.

Run `WarlockStory.SummonFixture.Standalone` on the arena or `Scripts/TestListenServer.ps1 -SummonFixture`. The test selects the Withered King using the practice command, casts through an equipped slot, checks that Death's Servant boosts health and strike damage, and verifies the minion follows its caster and fights a live enemy. Both peers observe enemy retaliation and minion health change. Standalone checks friendly damage rejection, the one-minion limit, and cleanup after lethal enemy damage.

## Arena spellbook checks

- `WarlockStory.ArenaSpellbook.Standalone` equips and casts all 13 new Data Assets on `L_ArcaneTestingGrounds`. It checks incorrect-entity access, costs and cooldowns, damage, mana and health return, root, suppression, timed forms, and three-minion group placement.
- `.ScriptsTestListenServer.ps1 -SpellbookFixture -Port 17862` tests a remote client switching entity, equipping, and casting Sovereign Ascension. The host confirms its authoritative state and mana cost. The client confirms replicated form, timer, and cooldown.
- `.ScriptsTestListenServer.ps1 -SummonFixture -Port 17863` exercises the original single-summon path with the new model, including follow, damage, retaliation, and authority.

## Combat mana checks

- Run `WarlockStory.CombatMana.Standalone` on `L_ArcaneTestingGrounds` to check spending, the post-spend delay, recovery after applying damage, and expiry.
- Run `.ScriptsTestListenServer.ps1 -CombatManaFixture -Port 17864` to check remote casting and recovery. The authoritative enemy registers the player's damage on the host. The client receives the updated mana and attempts to spend or grant mana locally leave the value unchanged.

## Eldermere World Partition probe

`WarlockStory.RegionStreaming.Standalone` runs on `/Game/WarlockStory/Dev/Streaming/L_RegionStreamingProbe_WP`. It checks that a remote set of cells starts unloaded, preloads it using a temporary streaming source, validates ground collision before relocation, and verifies that the original cells unload and that the player source retains the destination.

The probe generates two small flat clusters 2.5 km apart using the existing Blender floor and ogive assets. It measures the time until destination availability and source unload, plus three seconds of quiet-frame timings and the process working set at completion. It does not exercise inter-map transition, HLOD generation, representative art, VRAM residency, or co-op behavior. See [Eldermere acceptance](WorldGeography.md) for those scenarios.

## Campaign setup and save validation

- Run the Win64 Development Editor build, then open L_CampaignSetup in standalone. The native setup menu belongs to its dedicated game mode. The existing practice maps use the original game mode.
- For automated verification, run WarlockStory.Campaign.Create and WarlockStory.Campaign.Load in separate game processes using the same fresh GUID passed through -WarlockCampaignTestRun. The tests require that isolation before writing files.
- The create test exercises the native menu controls, checks selection and name validation, verifies permanent binding and occupied-slot protection, and saves a story flag. The restart test loads the name, entity and flag, recovers a damaged primary from its backup, and verifies that a future schema is left in place.

## Campaign staging starter-kit verification

Run WarlockStory.Staging.Void, WarlockStory.Staging.Withered and WarlockStory.Staging.Crimson on L_CampaignSetup in separate standalone processes with fresh -WarlockCampaignTestRun GUIDs. Verify exact kits, locked secondary slots, foreign spell rejection, initial attacks and Soul Strike. Use DungeonLessons for the three mechanisms. The arena’s separate hold-and-throw fixture is outside this introduction.

## Corruption foundation checks

- Run WarlockStory.Campaign.Create and WarlockStory.Campaign.Load in two fresh standalone Campaign Setup sessions sharing an isolated test GUID. The load case verifies the saved value, backup recovery, version-1 migration and future-version rejection.
- Run the three WarlockStory.Staging tests with separate isolated campaign GUIDs to check each bound kit, the staging exposure actor, bounded exposure and resistance, and the effect on actual spell damage.
- Run Scripts/TestListenServer.ps1 with -CorruptionFixture for a rendered local listen host and client. The client tries a direct write, then uses the permitted practice command to raise and lower its own value. The host verifies the remote update without changing its own corruption.

## Conduit inventory and equipment

- Run WarlockStory.Conduit.Create and WarlockStory.Conduit.Load in separate standalone Campaign Setup processes with one fresh -WarlockCampaignTestRun GUID. The cases check collecting fixtures, duplicates, the affinity lock, owned versus unowned items, actual rune casting, the cooldown replacement guard, item identity after restart, and version-2 migration.
- Run Scripts/TestListenServer.ps1 with -ConduitFixture for one listen host and one client. The host grants two separately owned items. The client checks host inventory privacy, equip/unequip authority, and addition and removal of the rune in the replicated spell catalogue and slot.

## Tutorial trial

Run WarlockStory.TutorialTrial.Void, .Withered and .Crimson in separate rendered Campaign Setup processes with fresh isolated -WarlockCampaignTestRun GUIDs. Each case rejects premature progress, uses the entry actor, and requires the matching starter action before the exit saves. Run WarlockStory.TutorialTrial.Reload in a fresh process with the Void test GUID to verify the saved checkpoints restore. Co-op remains outside this pre-chapter practice trial.

## Practice beast encounter

Run `WarlockStory.PracticeBeast.Victory` and `WarlockStory.PracticeBeast.Reload` in separate rendered Campaign Setup processes sharing a new isolated campaign GUID. The fight case uses the target trace for marker interaction, verifies the trial prerequisite and duplicate-spawn guard, takes a hit from the AI, kills the beast with the bound Void starter spell, and saves the victory at the marker. The reload test checks that the victory survives restart and prevents a second spawn. Run the normal listen-server regression separately on Movement Gym.

## Practice escape passage

Use the same isolated campaign GUID as the standalone `WarlockStory.PracticeBeast.Victory` run. Run `WarlockStory.PracticeEscape.Traverse` then `WarlockStory.PracticeEscape.Reload` in separate processes. The traversal test verifies the saved boss prerequisite, rejects skipping thresholds, and sweeps the real player capsule through both stone obstructions before verifying the saved flag. Reload checks both victory and escape persist and completion cannot be awarded again. The course is a standalone rehearsal.

## Religions and factions acceptance to implement

- Check distinct character and scope records, divergent evaluations, recoverable ordinary penalties, and permanent major story flags. Verify older save migration, reload, and unloading and returning to a region.
- Check confirmed and unconfirmed incidents, evidence-based identification, immediate local sharing, and gradual external sharing. Cover visible corruption, rumours, witnessed magic and previous encounters independently.
- Use one host and one client. Check initiator reputation, party consequences, retained attribution for both accidental magic and summons, and absence of raw reputation values in player-facing HUD and journal.
- Check three distinct denomination records without unearned identity disclosure. Validate trust opportunities, temporary alliances, and unstable cult rituals without changing affinity, binding, or regional gates. These requirements have no runtime acceptance results yet. [Package acceptance proposals](../religions_and_factions/CodexIntegration.md)

## Local co-op admission

Use the [fixture verification commands](CoopAdmissionFixture.md#verification) for standalone eligibility and actual loopback login. The synthetic profile suite exercises pre-escape host and peer, mismatched chapter, unknown profile and an eligible one-client join. Normal campaign saves and production session identity are outside this suite.

## Black Dawn continuity checks

Check opening, world references, and GDD for the exact 15-year timeline, Everlight origin, one-night chronology and the first Accursed. Future cinematic verification covers the brief black sunrise and normal sunlight. Review testimony, doctrine and eventual definitive revelations as separate sources. Test that the mandatory story delivers the approved explanation without optional lore once that story is authored. The mythology integration itself adds no runtime content. [Package acceptance proposals](../black_dawn_mythology/CodexIntegration.md)

Run `WarlockStory.Opening.Story` and `WarlockStory.Opening.Skip` in separate rendered standalone processes using the default game map or opening map. The first verifies the active 3D camera, motion, all three timed captions and automatic handoff. The second uses the Skip button, then checks Campaign Setup. Use `-WarlockPresentationShots` to capture the real-time opening and setup in the rendered run.

## Visual benchmark

Run `WarlockStory.VisualBenchmark.FirstPerson` as standalone on `L_ArcaneTestingGrounds` and `/Game/WarlockStory/Dev/VisualBenchmark/L_VisualBenchmark` in separate rendered 1920 × 1080 processes. Use `-NoVSync` and `r.ScreenPercentage 100` for the recorded comparison. Both use the real player camera. The benchmark also checks the moving bolt and two stationed Niagara actors. Compare image composition and lighting, then record the short frame-time sample separately from the art review. These are different maps with different workloads. Review both captures before seeking approval for wider asset production.

## Standalone dungeon blockout

Use the [dungeon verification sequence](DungeonBlockout.md#verification). The physical passage check uses the normal character's collision and interaction trace. The reused lesson, beast, escape, and reload tests exercise the blockout map through the existing gameplay classes and the isolated campaign store.

Use `WarlockStory.Opening.ChapterRehearsal` with the isolated launcher flags to verify opening, creation in a nondefault slot, and the handoff into the blockout. It checks the Blender portrait, entity portrait, allowed spell assignment, saved identity, permanent binding, practice progress, restored Soul Strike selection and dismissal of Campaign Setup. Ordinary opening and campaign save tests remain separate regressions.

Use `WarlockStory.DungeonLessons.Void`, `.Withered`, and `.Crimson` for the physical mechanism sequence on the dungeon blockout. The tests exercise the existing starter spells and normal focus trace, verify bridge collision and the Crimson material, then cross the trench and confirm the saved checkpoint.

Use `WarlockStory.DungeonCheckpoint.BeastDefeat` for the first-dungeon defeat rule. The rendered standalone case lets the actual beast deplete the player's health after a saved lesson, then checks that the player respawns at the entrance, retains saved progress, and can restart the encounter. Run `WarlockStory.PracticeBeast.Victory` separately to verify the original win path.

Run `WarlockStory.PracticeBeast.Victory`, `WarlockStory.PracticeEscape.Traverse`, and `WarlockStory.PracticeEscape.Reload` in that order using one isolated profile across three standalone processes. The reload case on the dungeon blockout focuses the surface gate and walks up the new staircase.

## Phase 2 Stage 6 and arena interactions

Run `WarlockStory.Arcane.RitualRefill` on the Arcane Testing Grounds to verify the altar from the normal interaction trace and recover depleted health and mana. Use `WarlockStory.MagicCatalogue.Introductory` to validate the six data records, approved acquisition sets and metadata. The catalogue test is separate from cast, co-op, spellbook and corruption acceptance. [Stage 6 test order](MagicSystem.md#implementation-and-acceptance-order)

## Single-player demo · 2026-12-27

Use [the demo guide](Demo.md) for a manual walkthrough. For automation, launch UnrealEditor-Cmd.exe with the project, -game -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -WarlockChapterRehearsal -WarlockPresentationShots -WarlockCampaignTestRun=<fresh GUID> -Unattended -NoSplash and a quoted -ExecCmds="DisableAllScreenMessages,Automation RunTests WarlockStory.Opening.Title". Exit on -TestExit="Automation Test Queue Empty". Repeat for Opening.Story, Opening.ChapterRehearsal and Opening.Arena. The tests broadcast the actual button delegates and check travel.

Launch /Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout with the same isolated options and WarlockStory.Demo.Spells. Run once per -DemoEntity=UnboundVoid, WitheredKing and CrimsonSovereign. The test waits for a usable pawn, aims at authored targets, equips and casts each grant and checks the live visual actor. It outputs Saved/Artifacts/<entity>_<spell>.png. Timing is wall time between automation updates with screenshot stalls included. No GPU timing or long combat baseline is inferred.

## Eldermere audio options and title · 2026-12-27

Run WarlockStory.Opening.SoundOptions on the opening map and WarlockStory.Demo.Spells with -DemoEntity=WitheredKing on the dungeon. Include -WarlockAudioTest and a fresh -WarlockCampaignTestRun GUID. The audio flag selects a separate settings section, enables the F10 gameplay check and avoids changing the player's levels. Verify mute, independent categories, reset, preview, reopening and solo pause/resume.

## Playtest feedback · 2026-12-27

Use an isolated profile and -WarlockChapterRehearsal -WarlockPresentationShots with WarlockStory.Opening.ChapterRehearsal. Inspect CampaignCreation.png for light text on dark input, centered preview name and all three portrait buttons. Inspect CampaignSetupPreview.png after binding. In the dungeon, the test sends Escape, checks the standalone pause flag, opens Sound options, goes Back and confirms simulation resumes only after Resume. The existing spell panel consumes Escape first when open. F10 remains the audio shortcut. Online simulation is intended to keep running and needs a separate network check.

WarlockStory.Opening.SoundOptions requires -WarlockAudioTest and audio enabled. WarlockStory.PracticeBeast.Victory on L_DungeonBlockout verifies encounter gating, attacks and victory persistence. Inspect the pedestal from both sides and the candle wicks from below in addition to the entrance screenshot. See BlackDawn.md for the movie capture procedure.

## School review workflow · 2026-12-27

From E:/Codex run the following PowerShell commands with the demo closed. The script uses independent GUID profiles. Logs and reports use the School prefix and Review suffix in Saved/Logs and Saved/Automation.

~~~powershell
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/SchoolsBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/BuildSchoolEffects.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/BuildSchoolEffects.log'
& ./Scripts/TestSchoolEffects.ps1
& 'F:/EpicGames/UE_5.9/Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe' Scripts/BuildSchoolGallery.py
~~~

Inspect Saved/Artifacts/MagicStudies.html. The school sweep checks activation and captures each appearance. Demo.Spells verifies campaign grants, activation and previous actor cleanup. Inspect discharges alongside the six standalone starter presentations. The launcher Preview Magic Schools.cmd supports the left and right arrows. Camera-relative sprites and local lights remain provisional.

## Highland walk · standalone terrain check

From the project root, use the following for a fresh authoring pass. Existing assets need explicit reimport after geometry changes as described in [Highland Walk](HighlandWalk.md). For regression testing of the saved map, only run the editor build and the two game commands.

~~~powershell
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b -t 4 --python-exit-code 1 -P Assets/HighlandRock/generate_slate.py
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b -t 4 --python-exit-code 1 -P Assets/HighlandTrees/wind_oaks.py
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b -t 5 --factory-startup --python-exit-code 1 -P Scripts/BuildHighlandTerrain.py
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/HighlandBuild.log' -NoHotReload -DisableAdaptiveUnity
$ue = 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$project = 'E:/Codex/WarlockStory.uproject'
$common = @('-Unattended','-NoSound','-NoSplash','-DDC=NoShared','-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False')
& $ue $project -run=pythonscript '-script=E:/Codex/Scripts/CreateHighlandWalk.py' -NullRHI @common '-abslog=E:/Codex/Saved/Logs/CreateHighlandWalk.log'
$walk = @('/Game/WarlockStory/Dev/Highland/L_HighlandWalk','-game','-RenderOffscreen','-windowed','-ResX=1920','-ResY=1080','-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.HighlandWalk','-TestExit=Automation Test Queue Empty')
& $ue $project @walk @common '-ReportExportPath=E:/Codex/Saved/Automation/HighlandTraverse' '-abslog=E:/Codex/Saved/Logs/HighlandTraverse.log'
& $ue $project @walk @common -HighlandNoCapture '-ReportExportPath=E:/Codex/Saved/Automation/HighlandProfile' '-abslog=E:/Codex/Saved/Logs/HighlandProfile.log'
~~~

Require 225 successful surface probes and traversal to the far end before timeout. Review the seven Highland PNGs in Saved/Artifacts for clipping, silhouette and exposure. Compare frame intervals using the second run to exclude synchronous screenshot writes. These checks only cover the road.

## Streamed highland strips

Run from the project root. Use a fresh standalone process for this test. The level generator preserves existing cell maps and the mesh importer skips existing assets. Reimport any updated geometry explicitly.

~~~powershell
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b -t 5 --factory-startup --python-exit-code 1 -P Scripts/BuildHighlandTerrain.py -- --cells
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/CreateHighlandCells.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/CreateHighlandCells.log'
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/HighlandCellsBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_HighlandWalk -game -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.StreamedPass' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/HighlandCells' '-abslog=E:/Codex/Saved/Logs/HighlandCells.log'
~~~

The test temporarily hides and disables the single basin mesh in memory once the first strip is visible. It requests adjoining terrain 25 m before each join, checks the collision owner 1.5 m ahead every update and checks the character stays grounded. It also requires the far strip to unload at both ends. Decorations and the original hidden mesh remain resident. Working set is sampled at crossings only. See Saved/Logs/HighlandCells.log.

## World Partition scenery and impact review

The converter uses Content/WarlockStory/Dev/Highland/L_HighlandWalk.ini. Run conversion on a fresh output only. The suffix keeps the continuous source and the generated map separate. Preserve edits to external actors before regeneration. For a saved map and effects, skip conversion and effect authoring. Run offscreen tests serially.

~~~powershell
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=WorldPartitionConvertCommandlet /Game/WarlockStory/Dev/Highland/L_HighlandWalk -AllowCommandletRendering -ConversionSuffix -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/PassConvert.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/BuildSchoolEffects.py' -VigilContactsOnly -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/BuildSchoolEffects.log'
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/PassBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_HighlandWalk_WP -game -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.StreamedPass' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/HighlandWP' '-abslog=E:/Codex/Saved/Logs/HighlandWP.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/VisualBenchmark/L_VisualBenchmark -game -WarlockSchoolReview -WarlockContactPhases -UseFixedTimeStep -FPS=60 -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.VisualBenchmark.Schools' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/ImpactPhases' '-abslog=E:/Codex/Saved/Logs/ImpactPhases.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe' -B Scripts/BuildContactGallery.py
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_HighlandWalk_WP -game -PassPhotos -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.StreamedPass' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/HighlandPhotos' '-abslog=E:/Codex/Saved/Logs/HighlandPhotos.log'
~~~

StreamedPass on L_HighlandWalk_WP checks the original ground, sprint in both directions and changes in the relative counts of loaded oak actors at each end. Use the run without PassPhotos to measure frame spacing. The photo run captures seven route positions. Inspect the near trees, road surface, horizon, arches and lighting. The optional impact run uses a fixed simulation step to separate sample timing from image write time. Review Saved/Artifacts/ContactPhases/index.html. These frames show a repeating study effect and do not measure gameplay impact duration.

## Outdoor magic review

~~~powershell
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/MagicWalkBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_HighlandWalk_WP -game -HighlandMagic -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.MagicWalk' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/HighlandMagic' '-abslog=E:/Codex/Saved/Logs/HighlandMagic.log'
~~~

Check the MagicWalk automation result and HighlandMagicHeld.png and HighlandMagicImpact.png under Saved/Artifacts. The test exercises component methods on the possessed character. Verify physical mouse input, arrow keys, HUD spacing and pause with Walk and Cast.cmd. The campaign and network are excluded from this mode.

## Highland flight, summoning and tarn traversal

Use these from the project root for fresh asset authoring. Existing FBX and texture assets need explicit reimport if source geometry or maps change. CreateTarnWalk preserves an existing map and requires the original non-partitioned highland walk as its template. Preserve external actors before any regeneration. Skip authoring to test the saved content.

~~~powershell
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/BuildFlightEffects.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/BuildFlightEffects.log'
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b -t 5 --factory-startup --python-exit-code 1 -P Scripts/BuildHighlandTerrain.py -- --tarn
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/CreateTarnWalk.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/CreateTarnWalk.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=WorldPartitionConvertCommandlet /Game/WarlockStory/Dev/Highland/L_TarnWalk -AllowCommandletRendering -ConversionSuffix -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/TarnConvert.log'
& 'C:/Program Files/Blender Foundation/Blender 5.3/5.3/python/bin/python.exe' -B Assets/HighlandRock/Surface/bake_slate.py
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/HighlandSlate.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/HighlandSlateMain.log'
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/TarnBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_HighlandWalk_WP -game -HighlandMagic -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.MagicWalk' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/HighlandMagic' '-abslog=E:/Codex/Saved/Logs/HighlandMagic.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnWalk_WP -game -HighlandMagic -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnWalk' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/TarnWalk' '-abslog=E:/Codex/Saved/Logs/TarnWalk.log'
& ./Scripts/TestSchoolEffects.ps1 -Cases @('WitheredKing','UnboundVoid','CrimsonSovereign')
~~~

The isolated rehearsal during live play used this temporary workspace under Saved. Skip this copy when the editor is closed and use the main project commands above.

~~~powershell
$root='E:/Codex/Saved/FieldReview'
New-Item -ItemType Directory -Path $root -Force | Out-Null
Copy-Item -Path WarlockStory.uproject,Source,Config,Content -Destination $root -Recurse -Force -ErrorAction Stop
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/Saved/FieldReview/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/FieldReviewBuild.log' -NoHotReload -DisableAdaptiveUnity -MaxParallelActions=3
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/Saved/FieldReview/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_HighlandWalk_WP -game -HighlandMagic -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.MagicWalk' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/FieldMagic' '-abslog=E:/Codex/Saved/Logs/FieldMagic.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/Saved/FieldReview/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/HighlandSlate.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/HighlandSlate.log'
~~~

Inspect HighlandVoidFlight for a centred bolt, HighlandRaised for the servant, and TarnArrival, TarnLake and TarnSpires for the road, rocks, water and terrain. MagicWalk asserts persistence after changing schools and explicit dismissal. The viewer test drives the component directly.

The last pass added TarnSlate.png and relocated the lake view. The repeat used these commands.

~~~powershell
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/TarnViewsBuild.log' -NoHotReload -DisableAdaptiveUnity
if ($LASTEXITCODE -eq 0) { & 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnWalk_WP -game -HighlandMagic -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnWalk' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/TarnWalk' '-abslog=E:/Codex/Saved/Logs/TarnViews.log' }
~~~

## Cliff pass, articulated servant and training spells

Fresh authoring and regression commands follow. The source map generator refuses to overwrite an existing study. Keep the associated external actors and HLOD settings with the converted map. Skip generation when testing saved assets.

~~~powershell
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b -t 3 --factory-startup --python-exit-code 1 -P Scripts/BuildTarnCliffs.py
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b -t 3 --factory-startup --python-exit-code 1 -P Assets/GraveServant/Articulated/articulate.py
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/CreateTarnCliffs.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/CreateTarnCliffs.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=WorldPartitionConvertCommandlet /Game/WarlockStory/Dev/Highland/L_TarnCliffs -AllowCommandletRendering -ConversionSuffix -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/CliffConvert.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/BuildTarnDetails.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/TarnDetailMain.log'
if ($LASTEXITCODE -ne 0) { exit 1 }
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/CliffMainBuild.log' -NoHotReload -DisableAdaptiveUnity
if ($LASTEXITCODE -eq 0) { & 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnCliffs_WP -game -UseFixedTimeStep -FPS=60 -HighlandMagic -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.MagicWalk+WarlockStory.Terrain.SpellStudies' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/CliffMainMagic' '-abslog=E:/Codex/Saved/Logs/CliffMainMagic.log' }
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnCliffs_WP -game -HighlandMagic -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnWalk' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/CliffMainViews' '-abslog=E:/Codex/Saved/Logs/CliffMainViews.log'
& ./Scripts/MeasureTarnWater.ps1
& ./Scripts/TestSchoolEffects.ps1 -Cases @('WitheredKing','UnboundVoid','CrimsonSovereign')
~~~

Live playtest review commands used the prior field copy under Saved. Refresh its content and source before building. The terrain test requires a separate run from MagicWalk because the latter walks backwards to exercise the servant.

~~~powershell
$root='E:/Codex/Saved/FieldReview'
Copy-Item -Path Content -Destination $root -Recurse -Force -ErrorAction Stop
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/Saved/FieldReview/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/BuildTarnDetails.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/BuildTarnDetails.log'
Copy-Item -Path Source -Destination 'E:/Codex/Saved/FieldReview' -Recurse -Force -ErrorAction Stop
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/Saved/FieldReview/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/CliffBuild.log' -NoHotReload -DisableAdaptiveUnity -MaxParallelActions=3
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/Saved/FieldReview/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnCliffs_WP -game -HighlandMagic -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.MagicWalk+WarlockStory.Terrain.SpellStudies' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/CliffMagic' '-abslog=E:/Codex/Saved/Logs/FieldMagic.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/Saved/FieldReview/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnCliffs_WP -game -HighlandMagic -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnWalk' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/CliffViews' '-abslog=E:/Codex/Saved/Logs/CliffViews.log'
& ./Scripts/MeasureTarnWater.ps1 -Folder Saved/FieldReview/Saved/Artifacts
~~~

Compare the two 1080p lake frames against a stationary cliff patch. Pixel changes are a motion sanity check and include temporal rendering noise. MagicWalk now asserts an articulated torso, eight limbs, boot displacement and dismissal. SpellStudies checks target reset, pulse propagation delay and damage, and rear versus forward stone movement.

The final Withered King and outdoor visual checks also used these commands.

~~~powershell
& ./Scripts/TestSchoolEffects.ps1 -Cases @('WitheredKing')
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnCliffs_WP -game -UseFixedTimeStep -FPS=120 -HighlandMagic -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.MagicWalk' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/FlightReview' '-abslog=E:/Codex/Saved/Logs/FlightReview.log'
~~~

## Tarn adventure standalone checks

Run the Blender and authoring steps only in a fresh output workspace. The map builder protects existing levels. The final material pass runs after the map has been saved and the game has exited. Play using Tarn Adventure.cmd. The navigation test drives the player controller and calls the bound component methods programmatically. The separate spell check spawns isolated targets. Check AutomationController results even on a zero exit code.

```powershell
& 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe' -b -t 4 --python-exit-code 1 -P Assets/TarnSanctum/generate_tarn.py
```

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/CreateTarnTrail.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/CreateTarnTrail.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=WorldPartitionConvertCommandlet /Game/WarlockStory/Dev/Highland/L_TarnTrail -AllowCommandletRendering -ConversionSuffix -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/TrailConvert.log'
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/TrailBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/TrailBuild2.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnAdventure' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/Adventure' '-abslog=E:/Codex/Saved/Logs/Adventure.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnCasting' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/TrailCasting' '-abslog=E:/Codex/Saved/Logs/TrailCasting.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/DressTarnFir.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/DressTarnFir.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/DressTarnFir.py' -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/TrailFoliage.log'
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/TrailBuild3.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/TrailBuild4.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnAdventure' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/Adventure2' '-abslog=E:/Codex/Saved/Logs/Adventure2.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -NullRHI -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnCasting' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/TrailCasting2' '-abslog=E:/Codex/Saved/Logs/TrailCasting2.log'
```

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/TrailBuild5.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnAdventure' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/Adventure3' '-abslog=E:/Codex/Saved/Logs/Adventure3.log'
```


## Tarn Adventure playtest, 2026-12-27

TrailBuild5 succeeded on UE 5.9 with a nonpreferred MSVC warning. TrailCasting2 passed with NullRHI after enabling movement on its unpossessed target. Adventure3 passed the rendered standalone walk in 39.04 seconds with three successful servant strikes, a Void Bolt kill, book recovery and a final Bone Spear kill. Saved/Automation/Adventure3/index.json reports 1 success and 0 failures. Saved/Artifacts contains TarnForest, TarnMinionCombat, TarnRuin and TarnEnd PNGs. The beast obscures the servant in the close combat capture. Approximate 78.6 frames/s from 3068 frames over 39.05 seconds counting the logged frame counter wraps between test start and finish. D3D12 RTX 5060, 1920 by 1080 offscreen, 100 percent screen percentage requested, VSync off and no sound. Short route average only, no frame-time percentile measurement. No listen-server run for this standalone-only feature.

## Tarn grounding and skeletal presentation

The local TrailReview.py command wrapper ran Scripts/GroundTarn.py in audit mode and then Assets/TarnHands/import_hands.py via runpy. The standalone object compile was first attempted from project root and failed to resolve CoreMinimal.h, then passed from Engine/Source. Full build followed. Blender reported a thumbnail cache warning but wrote the source, both renders and all nine FBXs.

```powershell
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b -t 4 --python-exit-code 1 -P Assets/GraveServant/Ossuary/build.py
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/ImportOssuary.py' -NullRHI -NoLiveCoding -NoAssetRegistryCache -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/ImportOssuary.log'
$rsp=Get-Content 'Intermediate/Build/Win64/x64/UnrealEditor/Development/WarlockStory/Module.WarlockStory.1.cpp.obj.rsp'
$rsp[0]='"E:/Codex/Source/WarlockStory/Private/HighlandServant.cpp"'
$rsp | Where-Object { $_ -notmatch '^/(experimental:log|sourceDependencies|Fo)' } | Set-Content Saved/OssuaryCheck.rsp
& 'C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.52.37025/bin/Hostx64/x64/cl.exe' '@E:/Codex/Saved/OssuaryCheck.rsp' /c /FoE:/Codex/Saved/OssuaryCheck.obj
Push-Location F:/EpicGames/UE_5.9/Engine/Source
& 'C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.52.37025/bin/Hostx64/x64/cl.exe' '@E:/Codex/Saved/OssuaryCheck.rsp' /c /FoE:/Codex/Saved/OssuaryCheck.obj
Pop-Location
exit $LASTEXITCODE
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/AuditTarnGround.py' -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/AuditTarnGround.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/GroundTarn.py' -RepairTarn -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/GroundTarn.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Saved/TrailReview.py' -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/TrailReview.log'
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/TarnBonesBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnAdventure' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/TarnBones' '-abslog=E:/Codex/Saved/Logs/TarnBones.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -NullRHI -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnAreaCasting' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/TarnArea' '-abslog=E:/Codex/Saved/Logs/TarnArea.log'
```


## Tarn beast movement study

Tarn encounter development commands are recorded below. A first import attempted an unsupported animation length property. A second loaded a mesh with no persisted skeleton and imported idle as geometry. Both newly created invalid files were preserved in Saved/BeastInvalidImport1. Explicit skeleton saving fixed the import. The first surface pass with NullRHI could not compile materials.

```powershell
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b -t 2 --python-exit-code 1 -P Assets/TarnBeastMotion/generate_death.py -- preview
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/ImportTarnBeast.py' -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/ImportTarnBeast.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/ImportTarnBeast.py' -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/BeastClips.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/ImportTarnBeast.py' -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/BeastRig.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/ImportTarnBeast.py' -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False -DressTarnBeast -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/DressBeast.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/ImportTarnBeast.py' -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False -DressTarnBeast -AllowCommandletRendering -RenderOffscreen -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/BeastSurfaces.log'
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/BeastBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnAdventure' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/BeastRun' '-abslog=E:/Codex/Saved/Logs/BeastRun.log'
```

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/ImportTarnBeast.py' -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False -DressTarnBeast -ReuseBeastSurfaces -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/AssignBeast.log'

```


## Tarn beast playtest, 2026-12-27

BeastFinal standalone passed. The test checks the run clip, no immediate windup damage, backing out of reach without injury, subsequent damage, three servant strikes in the log, death clip start and full trail completion. Inspect Saved/Artifacts/TarnHunt.png, TarnSwing.png and TarnMinionCombat.png. No listen-server or packaged testing of this isolated standalone study.

## First-person corruption verification

MarksBuild failed on a test method name. MarksRebuild passed. The first renderer check revealed a reserved HLSL identifier and fallback shading despite a passing state check. The initial dungeon setup failed before creating a profile. Approval review blocked the slot-based retry. The revised test uses an unbound transient player and direct in-memory state only. The new capture test waits until the following step to change visuals. Reproduce with HandCaptureBuild, HandFinal and HandTransient below. Earlier commands are historical only.

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/MarkTarnHands.py' -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/MarkTarnHands.log'
& 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b -t 2 --python-exit-code 1 -P Assets/TarnScarred/generate_scarred.py -- preview
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/ImportTarnScarred.py' -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/ImportTarnScarred.log'
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/MarksBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/MarksRebuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Visual.HandMarks' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/MarksStudy' '-abslog=E:/Codex/Saved/Logs/MarksStudy.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout -game -WarlockChapterRehearsal -WarlockPresentationShots -WarlockCampaignTestRun=bf8f0e5b-0da6-4465-92af-ff33fe9129d2 -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Visual.HandMarks' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/DungeonHands' '-abslog=E:/Codex/Saved/Logs/DungeonHands.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/MarkTarnHands.py' -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/MarkedFix.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Visual.HandMarks' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/MarksStudy2' '-abslog=E:/Codex/Saved/Logs/MarksStudy2.log'
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/MarksTransientBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/HandCaptureBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Visual.HandMarks' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/HandFinal' '-abslog=E:/Codex/Saved/Logs/HandFinal.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout -game -TransientHandTest -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Visual.HandMarks' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/HandTransient' '-abslog=E:/Codex/Saved/Logs/HandTransient.log'
```

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnAdventure' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/ScarredRoad' '-abslog=E:/Codex/Saved/Logs/ScarredRoad.log'
```

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/TrailFeedbackBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnAdventure' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/FeedbackRoute' '-abslog=E:/Codex/Saved/Logs/FeedbackRoute.log'
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Dev/Highland/L_TarnTrail_WP -game -HighlandMagic -TarnAdventure -NullRHI -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Terrain.TarnCasting' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/FeedbackCasts' '-abslog=E:/Codex/Saved/Logs/FeedbackCasts.log'
```

## Standalone full opening

Use a fresh isolated GUID on every run. The existing ChapterRehearsal test now waits through the cinematic when -WarlockAwakening is enabled. It uses setup controls and the controller travel action, checks distance rejection, approaches via movement input, presses E, observes the approach, manifestation and falling height and checks arrival with Soul Strike, a Withered King bond and the new gate. It opens pause and audio options and resumes. The renderer uses 1920 � 1080 offscreen with sound disabled. Inspect Saved/Artifacts/Watch.png, Manifestation.png and DungeonFirstPerson.png. This is a traversal check, not a GPU benchmark.

```powershell
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' -run=pythonscript '-script=E:/Codex/Scripts/CreateAwakening.py' -NullRHI -NoLiveCoding  -NoSaveConfig -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-abslog=E:/Codex/Saved/Logs/CreateAwakening.log'
& 'F:/EpicGames/UE_5.9/Engine/Build/BatchFiles/Build.bat' WarlockStoryEditor Win64 Development '-Project=E:/Codex/WarlockStory.uproject' '-Log=E:/Codex/Saved/Logs/OpeningBuild.log' -NoHotReload -DisableAdaptiveUnity
& 'F:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' 'E:/Codex/WarlockStory.uproject' /Game/WarlockStory/Campaign/Opening/L_BlackDawnOpening -game -WarlockChapterRehearsal -WarlockAwakening -WarlockPresentationShots ("-WarlockCampaignTestRun="+[guid]::NewGuid().ToString('N')) -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -Unattended -NoSound -NoSplash -DDC=NoShared '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests WarlockStory.Opening.ChapterRehearsal' '-TestExit=Automation Test Queue Empty' '-ReportExportPath=E:/Codex/Saved/Automation/FullOpening' '-abslog=E:/Codex/Saved/Logs/FullOpening.log'
```

## Three-bond walkthrough

Use the same build command above. Run each command separately with a fresh profile. TestVoidBond selects Void Bolt, TestBloodBond selects Blood Lance and the default Withered King selects Soul Strike. Check for RehearsalAwakened and the same selectedSpell and entityId in the isolated CampaignProfiles record. Screenshots and reports stay local.

```powershell



```
