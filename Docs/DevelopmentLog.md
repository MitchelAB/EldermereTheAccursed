# Development log

## Phase 0 — 2026-12-26

- Started from an empty `E:\Codex` workspace. Initialized local Git on `main` with `git init -b main`. `git check-ignore` verified generated output exclusions for the project and a sample plugin.
- Created `WarlockStory.uproject`, native game and editor targets, the runtime module, Windows renderer defaults, the content directory, and the repository documentation.
- Read the installed engine's `Build.version` and Windows SDK configuration and inspected the installed tools.

| Tool | Local finding |
| --- | --- |
| Unreal Engine | 5.9.0, changelist 61469031, `F:\EpicGames\UE_5.9` |
| Visual Studio | Community 2026 18.13.2, `C:\Program Files\Microsoft Visual Studio\18\Community` |
| MSVC | 14.52.37025 toolset directory, compiler 14.52.37032 reported by UBT |
| Windows SDK | 10.0.26100.0, selected by UBT |
| Git and Git LFS | Git 2.56.0.windows.4 and Git LFS 3.8.1 |
| Python | Unreal-bundled Python 3.13.17, verified with `--version` |
| Blender | Blender 5.3.1 installer in Downloads. CLI executable and installation remain unverified. |

The first `Build.bat` invocation stalled at the batch lock. With `TMP` and `TEMP` directed to project `Saved`, UnrealBuildTool started and selected the compiler and SDK. Two restricted runs then failed with exit 6 at UBA's write to `C:\ProgramData\Epic\UnrealBuildAccelerator`. The build with access to the normal Unreal cache compiled and linked successfully, exit 0.

```powershell
& 'F:\EpicGames\UE_5.9\Engine\Build\BatchFiles\Build.bat' WarlockStoryEditor Win64 Development '-Project=E:\Codex\WarlockStory.uproject' '-Log=E:\Codex\Saved\Logs\Phase0-EditorBuild-Verified.log' -NoHotReload
```

Verified output is `Binaries/Win64/UnrealEditor-WarlockStory.dll`. UBT warned about the MSVC version and the bundled Fab plugin. See [KnownIssues.md](KnownIssues.md).

The first headless editor run suppressed Zen cache startup and exited 3 because there was no writable derived-data cache. With the local cache enabled, the editor loaded `UnrealEditor-WarlockStory.dll`. The `AssetRegistryDump` commandlet then exited 1 because it expects a prebuilt registry file. Project-only package verification subsequently completed with exit 0 and reported zero errors and zero warnings. This checks headless project startup and shutdown for the blank project.

```powershell
& 'F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' 'E:\Codex\WarlockStory.uproject' -run=ResavePackages -ProjectOnly -Verify -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-abslog=E:\Codex\Saved\Logs\Phase0-ProjectVerify.log'
```

Installed the standalone `unreal-mcp` Codex skill from Oleg-Soroko/unreal-engine-skills-for-codex-plugin at revision `f0fa5197aae4d35d8683f07ddc44638165f71bfb`. The skill files and references were installed in the user's Codex skills directory. A live Unreal MCP connection is pending separate setup and verification.

## Phase 1 — first-person movement — 2026-12-26

- Added the native WarlockStory character and game mode, a first-person camera, and Enhanced Input keyboard and mouse controls for movement, sprint, jump, crouch, and look.
- Generated `L_MovementGym` with a clear movement lane, crouch tunnel, jump obstacles, and steps. It is the default editor and game map. The generator lives in `Scripts/CreateMovementGym.py`.
- Added `WarlockStory.Standalone.Movement` to exercise player input in the actual standalone game world. The initial test build needed an explicit ApplicationCore link dependency for input device lookup. The corrected Win64 Development Editor build completed with exit 0.
- Ran the standalone movement test. Unreal loaded the map and custom game mode, ran one test, and reported success with exit 0. No multiplayer tests were run at the owner's request.
- Verified the Blender Foundation signature on the local Blender 5.3.1 MSI, then extracted it into the ignored workspace `.tools/` directory with Windows Installer administrative extraction. Blender reported 5.3.1 and ran Python in background mode. It generated a cube, saved a `.blend`, exported an FBX, reopened the blend, and re-imported the FBX. Both round-trip geometry checks passed. The save reported a warning about writing a user thumbnail. The blend and FBX were written to `Saved/BlenderSmoke/`.

Commands below assume a PowerShell session at the repository root. The build and standalone logs are in `Saved/Logs/`. The automation report is in `Saved/Automation/Phase1/`.

```powershell
$engineRoot = 'F:\EpicGames\UE_5.9'
$project = (Resolve-Path .\WarlockStory.uproject).Path
$editor = Join-Path $engineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& (Join-Path $engineRoot 'Engine\Build\BatchFiles\Build.bat') WarlockStoryEditor Win64 Development "-Project=$project" -NoHotReload
# Run the map generator only before the map exists.
& $editor $project -run=pythonscript "-script=$PWD\Scripts\CreateMovementGym.py" -NullRHI -Unattended -DDC=NoShared
& $editor $project -game -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared '-ExecCmds=Automation RunTests WarlockStory.Standalone.Movement' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Phase1"
$blender = '.\.tools\Blender-5.3.1\Blender Foundation\Blender 5.3\blender.exe'
& $blender --version
& $blender --background --factory-startup --python-exit-code 1 --python "$PWD\Saved\BlenderSmoke\smoke.py"
& $blender --background --factory-startup "$PWD\Saved\BlenderSmoke\CLI_TestCube.blend" --python-exit-code 1 --python "$PWD\Saved\BlenderSmoke\validate.py"
```

## Phase 1 — interaction, health, and mana — 2026-12-26

- Added a Blueprint-capable interaction interface and the E key binding. The player can use the first visible interactable within 250 cm, with the prompt shown while it is focused.
- Added a native player resource component with 100 starting health and 100 starting mana, standard Unreal damage intake, bounded restoration, and mana spending that rejects costs above the available amount. Added a lightweight HUD with numeric values, bars, and a reticle.
- Extended the existing `L_MovementGym` with two stations. Drain deals 25 damage and attempts to spend 20 mana. Refill restores both to full. Backed up the prior map in `Saved/Backups/` before editing.
- Built the Win64 Development Editor target successfully. The standalone D3D12 offscreen run passed both `WarlockStory.Standalone.InteractionAndResources` and `WarlockStory.Standalone.Movement`, with no test failures. Multiplayer was deferred at the owner's request.

```powershell
$engineRoot = 'F:\EpicGames\UE_5.9'
$project = (Resolve-Path .\WarlockStory.uproject).Path
$editor = Join-Path $engineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& (Join-Path $engineRoot 'Engine\Build\BatchFiles\Build.bat') WarlockStoryEditor Win64 Development "-Project=$project" -NoHotReload
& $editor $project -run=pythonscript "-script=$PWD\Scripts\AddMovementGymResourceStations.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared
& $editor $project /Game/WarlockStory/Maps/L_MovementGym -game -RenderOffscreen -Unattended -NoSound -NoSplash -DDC=NoShared '-ExecCmds=Automation RunTests WarlockStory.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Phase1-Resources"
```

## GDD v1.0 handover and listen-server shell

- Read the nine staged files, beginning with the handover README and Codex instructions. Imported the approved GDD and requirements register, the chapter specification, the open decisions, and the incoming roadmap. Retained the technical proposal separately from the active architecture. Updated `AGENTS.md`, local roadmap, and decision history.
- Found an existing UE 5.9.0 C++ project, one game module, Enhanced Input, native movement, the HUD, and the working movement gym and resource fixtures. The local Git repository is on `main` with no commits. Kept the build targets, map, movement, fixture balance and presentation. The build used MSVC 14.52.37032 and Windows SDK 10.0.26100.0. Existing compiler-preference and Fab dependency warnings remain.
- Made interaction server-authoritative for the owning client and added owner-only current health and mana replication. The server resolves the requested target against its own range, view and visibility. Added a separate-process loopback smoke test and reproducible runner.
- Reconciled the old provisional co-op and school lists with GDD v1.0. Retained early setting proposals as historical. Private campaign co-op unlocks after the tutorial escape in the approved design. Direct loopback is a development-only test entry point. The final roster, spells, story details and balance remain under owner design.
- Win64 Development Editor build exited 0. Standalone movement and interaction/resources both passed with exit 0. Both loopback runs passed with one host and one client. The first run reported an unrelated editor MCP port collision. The final run disabled MCP auto-start for the test processes and passed without that error. Reports are in `Saved/Automation/Handover-Standalone/` and `Saved/Automation/ListenSmoke-20261226-164929-3650/`.
- Not run in this increment are a rendered visual check, a manual host-side interaction check, multiplayer sprint, and 3–4-player or campaign co-op tests. No performance benchmark was taken. Next shell increment is dodge and the Enhanced Input rebinding foundation, followed by sprint prediction and broader multiplayer coverage.

```powershell
$engineRoot = 'F:\EpicGames\UE_5.9'
$project = (Resolve-Path .\WarlockStory.uproject).Path
$editor = Join-Path $engineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& (Join-Path $engineRoot 'Engine\Build\BatchFiles\Build.bat') WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Handover-ShellBuild.log" -NoHotReload
$mcpOverride = '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
& $editor $project /Game/WarlockStory/Maps/L_MovementGym -game -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared $mcpOverride "-abslog=$PWD\Saved\Logs\Handover-Standalone.log" '-ExecCmds=Automation RunTests WarlockStory.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Handover-Standalone"
& .\Scripts\TestListenServer.ps1 -EngineRoot $engineRoot -Port 17861
```

## Phase 1 — dodge and Enhanced Input bindings

- Added a grounded directional dodge using server-authoritative Character Movement root motion. Default Q uses the held movement input or camera-relative forward from rest. The initial defaults are 1,500 cm/s, 0.18 seconds of movement and a 0.85 second cooldown. These are development values. Input requests carry direction, and the authority validates and sets the movement and cooldown.
- Registered nine named digital bindings with the local Enhanced Input profile and exposed read, rebind, reset, and save functions to Blueprints. The interaction prompt now reads the active binding. Left the map and its fixtures in place.
- Added a shared dodge/bindings test for standalone and a separate listen-client process. The first build identified UE 5.9 protected per-mapping fields and used a native initializer for the metadata. The initial standalone test recorded a correctly directed but shortened strafe toward a test station. The final test uses the clear direction so a station does not truncate the distance assertion.
- Final Win64 Development Editor build passed. Standalone passed three tests and the one-host/one-client listen run passed two, all on `L_MovementGym`. Both modes read back the remap from isolated settings files. Reports are in `Saved/Automation/Phase1-DodgeStandalone/` and `Saved/Automation/ListenSmoke-20261226-170259-6440/`.
- Not run are visual playtesting, high-latency dodge and sessions with 3–4 players. Sprint prediction and a remote character mesh remain Phase 1 work. The controls screen, mouse sensitivity controls and hold/toggle preferences are future UI work.

```powershell
$engineRoot = 'F:\EpicGames\UE_5.9'
$project = (Resolve-Path .\WarlockStory.uproject).Path
$editor = Join-Path $engineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& (Join-Path $engineRoot 'Engine\Build\BatchFiles\Build.bat') WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Phase1-DodgeBuild-Verified.log" -NoHotReload
$slot = 'WarlockStoryTest_Standalone_' + (Get-Date -Format 'yyyyMMdd-HHmmss-ffff')
$inputOverride = "-ini:Input:[/Script/EnhancedInput.EnhancedInputDeveloperSettings]:InputSettingsSaveSlotName=$slot"
$mcpOverride = '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
& $editor $project /Game/WarlockStory/Maps/L_MovementGym -game -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared $mcpOverride $inputOverride "-abslog=$PWD\Saved\Logs\Phase1-DodgeStandalone.log" '-ExecCmds=Automation RunTests WarlockStory.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Phase1-DodgeStandalone"
& .\Scripts\TestListenServer.ps1 -EngineRoot $engineRoot -Port 17861
```

## Phase 1 — predicted sprint and remote-player placeholder

- Added `UWarlockStoryMovementComponent` and installed it as the existing character's movement subobject. Sprint intent now travels with saved moves. Replays use the intent captured for each move, move combining preserves sprint edges, and the host computes speed from its own movement settings. Shift remains hold-to-sprint, with crouch speed taking precedence.
- Added a six-part primitive body to the pawn's existing mesh attachment. The engine sphere is reused under the Unreal Engine license. The body follows network smoothing, respects first-person ownership visibility, and has no collision or overlaps. The movement gym map and stations remain in place.
- Added separate local and host sprint checks and render-thread visibility checks. The initial compile identified a missing base alias on the saved-move class and an argument name that shadowed an engine member. Corrected both before the successful Win64 Development Editor build.
- The final offscreen D3D12 runs on `L_MovementGym` passed four standalone tests, three listen-client tests, and one listen-host test. The host decoded the client's sprint press and release and preserved crouch speed. On both multiplayer viewpoints, Unreal's scene proxies showed the other player and hid the view owner's body. The standalone owner-hide check also passed.
- Reports are in `Saved/Automation/Phase1-SprintStandalone/` and `Saved/Automation/ListenSmoke-20261226-171320-1662/`, with the latter's separate host report in `HostReport/`. Phase 1 is complete for the development shell. Manual feel testing, higher network latency, 3–4 players, and animation are pending. Phase 2 starts with data-driven magic and combat fixtures.

```powershell
$engineRoot = 'F:\EpicGames\UE_5.9'
$project = (Resolve-Path .\WarlockStory.uproject).Path
$editor = Join-Path $engineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& (Join-Path $engineRoot 'Engine\Build\BatchFiles\Build.bat') WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Phase1-SprintBuild-Verified.log" -NoHotReload
$slot = 'WarlockStoryTest_Standalone_' + (Get-Date -Format 'yyyyMMdd-HHmmss-ffff')
$inputOverride = "-ini:Input:[/Script/EnhancedInput.EnhancedInputDeveloperSettings]:InputSettingsSaveSlotName=$slot"
$mcpOverride = '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
& $editor $project /Game/WarlockStory/Maps/L_MovementGym -game -RenderOffscreen -ResX=800 -ResY=450 -windowed -Unattended -NoSound -NoSplash -DDC=NoShared $mcpOverride $inputOverride "-abslog=$PWD\Saved\Logs\Phase1-SprintStandalone.log" '-ExecCmds=Automation RunTests WarlockStory.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Phase1-SprintStandalone"
& .\Scripts\TestListenServer.ps1 -EngineRoot $engineRoot -Port 17861
```

## Phase 2 — primary spell fixture

- Added a Blueprint-readable spell definition data asset and a replicated casting component. Reused Enhanced Input, player mana, the camera-centered trace pattern, the HUD, and Unreal point damage. The authority selects the spell and validates its cooldown and mana cost, then resolves the hit. The owner's cooldown and the dummy's health replicate as gameplay state. The debug tracer and impact marker are separate cosmetic events.
- Created `DA_FixtureBolt` with 30 mana, a 1.2-second cooldown, 35 damage, and 1,800 cm range. Added a marked 200-health, resettable dummy to the existing map after taking a local backup. The content generator preserves existing fixtures. Left mouse defaults to the primary slot and E can reset the dummy using the existing interaction system.
- The fixture generator successfully saved the asset and map. Its first invocation reported that the native constructor could not yet find the asset being generated. The revised component uses an editable soft reference and loads it when gameplay begins.
- The first standalone suite passed. The first listen-client spell run spent mana but failed to damage the target. The cast now carries normalized aim sampled at input time, while the server retains the origin, trace, eligibility checks and damage. Server trace diagnostics also identified that the scripted shot intersected the refill station. The test now aims at the exposed upper target while the refill station continues to block a shot that hits it.
- Final Win64 Development Editor build passed. The final headless L_MovementGym run passed five standalone tests, four listen-client tests and two listen-host tests. The host observed two valid hits and one paid miss from the client. The client verified cooldown and low-mana rejection. Reports are in `Saved/Automation/Phase2-SpellStandalone/` and `Saved/Automation/ListenSmoke-20261226-175527-2550/`, with a separate `HostReport/`. Packaging and high-latency testing were not run.
- Launched a separate D3D12 standalone window on L_MovementGym for the owner to play using their normal local settings. Unreal logged a clean exit after the viewport closed. The automated runs used separate processes and test-specific binding slots.

```powershell
$engineRoot = 'F:\EpicGames\UE_5.9'
$project = (Resolve-Path .\WarlockStory.uproject).Path
$editor = Join-Path $engineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& (Join-Path $engineRoot 'Engine\Build\BatchFiles\Build.bat') WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Phase2-SpellBuild-Verified.log" -NoHotReload
& $editor $project -run=pythonscript "-script=$PWD\Scripts\AddMovementGymSpellFixture.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared "-abslog=$PWD\Saved\Logs\Phase2-SpellFixture.log"
$slot = 'WarlockStoryTest_Standalone_' + (Get-Date -Format 'yyyyMMdd-HHmmss-ffff')
$inputOverride = "-ini:Input:[/Script/EnhancedInput.EnhancedInputDeveloperSettings]:InputSettingsSaveSlotName=$slot"
$mcpOverride = '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
& $editor $project /Game/WarlockStory/Maps/L_MovementGym -game -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared $mcpOverride $inputOverride "-abslog=$PWD\Saved\Logs\Phase2-SpellStandalone.log" '-ExecCmds=Automation RunTests WarlockStory.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Phase2-SpellStandalone"
& .\Scripts\TestListenServer.ps1 -EngineRoot $engineRoot -Port 17861 -Headless
```

## Phase 2 — left- and right-hand spells

- Added separate left- and right-hand defaults and cooldown timestamps to the same casting component. Both hands participate in the existing authority path and share player mana. The original primary binding and Blueprint functions continue to control the left hand.
- Kept Fixture Bolt at 30 mana, 35 damage, 1.2 seconds, and 1,800 cm. Added the non-canon Fixture Lance at 20 mana, 20 damage, 0.75 seconds, and 2,400 cm. Both use the existing trace policy. The debug tracer shows the hand offset and Lance has an amber color.
- Ran the fixture script to create `DA_FixtureLance.uasset`. Unreal reported zero errors and warnings. The existing Bolt asset and L_MovementGym map were preserved.
- Added two HUD rows with the current bindings. Extended the spell regression and host observation to check access to one hand while the other cools, shared mana, blocked recasts, and target health.
- Win64 Development Editor compilation passed. Offscreen D3D12 runs passed five standalone tests, four listen-client tests, and two listen-host tests. The host confirmed one left hit, two right hits, and one paid left miss. Reports are in `Saved/Automation/Phase2-HandSpellsStandalone/` and `Saved/Automation/ListenSmoke-20261226-180149-0397/`, with the latter's independent host results in `HostReport/`. Manual appearance, packaging, and higher-latency tests were not run.

```powershell
$engineRoot = 'F:\EpicGames\UE_5.9'
$project = (Resolve-Path .\WarlockStory.uproject).Path
$editor = Join-Path $engineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& $editor $project -run=pythonscript "-script=$PWD\Scripts\AddMovementGymSpellFixture.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared "-abslog=$PWD\Saved\Logs\Phase2-HandSpellFixtures.log"
& (Join-Path $engineRoot 'Engine\Build\BatchFiles\Build.bat') WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Phase2-HandSpellsBuild.log" -NoHotReload
$slot = 'WarlockStoryTest_Standalone_' + (Get-Date -Format 'yyyyMMdd-HHmmss-ffff')
$inputOverride = "-ini:Input:[/Script/EnhancedInput.EnhancedInputDeveloperSettings]:InputSettingsSaveSlotName=$slot"
$mcpOverride = '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
& $editor $project /Game/WarlockStory/Maps/L_MovementGym -game -RenderOffscreen -ResX=800 -ResY=450 -windowed -Unattended -NoSound -NoSplash -DDC=NoShared $mcpOverride $inputOverride "-abslog=$PWD\Saved\Logs\Phase2-HandSpellsStandalone.log" '-ExecCmds=Automation RunTests WarlockStory.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Phase2-HandSpellsStandalone"
& .\Scripts\TestListenServer.ps1 -EngineRoot $engineRoot -Port 17861
```

## Phase 2 — keybound ability slots

- Added numbered slots to the existing spellcasting component. The same authority path resolves an equipped slot, validates aim and cooldown, and spends from shared mana. The hands keep their original mappings and Blueprint functions. The owner HUD reads all four cooldowns and bindings.
- Added non-canon Fixture Spark on **1** and Fixture Pulse on **2**, with separate costs, damage, cooldowns, and tracer colors in their data assets. The generator saved both assets without errors or warnings. Existing hand fixtures and the movement map were preserved.
- Expanded the spell test to exercise the four physical inputs, overlapping cooldowns, failed recasts, a paid miss, and low mana. The separate host test observes authoritative damage and the caster's total spend.
- The Win64 Development Editor build succeeded. Offscreen D3D12 runs on L_MovementGym passed five standalone tests, four listen-client tests, and two listen-host tests. The host confirmed hits from all four slots, one right-hand recast, and a paid ability-1 miss. Reports are in `Saved/Automation/Phase2-KeyboundStandalone/` and `Saved/Automation/ListenSmoke-20261226-180905-3858/`, including the latter's `HostReport/`. Visual playtesting, packaging, and higher network latency were not tested.

```powershell
$engineRoot = 'F:\EpicGames\UE_5.9'
$project = (Resolve-Path .\WarlockStory.uproject).Path
$editor = Join-Path $engineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
& $editor $project -run=pythonscript "-script=$PWD\Scripts\AddMovementGymSpellFixture.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared "-abslog=$PWD\Saved\Logs\Phase2-KeyboundFixtures.log"
& (Join-Path $engineRoot 'Engine\Build\BatchFiles\Build.bat') WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Phase2-KeyboundBuild.log" -NoHotReload
$slot = 'WarlockStoryTest_Standalone_' + (Get-Date -Format 'yyyyMMdd-HHmmss-ffff')
$inputOverride = "-ini:Input:[/Script/EnhancedInput.EnhancedInputDeveloperSettings]:InputSettingsSaveSlotName=$slot"
$mcpOverride = '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
& $editor $project /Game/WarlockStory/Maps/L_MovementGym -game -RenderOffscreen -ResX=800 -ResY=450 -windowed -Unattended -NoSound -NoSplash -DDC=NoShared $mcpOverride $inputOverride "-abslog=$PWD\Saved\Logs\Phase2-KeyboundStandalone.log" '-ExecCmds=Automation RunTests WarlockStory.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Phase2-KeyboundStandalone"
& .\Scripts\TestListenServer.ps1 -EngineRoot $engineRoot -Port 17861
```

## Phase 2 — Death's Servant and enemy retaliation

- Added replicated health and a health label for the arena undead. Live test enemies can retaliate against a visible minion that hits them within their leash. Friendly player damage leaves the minion unharmed. Lethal enemy damage removes it and frees the summoner's slot.
- Applied the Withered King's approved Death's Servant passive at summon creation. The entity asset supplies provisional 1.25× multipliers for undead durability and strike damage. The arena minion has 90 HP and 17.5 strike damage with the passive, from base values of 72 HP and 14 damage.
- Extended the existing summon checks to verify the buffed first hit, incoming retaliation and replicated minion health. Standalone also verifies friendly damage rejection and lethal removal.
- Win64 Development Editor compilation and the Withered King asset commandlet succeeded. Rendered standalone and one-host/one-client checks passed in `Saved/Automation/DeathsServantStandalone` and `Saved/Automation/ListenSmoke-20261226-200042-2518`.
- The existing Movement Gym combat regression uncovered a serialized Recast actor with no usable tile at the enemy's starting point. Both headless and rendered checks failed the route and pursuit assertions before the repair. An editor commandlet could load the map but could not bake navigation while its build lock was active. `Scripts/RebuildMovementGymNavigation.py` removed only the default generated cache, leaving the original navigation bounds, geometry and fixtures in the map. Runtime logs showed the tiles rebuilding after launch. The pre-repair map is backed up in `Saved/Backups/MovementGymNavRefresh`.
- The rendered Movement Gym regression passed after the repair in standalone and on both listen-server peers. It covered the route around cover, player pursuit, attack, return, and the existing spell resistance and loadout checks. Reports are in `Saved/Automation/DeathsServantCombatFinal` and `Saved/Automation/ListenSmoke-20261226-200458-1776`.
- The next arena fixture can exercise the Crimson Sovereign's Blood life drain using health restored from damage actually applied on the server.

```powershell
$build = 'F:\EpicGames\UE_5.9\Engine\Build\BatchFiles\Build.bat'
$editor = 'F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = "$PWD\WarlockStory.uproject"
& $build WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Phase2-DeathsServantBuild.log" -NoHotReload
& $editor $project -run=pythonscript "-script=$PWD\Scripts\CreateAncientEntityDefinitions.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared
& $editor $project /Game/WarlockStory/Maps/L_ArcaneTestingGrounds -game -RenderOffscreen -Unattended '-ExecCmds=Automation RunTests WarlockStory.SummonFixture.Standalone' '-TestExit=Automation Test Queue Empty'
& ./Scripts/TestListenServer.ps1 -SummonFixture -Port 17862
```

## Phase 2 — Withered King practice summon

- Added `DA_FixtureNecromancySummon` and a native primitive undead minion. The arena spell requires Withered King and primary Necromancy affinity. Its provisional cost is 25 mana, with a two-second slot cooldown, one active minion per caster, and a 35-second lifetime.
- The minion follows the caster with Unreal navigation and attacks living test enemies inside its owner leash. The server resolves placement, pathing, strike cooldown and damage. Co-op clients can select their own arena entity, and shared fixture commands remain host-controlled.
- The project compiled and the asset commandlet saved the fixture with zero errors and warnings. The first test reached a valid spawn point, then exposed that Unreal assigns AI pawn ownership to its controller. The minion now replicates a separate summoner reference for follow, attribution, and cleanup.
- The final Win64 Development Editor build passed. Rendered standalone and both one-client listen-server checks passed. They verified the minion followed the caster across the courtyard and dealt damage to a live test enemy. The client paid the summon cost on the server and saw the result. Standalone also verified the one-minion limit and reset. Reports are in `Saved/Automation/NecromancySummonStandaloneFinal` and `Saved/Automation/ListenSmoke-20261226-195428-3090`.

```powershell
$build = 'F:\EpicGames\UE_5.9\Engine\Build\BatchFiles\Build.bat'
$editor = 'F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = "$PWD\WarlockStory.uproject"
& $build WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Phase2-SummonBuild.log" -NoHotReload
& $editor $project -run=pythonscript "-script=$PWD\Scripts\CreateNecromancySummonFixture.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared
& $editor $project /Game/WarlockStory/Maps/L_ArcaneTestingGrounds -game -RenderOffscreen -Unattended '-ExecCmds=Automation RunTests WarlockStory.SummonFixture.Standalone' '-TestExit=Automation Test Queue Empty'
& ./Scripts/TestListenServer.ps1 -SummonFixture -Port 17862
```

## Phase 2 — Gravity Niagara and school impact prototypes

- Created eight Niagara systems and eight original sprite materials. The Gravity stone pulses on grab, shows animated pressure rings while held, and emits a directional burst when thrown. The server replicates the hold state for relevant peers. Release and reset remove the attached effect, with an unreliable event carrying brief burst presentation.
- The existing Bolt, Lance, Spark, Pulse, and Burst fixtures now display Void rifts, Shadow smoke, Soul wisps, Necromancy mist, and Blood tendrils. Spell tuning and actual magic school permissions are independent from the presentation school. The distinct particle masks use built-in Niagara emitter templates and project-authored material graphs.
- The initial build was blocked by Live Coding in the previous standalone test window. Closing that session cleared the build lock. The subsequent Win64 Development Editor build passed. The authoring commandlet compiled and saved all eight Niagara systems with zero errors or warnings.
- Rendered standalone checks passed for Gravity, the four basic spell impacts, and Burst. The first rendered Gravity host and client checks also passed. A rendered capture prompted an adjustment to make the hold rings clear the stone surface.
- The hold renderer now draws a fixed-size emitter sprite with its mask offset toward the camera. The [updated standalone capture](../Saved/GravityNiagaraHold.png) shows both rings around the stone. The first broader co-op regression recorded a scripted recast after the observed cooldown interval had expired. Niagara systems now load before the first cast to remove synchronous first-use asset loading from that path.
- Final Gravity checks passed in rendered standalone and on both one-client listen-server peers. Reports are in `Saved/Automation/NiagaraGravityVerifiedStandalone` and `Saved/Automation/ListenSmoke-20261226-193736-1976`. The standalone reports for the school impacts are `Saved/Automation/NiagaraSchoolsStandalone` and `Saved/Automation/NiagaraBloodStandalone`.
- All six checks in the rendered Movement Gym listen-server rerun passed, including Niagara impacts from the four starting spells. Both rendered Blood Burst checks passed on the host and client. Reports are in `Saved/Automation/ListenSmoke-20261226-193822-2315` and `Saved/Automation/ListenSmoke-20261226-193917-9975`.

```powershell
$build = 'F:\EpicGames\UE_5.9\Engine\Build\BatchFiles\Build.bat'
$editor = 'F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = "$PWD\WarlockStory.uproject"
& $build WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Phase2-NiagaraBuild.log" -NoHotReload
& $editor $project -run=pythonscript "-script=$PWD\Scripts\CreateArcaneNiagaraEffects.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared
& $editor $project /Game/WarlockStory/Maps/L_ArcaneTestingGrounds -game -RenderOffscreen -ResX=1280 -ResY=720 -Unattended '-ExecCmds=Automation RunTests WarlockStory.GravityFixture.Standalone' '-TestExit=Automation Test Queue Empty' -GravityFxPreview
& $editor $project /Game/WarlockStory/Maps/L_MovementGym -game -RenderOffscreen -Unattended '-ExecCmds=Automation RunTests WarlockStory.Standalone.Spellcasting' '-TestExit=Automation Test Queue Empty'
& $editor $project /Game/WarlockStory/Maps/L_MovementGym -game -RenderOffscreen -Unattended '-ExecCmds=Automation RunTests WarlockStory.BurstFixture.Standalone' '-TestExit=Automation Test Queue Empty'
& ./Scripts/TestListenServer.ps1 -Port 17862 -GravityFixture
```

## Phase 2 — Gravity hold and arena textures

- Fixture Gravity now uses the same slot for grabbing and throwing. The server traces and exclusively claims one stone, moves it toward the sampled view direction, and replicates the motion. Pressing the slot again throws it and starts its cooldown. Insufficient mana prevents a claim. Arena reset and lost ownership release the claim and restore gravity.
- Blender generated two original 512 × 512 packed surface maps. The editable source stores both maps and four textured materials. A headless reopen verified the texture references. Unreal imported both PNGs and updated the existing basalt, weathered stone, trim, and iron material graphs. The geometry, collision, and level layout stayed in place.
- The arena surfaces use object-relative triplanar sampling in Unreal. Blender uses value, roughness, and relief from the packed maps. The Unreal pass uses value and roughness, with metallic response on the iron. The first Unreal import attempt exposed a Python struct constructor difference. The corrected commandlet saved all four graphs with zero errors and zero warnings.
- The Win64 Development Editor build passed. The rendered standalone test passed in `Saved/Automation/GravityHoldStandaloneFinal`; it also checked that a player without mana cannot grab. The headless listen host and client passed in `Saved/Automation/ListenSmoke-20261226-192106-4021`. The rendered arena loaded the updated materials without shader compilation errors in the test log.

```powershell
$build = 'F:\EpicGames\UE_5.9\Engine\Build\BatchFiles\Build.bat'
$editor = 'F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$blender = 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe'
$project = "$PWD\WarlockStory.uproject"
& $build WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\GravityHoldBuild.log" -NoHotReload
& $blender --background "$PWD\Assets\ArcanePrototype\ArcanePrototype.blend" --python-exit-code 1 --python "$PWD\Scripts\TextureArcanePrototype.py"
foreach ($script in @('CreateGravityFixture.py', 'ApplyArcaneTextures.py')) {
    & $editor $project -run=pythonscript "-script=$PWD\Scripts\$script" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared
}
& $editor $project /Game/WarlockStory/Maps/L_ArcaneTestingGrounds -game -RenderOffscreen -ResX=1280 -ResY=720 -Unattended '-ExecCmds=Automation RunTests WarlockStory.GravityFixture.Standalone' '-TestExit=Automation Test Queue Empty'
& ./Scripts/TestListenServer.ps1 -Port 17862 -GravityFixture -Headless
```

## Phase 2 — Arena Gravity fixture

- Added the arena-only `DA_FixtureGravity` spell asset. It costs 15 mana, has a 1.1-second cooldown and applies a configurable upward and outward impulse to a traced arena stone. The server applies the push and replicates the prop's resulting movement. The cast reuses the existing impact visuals with a pale blue tint.
- The arena starts with an Unbound Void practice identity and the fixture in ability slot 2. Crimson Sovereign also passes Gravity access. Withered King cannot cast it. Arena selection remains temporary. The existing map and its placed stones are reused without rebuilding the level.
- Unreal Engine 5.9 completed the Win64 Development Editor build. The Gravity asset commandlet saved the new asset with zero errors and zero warnings.
- The first standalone run hit and displaced the stone. Its reset assertion used the resting position after the irregular stone rolled, while reset restores the authored spawn transform. The rerun checks the authored transform.
- Standalone, listen host and listen client all passed. The client cast moved the authoritative stone and the client observed the resulting displacement. Reports are in `Saved/Automation/GravityStandaloneFinal` and `Saved/Automation/ListenSmoke-20261226-191054-9730`.

```powershell
$build = 'F:\EpicGames\UE_5.9\Engine\Build\BatchFiles\Build.bat'
$editor = 'F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = "$PWD\WarlockStory.uproject"
& $build WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\GravityBuild.log" -NoHotReload
& $editor $project -run=pythonscript "-script=$PWD\Scripts\CreateGravityFixture.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared
& $editor $project /Game/WarlockStory/Maps/L_ArcaneTestingGrounds -game -RenderOffscreen -ResX=800 -ResY=450 -windowed -Unattended -NoSound -NoSplash -DDC=NoShared '-ExecCmds=Automation RunTests WarlockStory.GravityFixture.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\GravityStandaloneFinal"
& ./Scripts/TestListenServer.ps1 -Port 17862 -GravityFixture
```

## Phase 2 — impact targeting, approved entities, and the Arcane arena

- Added data-driven single-hit and impact area targeting. The optional **Fixture Burst** costs 25 mana, has a 1.8 second cooldown, and deals 24 flat damage in a 325 cm radius when the server trace hits. Those values are development fixtures. A miss spends mana and starts cooldown. Cover, the radius limit and player protection apply on the authority.
- The Burst asset and four additional gym targets were generated with the existing fixture script. Standalone and one-host/one-client tests passed. Both nearby targets took exactly one damage application, the covered and distant targets stayed intact, and the recast and miss checks passed. Reports are in `Saved/Automation/Phase2-BurstStandalone` and `Saved/Automation/ListenSmoke-20261226-185119-6065`.
- Found the supplied entity package in `C:\WarlockStory_Handover\Ancient_Entites`, read all four files, and copied them unchanged to `ancient_entities/`. All four source hashes matched. Updated the GDD cross-references, requirements register, roadmap, chapter criteria, architecture and open decisions. Generated the three approved entity definitions. Standalone entity access automation passed in `Saved/Automation/EntityRulesStandalone`.
- Blender 5.3.1 generated the editable source scene and nine FBXs under `Assets/ArcanePrototype`. Unreal imported all nine static meshes, authored five kit materials, verified the imported floor scale, and saved `L_ArcaneTestingGrounds`. The first import passes exposed commandlet limitations with collision editing and instance replication. The finished generator uses collision generation at FBX import and a native replicated physics prop.
- The arena has a ruined courtyard, indoor ritual chamber, dungeon obstacles, stationary and moving targets, two enemy spawn markers, a summon marker, room for local co-op, and four resettable physics props. The host can switch practice entities, restore resources, reset cooldowns, spawn and clear enemies, toggle invulnerability, reset fixtures, and view live status. The practice choice is isolated from the campaign binding.
- Win64 Development Editor build succeeded. The rendered standalone arena smoke passed at 1920 × 1080. The quiet courtyard sample on the RTX 5060 averaged 152.1 FPS across 457 frames with 6.58 ms mean and 8.29 ms p95 wall-clock frame times. It was a three-second offscreen sample after warmup. Production Niagara effects, co-op stress testing, and GPU profiling remain open.
- Both Arcane listen-server smoke checks passed in `Saved/Automation/ListenSmoke-20261226-190116-3117`. All five Movement Gym standalone regressions passed in `Saved/Automation/ArcaneFoundationRegressionStandalone`, and all six listen regressions passed in `Saved/Automation/ListenSmoke-20261226-190203-2246`.

```powershell
$build = 'F:\EpicGames\UE_5.9\Engine\Build\BatchFiles\Build.bat'
$editor = 'F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$blender = 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe'
$project = "$PWD\WarlockStory.uproject"
& $build WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\ArcaneFoundationBuild.log" -NoHotReload
foreach ($script in @('AddMovementGymSpellFixture.py','CreateAncientEntityDefinitions.py')) {
    & $editor $project -run=pythonscript "-script=$PWD\Scripts\$script" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared
}
& $blender --background --factory-startup --python-exit-code 1 --python "$PWD\Scripts\GenerateArcanePrototype.py" -- "$PWD\Assets\ArcanePrototype"
& $editor $project -run=pythonscript "-script=$PWD\Scripts\CreateArcaneTestingGrounds.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared
& $editor $project /Game/WarlockStory/Maps/L_ArcaneTestingGrounds -game -RenderOffscreen -ResX=1920 -ResY=1080 -ForceRes -windowed -Unattended -NoSound -NoSplash -DDC=NoShared '-ExecCmds=Automation RunTests WarlockStory.ArcaneFixture.Standalone' '-TestExit=Automation Test Queue Empty'
& ./Scripts/TestListenServer.ps1 -Port 17861 -BurstFixture
& ./Scripts/TestListenServer.ps1 -Port 17862 -ArcaneFixture
& ./Scripts/TestListenServer.ps1 -Port 17863
```

## Phase 2 — navigation and placeholder spell effects

- The Movement Gym now has navigation bounds and solid cover. The test enemy uses server-side Recast path following during pursuit and return. It can investigate its last sighting briefly and needs direct sight to attack.
- Replaced the fixture spell debug lines with a cast flash, travelling streak, and impact pulse. Each rendering peer spawns its own short-lived effect using the existing unreliable cast event and the spell definition's tint. Hit resolution, damage, mana, and cooldowns still run on the authority.
- The final asset authoring commandlet saved `M_FixtureSpellEffect` with zero errors and zero warnings. Its initial headless run saved the map but could not explicitly recompile shaders. The script now saves the graph and lets Unreal compile it when loaded by a renderer. The previous map is in `Saved/Backups/Phase2-Navigation/`.
- Resolved the initial C++ build error by including the path-following API. The initial listen client combat run exposed a test that expected enemy state and player health to arrive in the same frame. The test now observes enemy movement, attack state, and lost health independently. The host passed the initial run.
- Win64 Development Editor rebuild succeeded. Standalone combat passed in `Saved/Automation/Phase2-NavigationEffectsStandaloneFinal`, and all five standalone regression tests passed in `Saved/Automation/Phase2-NavigationRegressionStandalone`. Both listen combat tests passed in `Saved/Automation/ListenSmoke-20261226-184016-4151`. All six listen regression checks passed in `Saved/Automation/ListenSmoke-20261226-184110-3281`.
- These were offscreen engine checks. Manual review of effect appearance, packaged verification, advanced targeting, and production effects remain open.
- The changes cover `WarlockStoryTestEnemy`, `WarlockStoryEnemyDefinition`, `WarlockStorySpellcastingComponent`, the new `WarlockStorySpellVisual`, the runtime module dependencies, and `CombatFixtureTest.cpp`. The editor script updated `L_MovementGym.umap` and created the fixture material. `DefaultEngine.ini` enables dynamic navigation and `DefaultGame.ini` includes the fixture effect folder when cooking.

```powershell
$build = 'F:\EpicGames\UE_5.9\Engine\Build\BatchFiles\Build.bat'
$editor = 'F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = "$PWD\WarlockStory.uproject"
& $build WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Phase2-NavigationEffectsBuild.log" -NoHotReload
& $editor $project -run=pythonscript "-script=$PWD\Scripts\AddMovementGymNavigationAndEffects.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared "-abslog=$PWD\Saved\Logs\Phase2-AuthorNavigationEffects.log"
& $editor $project -game -RenderOffscreen -ResX=800 -ResY=450 -windowed -Unattended -NoSound -NoSplash -DDC=NoShared '-ExecCmds=Automation RunTests WarlockStory.CombatFixture.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Phase2-NavigationEffectsStandaloneFinal"
& $editor $project -game -RenderOffscreen -ResX=800 -ResY=450 -windowed -Unattended -NoSound -NoSplash -DDC=NoShared '-ExecCmds=Automation RunTests WarlockStory.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Phase2-NavigationRegressionStandalone" "-ini:Input:[/Script/EnhancedInput.EnhancedInputDeveloperSettings]:InputSettingsSaveSlotName=WarlockStoryTest_Standalone_$(Get-Date -Format 'yyyyMMdd-HHmmss-ffff')"
& ./Scripts/TestListenServer.ps1 -Port 17861 -CombatFixture
& ./Scripts/TestListenServer.ps1 -Port 17861
```

## Phase 2 — enemy resistance and spell loadout

- Added a non-canon test enemy with data-defined health, line-of-sight detection, direct pursuit, timed attacks using Unreal damage, and a leash. The server runs the AI and replicates enemy movement, health and behavior state. Authored 50% resistance to Fixture Pulse's damage type in `DA_TestEnemy`. Existing dummy damage remains unchanged.
- Added a keyboard loadout panel and owner-only equipped-spell replication. The authority validates catalog and slot indices and rejects a swap if either slot is cooling. The four action mappings retain their semantics after a swap. The panel blocks gameplay input while open.
- The fixture script added the enemy to the existing map and assigned the Pulse damage type. It reported zero errors and warnings. The prior map and Pulse asset were backed up in `Saved/Backups/`.
- The isolated combat test verifies resisted and full damage, rejection of a cooldown swap, blocked casting while the panel is open, the newly equipped cast, and pursuit, attack, and leash behavior. The listen host independently observes the remote player's equipped state, damage, and enemy behavior.
- The Win64 Development Editor build and offscreen D3D12 combat fixture passed in standalone and with one host and one client. Reports are in `Saved/Automation/Phase2-CombatFixtureStandalone/` and `Saved/Automation/ListenSmoke-20261226-182320-4309/`. Manual gameplay feel, animation, packaging, and higher-latency play were not checked.
- Existing regressions also passed after the final build: five standalone, four listen-client, and two listen-host tests in headless mode. Reports are in `Saved/Automation/Phase2-CombatRegressionStandalone/` and `Saved/Automation/ListenSmoke-20261226-182439-0176/`.

```powershell
$engineRoot = 'F:\EpicGames\UE_5.9'
$project = (Resolve-Path .\WarlockStory.uproject).Path
$editor = Join-Path $engineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$build = Join-Path $engineRoot 'Engine\Build\BatchFiles\Build.bat'
& $build WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Phase2-EnemyBuild.log" -NoHotReload
& $editor $project -run=pythonscript "-script=$PWD\Scripts\AddMovementGymTestEnemy.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared "-abslog=$PWD\Saved\Logs\Phase2-EnemyFixture.log"
& $build WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWD\Saved\Logs\Phase2-CombatLoadoutBuild.log" -NoHotReload
$slot = 'WarlockStoryTest_Standalone_' + (Get-Date -Format 'yyyyMMdd-HHmmss-ffff')
$inputOverride = "-ini:Input:[/Script/EnhancedInput.EnhancedInputDeveloperSettings]:InputSettingsSaveSlotName=$slot"
$mcpOverride = '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
& $editor $project /Game/WarlockStory/Maps/L_MovementGym -game -RenderOffscreen -ResX=800 -ResY=450 -windowed -Unattended -NoSound -NoSplash -DDC=NoShared $mcpOverride $inputOverride "-abslog=$PWD\Saved\Logs\Phase2-CombatFixtureStandalone.log" '-ExecCmds=Automation RunTests WarlockStory.CombatFixture.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Phase2-CombatFixtureStandalone"
& .\Scripts\TestListenServer.ps1 -EngineRoot $engineRoot -Port 17861 -CombatFixture
$slot = 'WarlockStoryTest_Standalone_' + (Get-Date -Format 'yyyyMMdd-HHmmss-ffff')
$inputOverride = "-ini:Input:[/Script/EnhancedInput.EnhancedInputDeveloperSettings]:InputSettingsSaveSlotName=$slot"
& $editor $project /Game/WarlockStory/Maps/L_MovementGym -game -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared $mcpOverride $inputOverride "-abslog=$PWD\Saved\Logs\Phase2-CombatRegressionStandalone.log" '-ExecCmds=Automation RunTests WarlockStory.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\Saved\Automation\Phase2-CombatRegressionStandalone"
& .\Scripts\TestListenServer.ps1 -EngineRoot $engineRoot -Port 17861 -Headless
```

## Phase 2 — arena spellbook, target models, and presentation

- Implemented the nine named Ancient Entity ultimates and four starting spell assets under `/Game/WarlockStory/Dev/Spellbook`. Existing Gravity and Raise Undead fixtures round out the documented opening roles. The arena requires the matching entity and primary school. All new spells are practice-only. The two forms use timed school damage buffs and auras. Summon ultimates raise up to three minions within one active group per player.
- Added Void Hunger and Forbidden Vitality practice tuning to the approved entity assets. Added a suppressible enemy caster and expanded the existing HUD with entity, school, tier, cost, cooldown, description, and the active-form timer.
- Blender 5.3.1 saved the editable source and exported straw and armored dummies, an undead servant, and a Blood construct. Unreal imported all four, placed the target variants, and compiled six new Niagara systems. The import succeeded with four FBX smoothing-group warnings.
- The Win64 Development Editor build passed. Rendered arena standalone verified entity restrictions and casting for all 13 new spells. It also verified both three-minion groups, suppression, root, health and mana return, and the two timed forms. Rendered listen-server host and client checks passed for remote entity selection, Sovereign Ascension and the authoritative mana and cooldown state.
- Reports are in `Saved/Automation/ArenaSpellbookStandalone` and `Saved/Automation/ListenSmoke-20261226-202238-7752`. The original summon follow, retaliation, and damage regression passed on both listen peers on rerun in `Saved/Automation/ListenSmoke-20261226-202255-2214`. Earlier summon runs did not find valid placement. No new 1080p performance measurements were collected.

```powershell
$build = 'F:EpicGamesUE_5.9EngineBuildBatchFilesBuild.bat'
$editor = 'F:EpicGamesUE_5.9EngineBinariesWin64UnrealEditor-Cmd.exe'
$project = "$PWDWarlockStory.uproject"
$blender = (Get-ChildItem .tools -Filter blender.exe -Recurse | Select-Object -First 1).FullName
& $blender -b "$PWDAssetsArcanePrototypeArcanePrototype.blend" --python ScriptsAddArcanePracticeModels.py
& $build WarlockStoryEditor Win64 Development "-Project=$project" -NoHotReload
& $editor $project -run=pythonscript "-script=$PWDScriptsUpdateArenaSpellbook.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared
& $editor $project /Game/WarlockStory/Maps/L_ArcaneTestingGrounds -game -RenderOffscreen -Unattended '-ExecCmds=Automation RunTests WarlockStory.ArenaSpellbook.Standalone' '-TestExit=Automation Test Queue Empty'
& .ScriptsTestListenServer.ps1 -SpellbookFixture -Port 17862
```

## Phase 2 — combat mana recovery

- Added server-authoritative mana recovery to the native resources component. The test enemy credits actual damage to the player or summoner. Incoming damage from another controller can also start the window. Arena resets clear combat recovery.
- Editable prototype defaults are five mana per second, an eight-second window refreshed by damage, and a two-second delay after spending. Target dummies and the refill station do not trigger recovery. Player health and mana still replicate only to their owner.
- Adjusted the summon regression to check the exact cost when the minion spawns and to compare mana immediately before and after a rejected recast. The first Movement Gym regression failed three assertions that froze mana at old values after recovery had started. The updated fixture measures each action against the live mana baseline, checks that blocked input deals no damage, and still requires the resisted cast and cooldown. The first build overlapped a header edit and failed. The completed-source Win64 Development Editor rebuild succeeded. Rendered standalone passed in `Saved/Automation/CombatManaStandalone`. The rendered listen-server host and client checks passed in `Saved/Automation/ListenSmoke-20261226-203142-6922`. The client cast a spell, received server recovery and could not spend or grant mana locally. The host remained at full mana. The final rendered Movement Gym combat regression and the Arcane Grounds summon regression passed on host and client in `Saved/Automation/ListenSmoke-20261226-203339-1100` and `Saved/Automation/ListenSmoke-20261226-203433-0788`.

```powershell
$build = 'F:EpicGamesUE_5.9EngineBuildBatchFilesBuild.bat'
$editor = 'F:EpicGamesUE_5.9EngineBinariesWin64UnrealEditor-Cmd.exe'
$project = "$PWDWarlockStory.uproject"
& $build WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWDSavedLogsCombatManaBuildFinal.log" -NoHotReload
& $editor $project /Game/WarlockStory/Maps/L_ArcaneTestingGrounds -game -RenderOffscreen -Unattended '-ExecCmds=Automation RunTests WarlockStory.CombatMana.Standalone' '-TestExit=Automation Test Queue Empty'
& .ScriptsTestListenServer.ps1 -CombatManaFixture -Port 17864
& .ScriptsTestListenServer.ps1 -CombatFixture -Port 17865
& .ScriptsTestListenServer.ps1 -SummonFixture -Port 17866
```

## Eldermere geography integration

- Read all seven files in the v1.0 package, including the SVG topology reference. Found the package at `C:/WarlockStory_Handover/world_geography` and copied it into the project root. Verified every copied file against its source hash. Integrated the requirements across the GDD, requirements register, AGENTS.md, technical architecture, roadmaps, and decisions.
- The owner approved the first blockout envelopes pending representative streaming validation. Exact borders, coordinates and unnamed settlements remain open, as do cross-region co-op policy and final architecture. The project retains GDD and entity rules. The full background routing table was unavailable in this geography package. Future acceptance covers all 21 profession/entity combinations.
- Added a separate World Partition probe with two clusters 2.5 km apart. The map authoring and conversion commandlets both succeeded. The first native build exposed an explicit pawn pointer conversion required by UE 5.9. The corrected build succeeded. The first rendered run loaded and unloaded cells but failed the landing trace at a modular stone seam. The probe now checks solid paving and aborts a relocation without valid collision.

```powershell
$editor = 'F:EpicGamesUE_5.9EngineBinariesWin64UnrealEditor-Cmd.exe'
$build = 'F:EpicGamesUE_5.9EngineBuildBatchFilesBuild.bat'
$project = "$PWDWarlockStory.uproject"
& $editor $project -run=pythonscript "-script=$PWDScriptsCreateRegionStreamingProbe.py" -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared
& $editor $project -run=WorldPartitionConvertCommandlet /Game/WarlockStory/Dev/Streaming/L_RegionStreamingProbe -AllowCommandletRendering -ConversionSuffix -Unattended -NoSound -NoSplash -DDC=NoShared
& $build WarlockStoryEditor Win64 Development "-Project=$project" "-Log=$PWDSavedLogsRegionProbeBuild.log" -NoHotReload
& $editor $project /Game/WarlockStory/Dev/Streaming/L_RegionStreamingProbe_WP -game -RenderOffscreen -ResX=1920 -ResY=1080 -windowed -Unattended -NoSound -NoSplash -DDC=NoShared '-ExecCmds=Automation RunTests WarlockStory.RegionStreaming.Standalone' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWDSavedAutomationRegionStreaming1080"
```

The corrected 1080p standalone run passed. Destination preload was 167.4 ms, origin cell unload was 7.7 ms after relocation, and the 492-frame quiet sample averaged 6.11 ms with 7.55 ms p95. Process working set at completion was 2,768.8 MiB. See `Saved/Automation/RegionStreaming1080`. VRAM, full terrain, co-op, and inter-map travel were outside this isolated probe.

## Phase 3 — Git baseline and campaign setup

- Established local baseline commit 66fe697, excluding generated files, Python caches, recovery copies and tokens. Connected origin to the user-provided GitHub repository and merged its README-only history into the local branch with merge d98f823. Kept the fuller local project README. Disabled the unused Android file server settings for this Windows project and left its token empty.
- Generated L_CampaignSetup and added the native three-slot menu, stable saved campaign ID, display name and permanent entity binding. The versioned store uses an exclusive writer handle, a staged replacement, and a backup. A story-gate round trip is part of this foundation. Village routing remains pending the approved background package.
- The first tracked-tree build exposed pre-existing unity collisions among short anonymous-namespace names in two test files. Renaming the identifiers fixed that clean-build issue. The first corrupted record check exposed an engine save deserialization assertion. Explicit bounded JSON validation now rejects invalid records before restoring state.

- The corrected Win64 Development Editor build and campaign map commandlet passed. Both rendered standalone tests passed in separate Unreal processes. Creation used the native menu's entity and create controls. Load restored the selected entity, character name and story flag. Corruption of the isolated primary fell back to its backup, and the future-version fixture stayed intact. Reports are in Saved/Automation/CampaignSetupVerifiedCreate and Saved/Automation/CampaignSetupVerifiedLoad.
- Build with Build.bat WarlockStoryEditor Win64 Development -NoHotReload. Generate the setup map with the Unreal Python commandlet and Scripts/CreateCampaignSetup.py. Run WarlockStory.Campaign.Create and WarlockStory.Campaign.Load with one fresh WarlockCampaignTestRun GUID as documented in CampaignSetup.md.

- The rendered Movement Gym regression also passed, with four client checks and two independent host checks. Report: Saved/Automation/ListenSmoke-20261226-210313-9463. This regression verifies existing development co-op; campaign setup itself remains standalone before the story gate.
The full Win64 Development Editor unity build also passed with -DisableAdaptiveUnity.

## Phase 3 — campaign staging loadout and starter grants

- Reproduced the reported mismatch from the implementation: Campaign Setup offered default neutral fixture spells, then permanent binding correctly denied those fixtures. Staging now starts with a separate empty loadout and uses the bound entity's data-authored starter kit. The exact membership check is additional to the approved affinity rules. Saved campaigns use the same grant on entering staging and need no schema change. Non-staging fixture behavior is unchanged.
- Added a staging target, refill station, simulated Gravity stone, and summon navigation bounds. Reused the existing Void and Blood attacks, Gravity and Raise Undead. The Withered vitality prototype uses Necromancy. Spell naming and numerical tuning remain provisional.
- The Blender visual pass produced a four-material conduit pedestal with an editable source and FBX. The Unreal import passed with zero errors and zero warnings. The pedestal is decorative in the map and the original Blender source remains in Assets/StagingPedestal.
- Win64 Development Editor compiled with -DisableAdaptiveUnity. The staging commandlets authored the starter kits and placed the pedestal. The rendered standalone Void, Withered and Crimson cases passed in Saved/Automation/StagingVoid, Saved/Automation/StagingWithered, and Saved/Automation/StagingCrimson. They checked real target damage and the entity utility, and rejected unrelated spells and ultimates. Village routing and final spell discovery remain pending.

- The rendered campaign save/load round trip also passed in Saved/Automation/StagingCampaignCreate and Saved/Automation/StagingCampaignLoad. The load test confirmed that entering staging after restart grants the saved entity's starting attack. All six Movement Gym listen-server regressions passed with one host and one client in Saved/Automation/ListenSmoke-20261226-211348-4645. Tests used isolated campaign profiles.
- Ran Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity, the Unreal Python commandlet with Scripts/CreateCampaignSetup.py and Scripts/PlaceStagingPedestal.py, the five standalone automation cases, and Scripts/TestListenServer.ps1 -Port 17869.

## Phase 3 — corruption events and save migration

- Published the preceding verified starter-spell fix and conduit pedestal to GitHub main at bd4c5e9.
- Added bounded authority-side corruption, named events configured per existing entity profile, an owner-only HUD meter, and provisional damage scaling for eligible spells. Campaign staging has exposure and resistance controls. The arena has temporary, owner-scoped practice commands. No village route or final story consequence was assigned.
- Added campaign save version 2 with corruption and backward-compatible reads of version 1. An old record starts at zero, keeps its identity and story flags, and upgrades on the next save.
- The Blender subagent created the editable corruption reliquary and FBX, with successful reopen and round-trip checks. The Win64 unity build passed, then the Unreal Python commandlet configured the three profiles and placed the reliquary and resistance altar on Campaign Setup. The commandlet reported no errors or warnings.

- Campaign creation and restart/load passed in Saved/Automation/CorruptionCampaignCreate and Saved/Automation/CorruptionCampaignLoad, including a version-1 migration and version-2 save. The rendered corruption RPC and owner-replication checks passed on both listen peers in Saved/Automation/ListenSmoke-20261226-212256-9732.
- Void and Crimson starter checks passed in Saved/Automation/CorruptionStagingVoid and Saved/Automation/CorruptionStagingCrimson. The first Withered run passed its corruption assertions but failed the summon regression. Verbose logging found no navigation at the spawn point after the staging map save. The authoring script now removes the generated Recast cache and preserves the authored bounds so the game rebuilds it. The refresh commandlet reported a crowd-manager warning while removing the cache.
- Withered passed on the repaired map in Saved/Automation/CorruptionStagingWitheredFinal. The server spawned its servant on rebuilt navigation and the test passed damage and bounded corruption checks.

## Phase 3 — owned conduits and equipment grants

- Implemented a bounded, authority-owned conduit inventory with unique instance IDs and one provisional equipment slot. The staging menu exposes owned conduits and engraved practice runes. Stage pickups supply once per character, and the existing school and binding checks limit which conduit can be equipped. An equipped rune enters the spell loadout and is removed on unequip. Swapping cannot bypass its active cooldown.
- The Blender visual work produced the grip-centered hand conduit and verified the editable source and FBX round trip. Unreal imported and placed the two conduit displays. Asset authoring finished with zero errors and emitted the expected crowd-manager warning while clearing cached staging navigation before resaving the map.
- Campaign version 3 stores owned conduit IDs and the equipped instance. Old campaigns start without conduits. Tests reject duplicate instance IDs and verify version-2 corruption data survives migration. The production village routing table is still pending.
- Ran Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity and the Unreal Python commandlet with Scripts/CreateStagingConduits.py. The Win64 build passed. The two rendered campaign cases passed in Saved/Automation/ConduitCampaignCreate and Saved/Automation/ConduitCampaignLoad, using isolated slots.

- Rendered listen host and client passed the conduit ownership, privacy, rune equip and revocation test in Saved/Automation/ListenSmoke-20261226-213543-0243. The existing headless Movement Gym regression passed all six checks in Saved/Automation/ListenSmoke-20261226-213530-9480, including the unchanged fixture spell loadouts.

## Phase 3 — campaign tutorial practice trial

- Published the verified corruption and conduit inventory work, including Blender sources, export files and generator scripts, to GitHub main at 0fc19a7.
- Added a practice trial to L_CampaignSetup. The player starts at an interaction marker, performs the bound entity's starter action, and uses the exit checkpoint to save. Void must throw the marked Gravity stone, Withered must summon near the marked remains, and Crimson must heal from Blood Siphon on the marked target. Authority records the actions through the existing campaign story gates. Progress uses the current save format.
- The Blender subagent produced the editable gothic exit frame and verified the FBX round trip. The Unreal Python commandlet imported the mesh and saved the map. It reported zero errors and one crowd-manager warning when refreshing the staging navigation cache. The Withered runtime test successfully spawned a servant on the rebuilt navigation.
- Ran `Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity`, the Unreal Python commandlet with `Scripts/CreateTutorialTrial.py`, and `Scripts/TestListenServer.ps1 -Headless -Port 17873`. The Win64 Development Editor build passed. All six Movement Gym checks passed with one listen host and one client in `Saved/Automation/ListenSmoke-20261226-214250-0294`.
- Ran `UnrealEditor-Cmd.exe` on L_CampaignSetup with `-game -RenderOffscreen` and `Automation RunTests WarlockStory.TutorialTrial.<case>`. All four standalone cases passed in `Saved/Automation/TutorialTrialVoid`, `TutorialTrialWithered`, `TutorialTrialCrimson`, and `TutorialTrialReload`. The entity cases reject early completion, exercise the real starter spell and read the saved checkpoints. Reload uses the Void run's isolated save in a fresh process.
- The practice trial is local development work. The authored entity introductions, chapter progression, co-op unlock and village routing remain pending. The practice interactions were automated through their gameplay interfaces. The visual and input feel still need a manual pass.

## Phase 3 — standalone corrupted-beast rehearsal

- Added a practice boss after the saved tutorial. The marker starts a single authority-controlled encounter and does not spawn a second beast while the encounter is active. It saves a separate practice victory after the player defeats the beast and returns to claim it. The checkpoint uses the existing save schema. Chapter escape, co-op unlock, and village routing continue to wait on their own milestones.
- Reused the test enemy's AI, movement, damage rules, and capsule collision. A separate enemy data asset holds provisional combat tuning and presentation. The Blender subagent generated the floor-pivoted mesh, editable Blender source, and FBX. Unreal imported the mesh and saved it in Dev/ArcaneKit, then saved the enemy definition and Campaign Setup map.
- Ran `Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity`. The first automation compile used a private character method. The corrected test checks the focus trace and calls the public interaction interface. The Win64 Development Editor rebuild succeeded. The Unreal Python commandlet with `Scripts/CreatePracticeBoss.py` passed with zero errors and one crowd-manager warning during staging navigation refresh.
- The rendered `WarlockStory.PracticeBeast.Victory` and `WarlockStory.PracticeBeast.Reload` runs passed in `Saved/Automation/PracticeBossVictory` and `Saved/Automation/PracticeBossReload`. They used separate standalone Campaign Setup processes and the same isolated profile GUID. The fight case checks actual Void spell damage and enemy attack behavior. The reload case confirms the saved victory prevents a new spawn.
- The rendered `WarlockStory.TutorialTrial.Withered` and `WarlockStory.TutorialTrial.Crimson` regressions passed on the updated map in `Saved/Automation/PracticeBossTrialWithered` and `Saved/Automation/PracticeBossTrialCrimson`. The Void lesson also passed within the Victory case.
- Ran `Scripts/TestListenServer.ps1 -CombatFixture -Headless -Port 17874`. Both the Movement Gym listen host and client combat checks passed in `Saved/Automation/ListenSmoke-20261226-215113-5238`. The new staging encounter itself is standalone. The mesh is static and visual feel remains for manual playtesting.

## Phase 3 — standalone dungeon escape rehearsal

- Added a walkable practice passage after the saved beast fight. Separate stone walls provide collision. Three authority-side thresholds require the living staging pawn to traverse the route in order. Crossing the final portal saves a practice checkpoint using the existing campaign store. Village routing and the campaign co-op unlock remain pending.
- The Blender subagent authored the ruined portal, reopened its editable source, and verified the optimized FBX and aperture. The Unreal Python commandlet imported the portal and saved Campaign Setup with `Scripts/CreatePracticeEscape.py`. It reported zero errors and one crowd-manager warning while refreshing generated navigation. The Win64 Development Editor build passed with `Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity`.
- Ran `WarlockStory.PracticeBeast.Victory`, `WarlockStory.PracticeEscape.Traverse` and `WarlockStory.PracticeEscape.Reload` in separate rendered standalone processes with one isolated profile GUID. All three passed. The traversal covered the prerequisite and out-of-order rejection, capsule clearance, saving and a fresh-process reload. Reports are under `Saved/Automation/EscapePracticeBeastVictory`, `EscapePracticeEscapeTraverse`, and `EscapePracticeEscapeReload`.
- Launched one headless Campaign Setup listen host on loopback port 17876 and one client. The client recorded the expected pre-co-op denial. See `Saved/Logs/PracticeEscapeStagingHost.log` and `Saved/Logs/PracticeEscapeStagingClient.log`. The new practice flag is separate from future campaign admission.
- The rendered Withered tutorial regression passed on the final staging map in `Saved/Automation/EscapeWitheredRegression`. Ran `Scripts/TestListenServer.ps1 -Headless -Port 17877`. All six Movement Gym checks passed with one host and one client in `Saved/Automation/ListenSmoke-20261226-220424-3393`.

## Religions and Factions v1.0 integration

- Found the package in `C:/WarlockStory_Handover/religions_and_factions`. Read the seven specifications and the three supporting documents, copied the files into `religions_and_factions`, and verified all ten SHA-256 hashes against their originals. Updated AGENTS.md, the GDD and requirements register, the world cross-reference, architecture, roadmaps, decisions, and planned testing.
- Existing spell hits and undead attacks pass the caster or summoner controller to damage handling. Current campaign records and Player State have no reputation scopes, knowledge records, witness evaluation, or faction-dependent responses. The implementation proposal reuses authoritative attribution and the versioned save store while leaving numerical policy and propagation scheduling open.
- The package confirms the seven-profession and 21-route scope but does not contain the approved routing table. Commercial benefits follow the existing merchant equipment restrictions. The denomination identities correspond to the three approved entities, and rule 17 reserves permanent reputation consequences for major story decisions. The package's architecture suggestions and acceptance tests remain proposals. No runtime reputation changes or tests were added by the integration.

## Phase 5 — local co-op admission fixture

- Added `L_CoopAdmissionFixture` with synthetic server-owned profile data, standalone entry, and sequential listen admission checks. The fixture requires valid escape progress of both participants and matching chapter IDs for remote entry. Existing permanent entity binding and owner-only story gates carry accepted state. The development map is independent of campaign slots and village routing.
- The Blender subagent authored and round-tripped the original waystation beacon. Ran `Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity`, then the Unreal Python commandlet with `Scripts/CreateCoopAdmissionFixture.py`. The Win64 build passed, and Unreal imported the mesh and saved the map and fixture records with zero errors or warnings.
- The first listen run successfully rejected all four negative cases and admitted the compatible client. The client automation timed out because it expected to receive the host's escape flag. The corrected assertion checks the client's own flag and verifies the host's flag remains private on the client. The rebuild passed.
- The final rendered `WarlockStory.CoopAdmission.StandaloneEarly` and `.StandaloneReady` passed with `?HostProfile=EarlyPeer` and `?HostProfile=ReadyHost` respectively. Reports are in `Saved/Automation/CoopAdmissionFinalStandaloneEarly` and `CoopAdmissionFinalStandaloneReady`. `Scripts/TestCoopAdmission.ps1 -Port 17878` passed with one client at a time. It observed four network denials and one compatible join. Both the listen host and admitted peer automation reports passed under `Saved/Automation/CoopAdmissionNetwork-20261226-221603-5811`.
- The Blender subagent also generated a reusable 1024-square dressed-stone texture set with base color, roughness and DirectX normals. Blender reopened the packed editable scene and verified the tile boundaries without warnings. The source, generator and maps are under `Assets/GothicStoneTextures`, with import settings in the asset register. The texture set has not been applied to existing Unreal assets.

## Black Dawn and Ancient Mythology v1.0 integration

- Read the framework, implementation suggestions, protected decisions, and README under `C:/WarlockStory_Handover/black_dawn_mythology`. Copied the four documents into the local project and verified their SHA-256 hashes. Updated AGENTS.md, the GDD and requirements register, world continuity, religion cross-reference, chapter outline, roadmap, and test expectations.
- Replaced the previous approximate date in the GDD, confirmed requirements, and the geography framework. The earlier range appears only in the newly supplied source's supersession note. Recorded the single night in Everlight 15 years before the campaign, brief black sunrise, restoration of normal sunlight, and first Accursed as established facts. Kept testimony and religious belief distinct and reserved the definitive explanation for mandatory quests with optional historical detail.
- No unresolved narrative was implemented. The cause, responsible individuals, entity involvement, nature of the sun, missing inhabitants, protagonist curse origin, and antagonist still require main story design. The package contains no new background route mapping. Data-driven lore classifications remain a proposal.

## Phase 4 — single-player focus and illustrated Black Dawn opening

- Updated AGENTS.md, the GDD, both roadmaps and first-playable acceptance to put the standalone campaign first. The separate co-op admission fixture remains available for targeted regression. New production co-op work and village routing remain deferred.
- Added the native standalone opening with ordered captions and a direct skip into Campaign Setup. It does not create or change a campaign slot. Retained the existing character creation, save and staging paths.
- Ran `Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity`. The native Win64 Development Editor build succeeded.
- The Blender subagent rendered three original 1280 × 720 Everlight stills from one editable scene and reopened the source to verify the timeline. The Blender CLI finished with status 0 and two forward-deprecation warnings. The Unreal Python commandlet with `Scripts/CreateBlackDawnOpening.py` imported all three stills and saved the map with zero errors and warnings. Set the game default map to the opening while keeping the Movement Gym as the editor startup map.
- The existing rendered standalone Campaign Create and Load regression passed using one isolated campaign GUID across separate processes. Reports are in `Saved/Automation/BlackDawnCampaignCreate` and `Saved/Automation/BlackDawnCampaignLoad`.
- The final UI contrast pass compiled. Captured and inspected the 1280 × 720 in-game opening in `Saved/Artifacts/BlackDawnOpeningInGame.png`. Ran `WarlockStory.Opening.Story` and `WarlockStory.Opening.Skip` in separate rendered standalone launches with no explicit map. Both reached Campaign Setup. The story case verified all three illustrations and captions. Reports are in `Saved/Automation/BlackDawnOpeningFinalStory` and `Saved/Automation/BlackDawnOpeningFinalSkip`.

## Mandatory art direction and isolated visual benchmark

- Recorded the gothic semi-realism standard in `Docs/ArtDirection.md` and classified art families in `Docs/VisualQualityAudit.md`. Existing fixtures remain usable. The debug meshes, body proxies and storyboard retain their prototype status. Production rollout requires approval of the standalone benchmark.
- The Blender subagent modelled and verified one human-scale oak and wrought-iron door. Reused the original dressed-stone texture set, existing ogive and lantern meshes, and the usual first-person player. Used isolated materials, lighting and three Niagara presentation studies. Existing campaign and arena material assignments remain in their original packages.
- The native Win64 Development Editor build passed using `Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity`. The untouched Arcane courtyard capture passed the standalone 1920 × 1080 test. The first authoring pass attempted manual shader compilation without a renderer and stopped. A render-enabled authoring pass stalled in manual material compilation. The final commandlet path saves the graphs, uses the native volumetric fog setter, and lets standalone load compile rendering shaders.
- Ran `Scripts/CreateVisualBenchmark.py` through the Unreal Python commandlet and used `-WarlockBenchmarkLayoutOnly` for review iterations. The final authoring run reported zero errors and warnings. `WarlockStory.VisualBenchmark.FirstPerson` passed on both the Arcane courtyard and the final visual benchmark in rendered standalone. The five-second 1080p benchmark sample recorded 9.90 ms mean and 10.11 ms p95. Inspected both screenshots and based the last lighting pass on clipped highlights and unintended blue spill visible in the first passes. The final shot, baseline, and remaining visual issues are linked from the [audit](VisualQualityAudit.md).
- The existing rendered `WarlockStory.BurstFixture.Standalone` gameplay regression also passed on Movement Gym. Report: `Saved/Automation/VisualBenchmarkBurstRegression`. Production visual rollout awaits owner approval.

## Phase 4 — isolated standalone dungeon blockout

- Authored `L_DungeonBlockout` as a development copy of Campaign Setup with provisional collision rooms, doors gated by the lesson and beast victory, a south combat chamber, and a north escape approach. Reused the existing entity starter kits, boss definition, and saved practice checkpoints. `Scripts/LaunchDungeonBlockout.ps1` selects a separate GUID profile by default. Normal campaign startup, staging, and village routing were left in their existing workflows.
- Ran `Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity`. The first build found a test assertion qualifier error. The corrected native build passed. Ran the Unreal Python commandlet with `Scripts/CreateDungeonBlockout.py`. Unreal saved the blockout with zero errors and one generated-navigation crowd-manager warning.
- The first door, Withered and Crimson tests passed. The first beast run timed out because the south divider blocked the initial combat sight line. The dependent escape case rejected the save without a victory. Widened the south arcade. The beast then attacked the player, but the test's original staging position still had an obstructed casting angle. Added an authored clear approach inside the room and ran the sequence with a fresh profile.
- The final Win64 build and dungeon map authoring passed. Six rendered standalone cases passed on the final map under `Saved/Automation/DungeonBlockoutReview*`. The beast run verified Void and actual combat, then two fresh processes verified escape and reload using the same isolated GUID. Separate processes verified door collision and the Withered and Crimson starter lessons.
- The Blender subagent produced verified standalone intact and chipped stair candidates, a pointed doorway and a separate chipped jamb course. The matching wall-end and return module follows in the queue. These visual candidates remain outside the gameplay map pending approval.

## Phase 4 — single-player chapter rehearsal handoff

- Added the opt-in `-FromOpening` mode to `Scripts/LaunchDungeonBlockout.ps1`. Players can complete the opening, use the existing character menu, and choose the dungeon rehearsal in one isolated profile session. The controller saves the active slot, travels to the development map and reloads that slot. The normal Campaign Setup menu and village routing retain their existing behaviour.
- The first Win64 build passed. The first automated handoff entered the dungeon map but hit an assertion by granting the starter kit before the pawn's spell component completed startup. Deferred final staging setup until the next tick after the saved identity loads. The same save schema and granting API are retained.
- The corrected Win64 Development Editor build and rendered `WarlockStory.Opening.ChapterRehearsal` passed. The test started from the default opening, used the creation menu and dungeon action in slot two, and verified the saved name, Withered binding, practice flag, and starter spell after actual travel. The ordinary standalone opening skip and separate campaign creation and reload regressions passed. Launching the dungeon with an empty resume slot also fell back to working character creation. Reports are in `Saved/Automation/ChapterRehearsalFinal`, `ChapterRehearsalRegularOpening`, `ChapterRehearsalCampaignCreate`, `ChapterRehearsalCampaignLoad`, and `ChapterRehearsalEmptySlot`.
- Documented the verified ashlar wall return, splayed limestone embrasure and original wrought-iron candle sconce in the asset registry. The Blender subagent continued with a candidate set of fallen ashlar fragments. Production art remains approval-gated.

## Phase 4 — physical entity lesson mechanisms

- The dungeon lesson door now checks the existing starter lesson proof and its physical consequence. Void must clear the tagged stone with Gravity and let go. Withered must bring a living owned servant into range. Crimson uses the effective Blood Siphon lesson to form a provisional blood span. Both other bindings open the placeholder stone span. The player crosses a collidable bridge before reaching the existing far-side save marker.
- Reused the campaign practice flags, spell definitions and save format. Previous completed tutorial saves can reopen the route without repeating the lesson. The renamed HUD prompts are scoped to the dungeon blockout. The original Campaign Setup map and production art assignments stay in their existing packages.
- Ran `Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity` successfully, then ran the Unreal Python commandlet with `Scripts/CreateDungeonBlockout.py`. It saved the revised map with zero errors and one generated-navigation warning. Rendered `WarlockStory.DungeonLessons.Void`, `.Withered`, `.Crimson` and `WarlockStory.DungeonBlockout.Doors` passed on separate standalone profiles. The tests use the real starter actions, trace the bridge support, sweep across the trench and verify the far-side saved checkpoint.
- The existing rendered `WarlockStory.PracticeBeast.Victory` regression passed on the revised dungeon. Reports are under `Saved/Automation/DungeonMechanism*`.
- The Blender subagent verified threshold and wall-drain source assets and began a matching grate candidate. The studio candidates remain outside Unreal pending art approval.

## Phase 4 — first-dungeon entrance retry

- The owner specified that defeat in the first dungeon returns the player to its entrance. Health depletion now triggers a brief retry state and opens the same dungeon using the existing save slot. The restored pawn always starts at the entrance. Saved rehearsal progress survives, and transient enemy, spell and resource state starts fresh. Production death penalties and co-op remain outside this change.
- The first Win64 build identified local names that shadowed the inherited controller member. Renamed those locals and reran `Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity`. The corrected native build passed.
- In rendered standalone, `WarlockStory.DungeonCheckpoint.BeastDefeat` passed. The existing enemy depleted health, then the isolated slot reloaded with the character at the entrance. The test confirmed full health and mana, the previously saved lesson, absence of unsaved progress, and successful reactivation of the beast encounter. Report: `Saved/Automation/DungeonEntranceRetry`.
- The existing rendered standalone `WarlockStory.PracticeBeast.Victory` regression passed on the same dungeon. Report: `Saved/Automation/DungeonEntranceRetryVictoryRegression`.
- The Blender subagent completed and verified the isolated limestone rest niche and forged iron wall-ring candidates. Both asset studies remain outside the gameplay map pending the visual review.

## First-playable presentation and dungeon exit

- Replaced the slideshow with three real-time camera shots on the reused Everlight set. The local controller advances the 21-second sequence, moves the camera and changes the lighting and eclipse visibility. It hands off to Campaign Setup automatically, with a skip action and Escape shortcut. The approved dates, sequence of events and reserved story information define the captions.
- Reworked Campaign Setup into character, preview and entity panels. The character render uses the current prototype body and a dedicated local scene capture. The three Blender portraits are referenced on the existing entity data assets. The four original Blender button images supply primary and secondary normal/hover styles. Buttons retain native Slate focus, label text and callbacks. Starter spell assignment calls the same authority validation as the existing HUD. Slot choices remain session-local.
- Added signs in Campaign Setup and the Arcane Testing Grounds. Reused the resource-station class to give the ritual altar a working refill. The standalone altar check verified its first-person interaction target and full health/mana restoration.
- Extended the isolated dungeon escape with a surface gate, stairs and exterior development landing. It uses the existing saved escape prerequisite. The standalone beast, traversal and reload regressions passed. The reload test used normal movement to reach the top. Village routing remains pending.
- Ran `Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity` including the presentation and Stage 6 work. Authoring used the Unreal Python commandlet with `Scripts/CreateBlackDawnOpening.py`, `CreateDungeonBlockout.py`, `ImportCampaignEntityPreviews.py`, `ImportCampaignSetupButtons.py` and `ImprovePracticeInteractions.py`. The first visual checks exposed incorrect exposure and an early-load grant indexing an uninitialised spell slot array. The camera now uses explicit manual exposure. The menu grant waits for an initialized spellcasting component and the existing automatic dungeon resume retains its deferred setup.
- Updated the authored maps `L_BlackDawnOpening`, `L_CampaignSetup`, `L_DungeonBlockout` and `L_ArcaneTestingGrounds`. Original portrait textures are under `/Game/WarlockStory/Entities/Previews`. Button textures and the preview studio material are under `/Game/WarlockStory/UI/CampaignSetup`.
- The final native build passed. Rendered standalone opening story, skip and setup-to-dungeon checks passed. The setup test checked the four button textures, the entity portrait, the character render target, valid slot assignment, and retained save progress after travel. The beast defeat regression still returned the saved character to the dungeon entrance. Reports are under `Saved/Automation/BlackDawn*Studio` and `Saved/Automation/DungeonEntranceDefeatArt`. The 1080p setup screenshot is `Saved/Artifacts/CampaignSetupPreview.png`.

## Phase 2 Stage 6 — magic audit and first projectile slice

- Read the 13 design references and verified all copied Markdown files against the supplied handover hashes. Integrated the 13 schools, 42 Accursed spells, 21 conventional spells, nine ultimates, three passives and exactly six fusion recipes into the [audit and roadmap](MagicSystem.md). Retained the open balancing and narrative decisions.
- Authored six approved introductory catalogue records with stable IDs and checked their casting, resource and acquisition metadata in standalone. Implemented the first authority-owned travelling cast path for Void Bolt and Blood Lance as arena-only assets. The first-person test meshes are original Blender studies, with collision handled by a separate spell sweep.
- Unreal Python authoring and import used `CreateIntroSpellCatalogue.py`, `CreateIntroProjectileFixture.py` and `ImportStage6ProjectileStudies.py`. Standalone checks passed for both projectiles. A local one-host, one-client check passed for the client-fired Void Bolt on both peers. The Stage 6 audit links reports and records the precise scope.
- Captured each projectile in flight in rendered standalone at 1920 × 1080. The quiet courtyard sampled 515 frames at 9.70 ms mean and 10.01 ms p95. The isolated gothic study sampled 468 frames at 10.68 ms mean and 10.46 ms p95. The short DX12 samples ran at 100% screen percentage with VSync and the frame cap disabled on the Ryzen 7 5700X and RTX 5060. Full spell load and four-player benchmarking remain pending. [Screenshots and reports](MagicSystem.md)
- Later introductory casts, corruption-specific effects and Blood HP costs, individual discovery saves, NPC cooldown-only casting and all fusion runtime rules remain pending. The regular campaign still uses its existing rehearsal kit.

## 2026-12-27 · Campaign spell and gothic presentation review

Found that the rehearsal still granted four-slot fixtures despite the approved introductory catalogue. Changed the campaign save, controller, menu, HUD, input, casting, effects, summon and associated automation. Authored six campaign definitions, updated the three entity grants and revised the objectives. Replaced the sphere mannequin with a Blender portrait and panel texture. Reworked the opening set and crypt. A first Unreal capture exposed checkerboard fixtures, excess light and an opaque slab gate. Replaced the visible proxies with the straw target, station plinths and a grille while keeping gameplay queries.

Local commands from E:/Codex, using F:/EpicGames/UE_5.9/Engine binaries and unique isolated test profiles.

- Blender 5.3 background with -t 8 -P portrait.py from Assets/AccursedPortrait. Source and render saved despite thumbnail and optional HIP warnings.
- Build/BatchFiles/Build.bat WarlockStoryEditor Win64 Development -Project=E:/Codex/WarlockStory.uproject -NoHotReload -DisableAdaptiveUnity. Fixed two C4458 local name conflicts. Build succeeded with non-preferred compiler notice.
- UnrealEditor-Cmd.exe WarlockStory.uproject -run=pythonscript -script=<absolute script path> -NullRHI -Unattended -NoSound -NoSplash -DDC=NoShared for ImportCampaignArt.py, CreateIntroCampaignSpells.py, CreateDungeonBlockout.py and CreateBlackDawnOpening.py. Fixed a skylight lookup and an unsupported rotator helper. Final dungeon save succeeded with navigation warning and recovered map file retries.
- UnrealEditor-Cmd.exe WarlockStory.uproject [map] -game -WarlockCampaignTestRun=<GUID> -ExecCmds="DisableAllScreenMessages,Automation RunTests WarlockStory.<case>" -TestExit="Automation Test Queue Empty" -Unattended -NoSound -NoSplash -DDC=NoShared. NullRHI passed Staging.Void, Withered and Crimson on Campaign Setup, DungeonLessons.Void, Withered and Crimson, PracticeBeast.Victory and DungeonCheckpoint.BeastDefeat on the dungeon. Beast tests preceded the last cosmetic pass. Rendered Opening.ChapterRehearsal passed with -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -WarlockChapterRehearsal -WarlockPresentationShots. See Saved/Automation/Gothic* and Saved/Artifacts. No co-op regression or sustained gameplay profile this pass.

All three DungeonLessons and the rendered ChapterRehearsal passed again after the grille and station pass. Opening.Story passed twice, including after moving the eclipse clear of the arch and the near wall clear of the daylight camera. Reviewed the 1920 × 1080 PNGs. Across 10 distinct cases and 5 reruns, 15 report files show 15 successes and zero failures. The final opening log reports 48.20 FPS during its five-second automation readiness check. This is a startup observation only. No representative combat measurement or 60 FPS sign-off.

## 2026-12-27 · Local preview and Everlight title

Built the live title screen, ember and fog layers, brazier lights, music, new prologue captions, character menu changes, HUD legibility, spell cosmetics and hooded dungeon servant. Added Play WarlockStory.cmd, Demo Guide.html and Docs/Demo.md. Verified the launcher targets and nine guide captures exist. The .cmd itself was not used by automation. Tests use independent fresh profiles. Existing campaign saves were not opened.

- Blender 5.3 background runs with -b -t 8 -P crest.py, servant.py and brazier.py in the respective source folders. Blender round trips checked mesh counts and scale. Ran Blender's bundled python.exe Assets/TitleAtmosphere/generate.py. Verified 40 seconds of stereo PCM at 32 kHz. No new software or paid services.
- Ran UnrealEditor-Cmd.exe WarlockStory.uproject -run=pythonscript -script=<absolute path> -NullRHI -Unattended for ImportCampaignArt.py, ImportGraveServant.py and ImportTitleAtmosphere.py. Removed an unsupported explicit material compile under NullRHI. Saved the graphs, imported eight surfaces and rendered the model in the dungeon. Title assets imported with zero errors or warnings.
- Ran Build.bat WarlockStoryEditor Win64 Development -Project=E:/Codex/WarlockStory.uproject -NoHotReload -DisableAdaptiveUnity. Final build succeeded. See Saved/Logs/GothicIntroBuild.log. The existing compiler preference notice remains.
- The [test procedure](Testing.md) produced 21 successful standalone results including reruns under Saved/Automation/Dawn*. The title, full opening, character transfer and arena travel passed with audio enabled on the final build. Verified screenshots at 1920 × 1080 and reviewed all six spell examples. Earlier headless checks passed all three dungeon mechanisms, beast victory, defeat recovery, escape traversal and reload. Host/client checks are separate.
- Short rendered spell showcases on the development PC at 1920 × 1080, D3D12, offscreen, default scalability, no audio, including screenshot hitches. Withered King 556 samples, 10.08 ms mean and 9.84 ms p95. Unbound Void 533 samples, 9.32 ms mean and 8.76 ms p95. Crimson Sovereign 363 samples, 9.36 ms mean and 8.32 ms p95. These are wall times between automation updates on the build immediately before the title-only atmosphere changes. Sustained 60 FPS under representative combat remains unverified.

### Arena regression and repair

TestListenServer.ps1 -SummonFixture timed out at client step 3 in both headless and rendered runs. Added verbose summon logs to this fixture. The host could not project the intended courtyard spawn onto navigation. Backed up the local map under Saved, ran the RefreshArenaNavigation.py commandlet and removed only the generated default Recast cache. Authored bounds remained in place. ImprovePracticeInteractions.py now applies the same guard before saving. The commandlet completed with one navigation warning. WarlockStory.SummonFixture.Standalone passed on the repaired map with NullRHI. TestListenServer.ps1 -SummonFixture then passed both rendered host and client checks. Evidence is in Saved/Automation/ListenSmoke-20261227-010320-1956 and DawnSummonFixtureStandaloneNav. Including this regression, 22 standalone runs passed. The pre-escape campaign remains solo. No manual user audio or controller assessment was claimed.

## 2026-12-27 · Eldermere: The Accursed and sound options

Renamed the visible title and launcher, retaining the internal WarlockStory project, prior shortcut and profile. Added a title Options button, F10 during gameplay, local master, music and effects controls, effect preview, defaults and six introductory cues. The default theme gain is 0.084 compared with 0.8 previously. Windows volume was left alone.

Generated cues with Blender Python and Assets/TitleAtmosphere/generate_spell_cues.py. Ran ImportSpellAudio.py with UnrealEditor-Cmd -run=pythonscript -NullRHI, six assets saved with zero errors or warnings. Build.bat WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity succeeded. The initial panel test failed after reopening 30% as a slightly different float. Changed the percentage conversion and checked a custom 23% setting to displayed precision. Rendered 1080p runs with audio enabled and -WarlockAudioTest passed Opening.Title, Opening.SoundOptions and Demo.Spells for WitheredKing. The final checks covered independent mute, reopening, preview invocation, F10 pause and Back resume. Reports under Saved/Automation/DawnOpeningSoundOptionsAudioFinal and DawnSpellsWitheredKingAudioFinal. The comfortable listening level still needs owner judgement.

## Playtest pass · 2026-12-27

Rebuilt the three opening camera moves and Everlight vista, revised character creation and added an Escape pause page with nested sound options. Character creation keeps the existing entity selection and save path. The three cards select a preview, and Create and bind still performs the permanent choice. The dungeon uses bounds-based altar and pedestal clearance, a hidden reverse-facing trial sign and eight wall-aligned candle assemblies. Replaced the practice beast display mesh only.

Local commands included Blender 5.3.1 -b -P Scripts/GenerateEverlight.py and Assets/BeastRevision/beast.py, UnrealEditor-Cmd -run=pythonscript -NullRHI with CreateBlackDawnOpening.py, RefreshLessonWall.py and RefreshCampaignPresentation.py, and Build.bat for WarlockStory and WarlockStoryEditor Win64 Development -NoHotReload -DisableAdaptiveUnity. Initial editor rebuild blocked by the running demo. Left that window alone. Corrected UMG overflow and button slot API calls, a shadowed variable, Python mesh material slot access and staging light access. Both build targets subsequently passed. Level authoring reported no errors or warnings and measured 8 cm clearance on both props. The first sound test omitted -WarlockAudioTest and failed. The isolated audio-enabled rerun passed.

Standalone 1920 × 1080 reports in Saved/Automation with suffix CinemaFinal cover Opening.Title, Opening.Story, Opening.ChapterRehearsal, Opening.SoundOptions and PracticeBeast.Victory. All passed. The first review caught portrait overflow and an exposed floor boundary during the crane shot. Corrected thumb sizing and extended the precinct. These runs are functional checks, not performance measurements. No multiplayer run or packaged build. Village routing unchanged.
Final review added continuous ground under the vista and captured the beast before the first volley. WarlockStoryEditor rebuilt successfully. Opening.Story, Opening.Title and PracticeBeast.Victory passed again under the Review suffix. Scripts/EncodeBlackDawn.py exported Saved/Artifacts/BlackDawn.mp4. Blender reopened the silent H.264 review at 1920 x 1080, 504 frames at 24 fps. The beast still loses body detail in shadow. No close-up recheck of every sconce.

## Void art study · 2026-12-27

Updated L_VisualBenchmark only, added Preview Void Study.cmd and recorded candidate direction in ArtDirection.md. Ran UnrealEditor-Cmd -run=pythonscript -script=E:/Codex/Scripts/AuthorVoidStudy.py -NullRHI and a separate rendered -game -RenderOffscreen -ResX=1920 -ResY=1080 automation pass. Fixed a reserved HLSL identifier producing a fallback shader despite a green first test, point light colour order, exposure, side projection and actor bounds unpacking. Final authoring returned zero errors and warnings. Rendered SM6 log showed no failed material compilation. VisualBenchmark.FirstPerson passed with 11.59 ms mean and 11.61 ms p95 frame spacing. See VisualQualityAudit.md for scope. No C++ changes or campaign rollout.

## Approved Void benchmark and school studies · 2026-12-27

Recorded owner sign-off on Void style. Two art tasks delivered animated profiles for the remaining Accursed and conventional schools. Integrated six starter presentations, six contact layers and a standalone left/right comparison mode across 13 schools. Preserved the grant paths, spell rules and original benchmark. Revised the first version after reviewing overly bright ribs, a uniform plant silhouette, excessive light on several conventional studies, a dominant Soul trail and a violet light tint shared by every sample. Added profile preloading, school-specific study lighting and stronger runtime assertions.

See the school review workflow in Testing.md for exact build, authoring, test and gallery commands. WarlockStoryEditor Win64 Development compiled. The final effect commandlet saved 19 material/system pairs with zero errors and warnings. The five final standalone automation cases passed. The gallery validated 27 PNGs at 1920 × 1080. SchoolFirstPersonReview recorded 375 intervals at mean 13.33 ms and p95 13.83 ms in the original benchmark. The three Demo.Spells runs, including captures, measured means of 12.76 ms for UnboundVoid, 14.06 for CrimsonSovereign and 12.36 for WitheredKing. These are short frame-spacing samples. No packaged, sustained combat or network performance claim. No RPC or simulation changes. Multiplayer was not run during this standalone visual pass. Conventional NPC implementation and dedicated corruption variants remain separate milestones.

## Highland walk · 2026-12-27

Created a standalone highland traversal test alongside the campaign and school review. Integrated original Blender oak and rock studies with a generated basin, distant ridges, grass, six materials and existing modular ruins. Added a launcher and WarlockStory.Terrain.HighlandWalk. See Testing.md for the commands. Win64 Development editor build succeeded. Final map authoring reported zero errors and warnings.

The first 34 m check exposed branches in the entrance and excessive motion blur. Revised spacing, post processing, rock dressing and the skyline. The full standalone traversal passed, with 225 of 225 surface checks and maximum height deviation 5.37 cm. Seven first-person images are under Saved/Artifacts/Highland*.png. The capture run measured 5,475 intervals with p50 10.39 ms, p95 11.85 ms, p99 12.68 ms and peak 611.17 ms. The last image faces the rising basin edge. The far end needs a better turnaround view.

The second standalone traversal passed without capture. HighlandProfile.log records 225/225 and the same 5.37 cm deviation. At 1920 × 1080 offscreen, 100% screen percentage, VSync off and audio off, 5,635 intervals measured p50 10.39 ms, p95 11.88 ms, p99 12.76 ms and peak 28.85 ms. The severe hitch did not recur. These are automation frame intervals on a static patch. No network, streaming, packaged or full-region test was run.

## Highland strip experiment

Clarified background routing in FirstPlayableChapter.md and left it deferred. Generated four matching strips in Blender and imported four meshes and four test maps. Unreal authoring reported zero errors and warnings. The first editor build failed on inferred mesh pointer type C3535/C2440. The explicit UStaticMesh pointer compiled. The first standalone test failed at X 70.866 m while grounded because the elevated visibility trace returned StaticMeshActor_122 instead of the terrain. Moved the probe origin to capsule centre height, retaining the per-update expected cell tag and grounded checks. Rebuilt successfully. See Testing.md for commands.

StreamedPass passed in standalone at 1920 × 1080 offscreen, 100% screen percentage, VSync and audio off. Six crossings and both end-release checks passed. Across 7,115 intervals p50 was 10.68 ms, p95 12.30 ms, p99 13.40 ms, worst 46.31 ms. Largest process working set among the six crossings was 2,967.2 MiB. No GPU memory, packaged or multiplayer measurements.

## Outdoor streaming and magic art · 2026-12-27

Converted a separate L_HighlandWalk_WP through WorldPartitionConvertCommandlet, retained the control, and added the partitioned launcher. Conversion and the six contact-pair rebuild each finished with zero errors and warnings. Editor build passed. The 24-frame fixed-step Schools test passed and BuildContactGallery indexed all frames. Reviewed a sample from each school. See Testing.md for commands.

StreamedPass passed twice without capture and once with seven first-person images. West/east outer grove counts progressed through 28/0, 28/18, 0/18 and back. Collision against the continuous basin held along the route. The seven views show a continuous path and intact arch silhouettes. Stills cannot rule out objects popping into view. No HLOD build was attempted.

- HighlandWP.log at 1080p, 100% screen percentage and VSync off recorded 5,449 intervals with p50 11.10, p95 47.65, p99 60.07 and max 117.98 ms at X 54.63 m on return. 404 intervals exceeded 16.67 ms. Highest sampled crossing working set 2,938.3 MiB. GPU-wide memory sampled with nvidia-smi every five seconds rose from roughly 4,100 to 5,755 MiB during this run. A separate photo run yielded a valid Unreal dedicated GPU memory counter of 2,144 MiB alongside a counter warning. These are different scopes.
- HighlandRepeat.log with the same arguments and output label HighlandRepeat recorded 6,570 intervals with p50 11.47, p95 14.22, p99 16.71 and max 87.78 ms at X -33.45 m on return. 67 intervals exceeded 16.67 ms. Highest sampled crossing working set 2,933.5 MiB. The next build overlapped the tail of this run. These results do not establish a stable 60 FPS or attribute the spikes to streaming. Repeat under isolated load with a CPU/GPU trace before choosing a grid.

## Walk and Cast · 2026-12-27

Added HighlandMagicComponent, opt-in input bindings, school HUD, Walk and Cast.cmd and HighlandMagicTest. Preserved movement and normal spell bindings outside the standalone study. Initial automation build failed on C3535/C2440 for the pawn. Changed the test to use an explicit APawn pointer. Win64 Development editor rebuild and WarlockStory.Terrain.MagicWalk passed. Hold, release, all 13 sample selections, first six impact transitions and wrapping were exercised through component calls. The held Void image shows the effect. The Blood screenshot caught the very first impact frame with only a tiny mark, so it does not verify peak contact readability. Review timing during play. Physical mouse and keyboard bindings, multiplayer and campaign regressions were not exercised in that test. See Testing.md and Demo.md for commands and launch instructions.

## Tarn and spell feedback · 2026-12-27

Built an extended route in Blender, converted a separate map, added the lake launcher and integrated original slate textures. Added axial flight effects, removed the horizontal offset and duplicate opaque visual in the standalone campaign, and replaced the outdoor ribcage projectile with a ground-based servant. The first build and MagicWalk check ran under Saved/FieldReview to preserve the owner's session. The main project was rebuilt after WalkAndCast.log recorded exit. See Testing.md for commands.

The main editor build, MagicWalk and all three Demo.Spells cases passed. Reviewed the centred flight screenshot and servant. The first TarnWalk run passed 209 road checks with maximum height error 5.34 cm in 35.77 seconds, including captures. The first angle partly obscured the lake. Added another viewpoint and moved the lake capture to the lower bank. No multiplayer or representative performance run for this pass. Texture, flight, terrain and map authoring finished without commandlet errors.
Final four-view editor build and TarnWalk passed. All 209 samples passed in a 35.56 s traversal with 5.34 cm maximum height deviation. TarnSlate shows improved surface cracks and strata. TarnLake shows the island but distant cliff transitions need attention.

## Explore the Tarn playtest follow-up

Launched Explore the Tarn.cmd and verified L_TarnWalk_WP loaded at 13:43:08. The original session logged its own exit at 13:46:39. Kept the review project separate while the owner played. See Testing.md for the exact commands.

Generated five original rock meshes and converted L_TarnCliffs_WP, then added world-space moving ripples. The separate copy and main project both built successfully. The main test completed the 209 ground checks in 38.63 seconds including captures, with 5.34 cm maximum deviation. In fixed-camera images taken 1.5 seconds apart, the sampled water patch had 2,783 of 13,000 pixels change by more than three RGB levels on average, versus nine pixels on a cliff patch. This is a visual change check, not a water simulation or frame-rate test.

The outdoor tests verified an articulated skeleton, foot displacement, dismissal, two new spell actions, target reset, delayed pulse damage and directional repulsion. The first main run measured 256.37 and 111.43 cm of forward stone travel. The rear check measured -2.88 and 1.47 cm. All three standalone campaign starter cases passed after the Shadow and Soul presentation changes. The initial Soul image was obstructed by the newly summoned servant. Moved the test camera for an unobstructed follow-up and connected the articulated mesh to the existing standalone dungeon summon. No listen-server or packaged run. The additional spells remain test-only.

Final main build succeeded. The revised Withered King case passed including eight parts and ticking on the dungeon minion. The early dungeon screenshot catches the seal before emergence. Use WalkerClose and WalkerStride for visual review. MagicWalk and SpellStudies passed again. The 60-step outdoor flight captures sometimes missed initial Niagara visibility. The 120-step MagicWalk rerun passed and confirmed both Shadow and Soul centred on the reticle. Check real-time startup visibility on lower frame rates. Neither fixed-step test is a performance benchmark.


## Tarn Adventure playtest, 2026-12-27

Built a separate non-canon L_TarnTrail_WP from the cliff study. Integrated Blender sanctuary and fir, masked needle materials, patrols, six introductory spell studies, melee servant animation, local book unlock, Bone Spear, HUD and launcher. UE authoring and WP conversion passed. Corrected integer formatting in the HUD, removed duplicate payment after adopting the existing Raise the Dead asset and repeated foliage saving after the game released its file lock. Initial Gravity test failed on a motionless unpossessed test character. Explicit falling movement fixed it. The route timed out after one strike and the second attempt ended in death. Fixed summon placement and measured melee from the grounded rig. TrailBuild5 succeeded. See Testing for commands and reports. No pushes or campaign routing changes.

## 2026-12-27 Trail ground and skeleton

GroundTarn updated 11 Bedrock, 9 Outcrop, 7 Shale and 11 Oak transforms in each of L_TarnTrail and L_TarnTrail_WP. Reload found zero mismatches for the affected terrain extension in the set of 644 inherited placements in each map. The test compares pivot heights and original burial offsets, not all rock edges. Imported nine original skeleton parts and five hand parts. Linked the new rig, hands, Void Pulse and Force Repulsion locally. TarnBonesBuild passed, TarnAreaCasting passed without rendering and rendered 1080p TarnAdventure passed in 41.87 s, including three servant strikes and a check for the Ossuary mesh. Saved/Artifacts/TarnSkeleton.png shows the new model. No co-op checks for this standalone fixture. The separate older maps and beast motion integration remain pending.


## Tarn beast playtest, 2026-12-27

Replaced the three static trail beasts with the rigged version of the original character. Integrated idle, pursuit, committed melee and collapse with four UV-based materials. BeastBuild succeeded. BeastRun passed in 44.17 s but rendered grey. Explicitly writing the material array by index and enabling skeletal usage persisted all four references. BeastFinal passed in 44.23 s at 1920 x 1080 offscreen, with sound off. The first-person screenshots show the corrected surfaces. No campaign or co-op content changes.


## Tarn hand and enemy playtest, 2026-12-27

Added three entity glove profiles and a casting flare. HandFinal and HandTransient passed with Unreal 1080p captures. Confirmed Withered King at 63 percent in memory with no campaign creation, plus all three preview looks and unchanged unbound corruption. Earlier shader compile and screenshot timing faults are corrected. ScarredRoad passed in 44.15 s with the new alternate mesh on the first and third patrol. No new lore or binding decisions.


## Trail combat feedback

TrailFeedbackBuild succeeded. FeedbackCasts passed cooldown, low mana and clearing tests. FeedbackRoute passed the full standalone trail in 44.12 s with miss, wound and lethal-hit assertions. Confirmed the directional mark in Saved/Artifacts/TarnWound.png. Tests used -NoSound. School cast cues are connected to the existing effects gain but listening checks remain pending.

## 2026-12-27 — Full solo opening rehearsal

Play Eldermere.cmd now enables L_Awakening. Added the map generator, watch encounter controller, menu routing, first-person hands, prompt, input isolation and dungeon arrival save. Updated the guide and chapter automation. Village routing is still pending.

CreateAwakening.py completed with zero warnings or errors. Initial Win64 build failed on pawn pointer deduction and a timer overload. Both fixed. First two ChapterRehearsal passes exposed overexposure and incorrect framing in pictures. Corrected the lights and non-colliding mesh bounds, moved hand setup before the input guard and added a camera check. Final Development Editor build succeeded with the existing MSVC version advisory. Standalone 1920 × 1080 ChapterRehearsal passed including unskipped opening, creation, E interaction, manifestation, fall, dungeon arrival, pause and resume. Checked the isolated save for WitheredKing, SoulStrike and RehearsalAwakened. See Docs/Testing.md and Saved/Logs/FullOpening.log. No audio, separate relaunch, alternate bond, multiplayer or performance validation in this pass.

## 2026-12-27 — Three-bond opening verification

Added the mapped interaction key to the brazier prompt, a school audio cue through the effects slider and a scripted knockdown for the proxy attacker. Extended ChapterRehearsal to exercise the other bonds and starters. Development Editor Win64 compiled successfully. Three fresh 1920 × 1080 standalone runs passed with no cinematic skip. Reviewed all three burst captures and matched each log GUID to its isolated save. Unbound Void retained Void Bolt, Crimson Sovereign retained Blood Lance and Withered King retained Soul Strike. All had RehearsalAwakened. Audio remained disabled during automation. No manual rebinding, co-op, performance or full dungeon completion checks in this pass. Python syntax parsed for 126 scripts. Commands are in Testing.md.

## 2026-12-27 - Tarn trees and ambience

Applied simple trunk collision to 121 firs on both trail maps. Generated and imported original wind and water loops. UE commandlets succeeded. Development Editor Win64 built and WarlockStory.Terrain.TarnAdventure passed offscreen 1920 x 1080 in 44.13 s with sound disabled. Both loop references passed. All 121 loaded firs blocked the central capsule sweep and cleared the offset sweep. Logs and report under Saved/Logs/ForestRoute.log and Saved/Automation/ForestRoute. No FPS claim. Six mono cast sources peak at -6.20 dBFS with RMS from -23.83 to -21.67 dBFS. No gain change. Listening and custom volume tests remain open. See Testing.md for commands.

## Tarn shore access

Development Editor Win64 build succeeded. The baseline L_TarnCliffs_WP walk failed at pawn Z -584.50 cm with no dry landing. Blender produced a mesh and editable file despite failing to write a user-profile thumbnail. PlaceTarnLanding saved both study maps and their partitioned versions with zero commandlet errors or warnings. Standalone offscreen 1920 x 1080 TarnBank passed on L_TarnCliffs_WP (17.59 s) and L_TarnTrail_WP (17.58 s), including settling and capture pauses. Reviewed first-person descent, landing and ascent. No movement tuning, campaign or encounter changes. Commands in Testing.md.


## Shore and opening rehearsal

- Tarn shore sampled 2,390 terrain points. The sampled steep sites above 45 degrees fell from 767 to zero in the study area. Both routes passed the autonomous shore exercise before the fourth light. Explore the Tarn passed again after relighting. Check the remaining dark sections by eye.
- Integrated the approved routing brief, profession selection, story gates, workbench, escort, in-world robbery sequences, automatic bond response, flight, falling floor, shared lesson handoff and provisional boss substitutions. Preserved the original watch route. Added three village levels and isolated local launcher. The new map dressing uses Blender lancet panels, iron lanterns, existing oaks and loose slate, and a more enclosed trail end.
- Development Editor Win64 build succeeded (Saved/Logs/VillageMain.log). Live Coding initially blocked the main build during play. An isolated copy allowed early checks before rebuilding the main workspace after the player quit. Corrected an encoding problem and avoided synchronous shader work under NullRHI. The main walkthrough passed on the Farmer route before dressing. Initial detailed runs checked Farmer with Soul Strike and Miner with Void Bolt. Each exercised character setup, saved profession, village spell suppression, work, escort, live scene, fall, restored slot, pause and actual mana consumption. The 21 checks validate the profession picker, map and available bonds, not 21 complete playthroughs.
- Black Dawn review rendered separately using Movie Render Queue. The initial sandbox bake stalled during Turnkey. Local retry succeeded. 504 frames at 1920 x 1080, four spatial samples, 24 fps, 58.3 s render. The decoded 21-second silent review includes three captions. Existing opening playback remains in place.
- Scripts/LaunchVillageStage.ps1 validated 105 dry runs across seven jobs, three bonds and five stages. Direct stage launch and checkpoint replay still need in-engine checks. See Testing.md for commands.


## Village visual pass and verification

Herbalist with Blood Lance passed through Mistwood and the first dungeon cast. Updated dressing reduced added distant firs from 23 to 9, limited small rock draw distance and disabled their shadows. Enlarged the entry lancet and shifted the nearby sconce. Briarhaven passed again. The reduced dressing did not produce a measured speedup. Local before and after images and overhead shots are grouped in Saved/Artifacts/VillageReview.html.


## Cast, target and Briarhaven stag

Blender produced six traveller parts, a stag and a training target. The isolated editor build, eight Unreal imports and Briarhaven ChapterRehearsal passed. Two twelve-part rigs logged in CastWalk. First-person inspection showed the target was too dark, so the main import added a small local fill. The editor build and main import succeeded. DungeonLessons.Crimson passed the hit, lesson and crossing checks.

The first PracticeBeast.Victory run with -TestVillageStag failed after 18 seconds in pursuit, with 110 enemy health and 100 player health. The open dungeon has no baked navigation. The chamber now uses the same collision-aware direct movement as the Tarn rehearsal, scoped to an encounter definition on L_DungeonBlockout. Added cool light on the chamber approach after reviewing the near-black screenshot. ChamberBuild succeeded. The repeated import and PracticeBeast.Victory passed with a visible SM_StagStudy, real incoming damage, spell combat and victory checks. A crowd navigation warning remains at commandlet shutdown. Main and isolated imports both reported zero errors. No production lore or numerical balance changes.

ChamberDeath passed, including reloading the dungeon entrance after defeat. CastFinal passed on the main build through the Briarhaven first cast with 21 picker combinations. Both rigs bound. Robbery plus camera blend averaged 51.3 FPS over 10.522 seconds (540 frames), standalone offscreen 1080p at 100 percent screen percentage, VSync and sound off. Below target. Final first-person target, encounter and cast images appear in Saved/Artifacts/VillageReview.html. No co-op, packaged build or additional village walkthrough in this pass.

## Animated stag, village cast and crypt stations

GaitBuild exposed a missing WarlockStoryCharacter include in WarlockStoryDungeonBlockoutDoor.cpp. Added the include and changed the poseable mesh initialization to SetSkinnedAssetAndUpdate. GaitFix and GaitMain compiled. Both import commandlets succeeded on the isolated copy and main project. Blender checks covered all 32,856 stag vertices. Unreal reported fifteen driven joints and the expected head pivot at X 71, Z 169 cm. All three isolated PracticeBeast.Victory runs passed. The rehearsal selects Farmer, Miner or Herbalist independently of the test bond.

The first screenshot showed a grey skeletal mesh. Dedicated material copies alone did not resolve it. The importer now assigns each updated material slot back by index and checks the persisted array. StagMaterialFix succeeded. The subsequent GaitLit run measured 33.5 cm local forehoof motion. Initial draw still appeared grey. VillageFaces passed character setup through first controlled spell. Two 12-part characters loaded. The 34.2 FPS camera sample overlapped a second Unreal instance and is unsuitable for standalone acceptance. Check the solo measurement below.


RamReview and SpiderReview both passed in the main project. The separate FacesSolo repeat passed through the first cast and measured 51.4 FPS over 10.506 seconds at 1920 x 1080, 100 percent screen percentage, offscreen, no audio, VSync off. This is the robbery and blend only. First-draw grey persisted in StagWarm despite 33.4 cm verified forehoof travel. Added async loading on dungeon possession, material-slot logging and a second screenshot during combat.

StagPreload compiled successfully. StagStrike passed and logged all four material assignments. Reviewed strikeReview.png and StagStrike.png. The loaded rig displayed the intended brown hide, dark mane and pale antlers on approach and during contact. Forehoof excursion measured 33.2 cm relative to the component. At contact the muzzle fills most of the view, and the HP text still overlaps the antlers. Gallery updated under Saved/Artifacts/VillageReview.html. No multiplayer or packaged run.


## Chapter motion, faces and altar

The ChapterMotion and ChapterContact Win64 Development Editor builds succeeded. Blender tested 32,248 weighted ram vertices and a 90 cm gait cycle. The initial runtime reach estimate could overextend the right foreleg by 5.94 cm. The corrected ram solution moves the shoulder and limits extension. The baked action check found less than 0.001 mm of steady-stance drift. The spider routine initially treated each 72-vertex shell as 60 vertices. Corrected the grouping and regenerated the 28,928-vertex mesh. The 113-sample Blender skitter check found no penetrations outside the shared sockets and under 0.001 mm steady-speed tip drift. These Blender results do not measure Unreal foot sliding.

MotionImport and SpiderWeights logged success. The second run reimported the corrected SK_Spider, and checked the altar still clears the arcade wall by 8 cm. Both logged the known missing crowd RecastNavMesh warning at shutdown. Three standalone PracticeBeast.Victory runs passed using separate Farmer, Miner and Herbalist profiles. Maximum sampled component-space displacement from the first observed leg pose was 36.1 cm for the stag, 25.6 cm for the ram and 30.1 cm for the spider. Health displayed in the objective instead of covering the creatures. Boss controls and damage timing were unchanged.

Chapterguide passed from setup through the first controlled cast, including the 21 picker combinations, both 13-part character rigs, and the pause panel. The short robbery and camera blend measured 58.5 FPS over 10.605 seconds. Standalone offscreen 1920 x 1080 at 100 percent screen percentage, no sound, VSync off, with a two-thread Blender render in progress. No full-game performance claim. The first guide capture had motion blur.

Blender rendered the two reference actions and reopened Saved/Artifacts/CreatureGaits.mp4 at 220 frames, 30 fps, 768 x 432. Current Blender reports future API deprecation warnings on sequence duration access. Local review gallery updated.

ChapterPortrait passed again with motion blur off for the capture, including the 21 picker checks. Robbery and blend 56.8 FPS over 10.494 seconds. Reviewed VillagePortrait.png and CarvedAltar.png. Strong highlights on the guide and scarf intersections remain visible. The normal player settings were unchanged.


### Attack spacing, village cast and crypt detail

Built WarlockStoryEditor Win64 Development. Aligned all three chapter rigs to their existing capsules, turned melee encounters at attack start, added strike measurements, diagonal tests, guide gaze, two face levels, a fitted mantle, a caged amethyst and fitted paving. Blender reimport and head-distance probes passed. Initial finish commandlet lacked an editor subsystem, corrected and rerun successfully. Six PracticeBeast.Victory runs and one Opening.ChapterRehearsal passed offscreen. Checked 21 profession and entity pairings and rehearsed one full opening route into the crypt. Robbery and blend measured 47.1 FPS at 1080p over 494 frames. See Testing.md for commands and remaining limits. Review frames in Saved/Artifacts/VillageReview.html. No interactive launch or multiplayer run.

### Chapter ground and fitting verification

Both Win64 Development Editor builds, three raised-foot combat runs and the final offscreen ChapterRehearsal passed. Added height compensation, creature surface maps, tailored sleeves, outward arm roll on collapse and two decorative oak supports. The final route checked 21 profession/bond combinations, then rehearsed one opening into the crypt. Robbery and blend measured 81.6 FPS across 856 frames in 10.494 seconds at 1080p, 100% screen percentage with motion blur and VSync off. This short interval is not a campaign benchmark. VillagePortrait, VillageFallPose and CryptDisplay captured. A pale foreground strip during the fall needs closer review. Commands and earlier commandlet failure in Testing.md. No interactive play session opened.

### Origin screen verification

The previous manual launch saved a character but omitted the isolated run identifier and suppressed travel. Added persistent manual rehearsal storage and a dedicated launcher, explicit portrait refresh, illustrated origin selector and destination button. Archived previous player slots and recovery files locally by owner request. Development Editor built successfully. Three isolated 1080p offscreen runs passed through chapter handoff using the updated widget delegates. OriginPlay covered Farmer / Withered King, OriginMiner covered Miner / Crimson Sovereign and OriginHerbalist covered Herbalist / Unbound Void. Each checked 21 combinations structurally. These runs did not exercise physical mouse input or create and reload a persistent manual slot. LaunchChapter.ps1 passed PowerShell syntax validation. No interactive relaunch.

### Standalone pause return and development landing

Win64 Development Editor rebuild succeeded after correcting the test variable. PauseSaveRun passed at 1920 x 1080 with the simulated save lock, paused failure, retry, saved gate/bond readback, title return, Characters and second-slot creation. DungeonPause.png captured. LandingFight, LandingTraverse and LandingReload passed under NullRHI, including normal walking up to the raised landing. Verified blocking bounds on seven walls. Deliberate jump attempts at every seam remain untested. The outdoor destination is pending. See ValemereExitBrief.md. All tests used disposable profiles.


### 2026-12-27 — Flight, fracture and First Passage

Updated VillageIntro, VillagePerformance, VillageCollapse, chapter routing and tutorial logic, generated L_FirstPassage and imported the dagger, exit arch, terrain, grasses and keep. Retained development fixtures separately. Enabled the built-in ProceduralMeshComponent dependency. Fixed summon navigation and the exposed sky under the fracture. Final editor build and standalone Shaft rehearsal passed, along with the separate three lesson, boss victory, traversal and reload checks described in Testing.md. First-person captures in Saved/Artifacts/VillageReview.html. Full continuous playthrough and production world remain open.


### Village cast review

Reviewed the live chapter captures and the 13-piece rigid performer system. Ran & 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe' -b -t 2 --python-exit-code 1 -P Assets/VillageKit/village_portraits.py *> Saved/Logs/PortraitBlender.log successfully. Blender generated two experimental heads with painted vertex colour, altered facial planes, hair and hood shapes. Render reviewed against HeadDetail.png in Saved/Artifacts/VillageCast.html. Guide 123,880 triangles and attacker 163,192 before LOD reduction. Rejected for rollout due to stiff eyes and hair, beard edges and mesh cost. No runtime change, Unreal import, compilation or gameplay test for these studies. The installed UE 5.9 MetaHumanCharacter plugin lacks Content/Optional, required by IsOptionalMetaHumanContentInstalled.


### Briarhaven MetaHuman fitting

Created local MH_VillagerStudy and MH_VillagerWool, an open mantle in Blender, FBX and UE mesh, and Scripts/StudyVillager.py and Scripts/PreviewVillager.py. Ran the preview script in an isolated Unreal Editor process with MetaHumanCharacter enabled for that process. Verified both PIE captures and updated Saved/Artifacts/VillageCast.html. No changes to C++, default plugins, campaign map or save data. Next assess garment quality and fit during movement before replacing any existing cast.


### Sleeve fitting correction

PreviewVillager.py now derives handedness from imported sleeve bounds and places each glove at the transformed elbow. Both measured pivot errors were 0 cm in PIE. Verified the front and angled captures, Saved/Artifacts/VillagerFront.png and VillagerLane.png. WarlockStoryEditor Development build succeeded with the target already current. Launched the existing standalone chapter. The preview remains isolated from campaign casting.


### Opening order, narration and terrain support

Moved Black Dawn behind Start Campaign for new village characters and combined duplicate title actions. Generated and imported three local British male temporary speech cues. Updated the opening, setup and ChapterRehearsal tests. Rebuilt the meadow and grasses, moved one provisional cottage, graded the cottage and keep footprints and removed intersecting generated woodland and shale. Tests and commands are in Testing.md. No save migration or campaign story additions.


### Black Dawn voice auditions and visual reference

Reviewed three 21-second Sound auditions under Saved/Artifacts/DawnVoices. A combines two performances of the same voice. B and C are edited single performances. Adjusted pauses and levels, kept original recordings locally and verified the WAV and MP3 durations. Pronunciation varies. No campaign replacement. Added the owner’s Warlock reference and proposed first-person benchmark to ArtDirection.md.


### Selected opening narration

Installed the owner's audition A across all three shots. The master matches the audition by SHA-256. The split cues reconstruct the original PCM exactly. Preserved the previous voice separately for manual fallback. Unreal saved all three assets without errors or warnings. Standalone Opening.Story and Opening.Skip passed. No C++ changed or rebuild was needed.


### Rain arch benchmark

Created Blender arch and separate village hood study. Imported the arch, built the isolated court, enabled local casting hands and tuned the Void light. Added Preview Rain Arch.cmd and WarlockStory.VisualBenchmark.RainArch. Development Editor build and all three standalone captures passed after the initial compile correction. Final 1080p sample averaged 80.44 FPS. Reviewed the purple light on the gloves, stone target and water. See Testing.md for commands and VisualQualityAudit.md for limitations. The hood is Blender-only. Campaign presentation awaits review.


### Wet Everlight and Rain Arch shores

Updated Scripts/CreateBlackDawnOpening.py and Scripts/CreateRainArch.py and rebuilt both levels. Reviewed all three shots and the separate water vista. Extended RainArchTest.cpp with cardinal collision checks and a reverse camera capture after profiling. Development Editor compile, Story, Skip and RainArch passed. No save or gameplay changes.


### Fresh manual playtests

Play Eldermere.cmd and Play Village Preview.cmd generate a fresh GUID on each launch. Play WarlockStory.cmd delegates to the former. The existing store preserves slots for the process lifetime and keeps old profiles separate on disk. Both earlier game windows closed normally before the launcher update.


### Companion and costume in campaign

Compiled the new VillagePerformance binding. Generated SM_EscortFace from the local MetaHuman preview, captured its base colour and normal, imported SM_VillageRainHood and added local UE surfaces. Corrected bright highlights after the first run. Both VillageRainTest and EscortFinal passed through Briarhaven to L_FirstPassage. Reviewed Saved/Artifacts/VillagePortrait.png. The attacker is unchanged. Full facial animation and groom assembly are pending. Started a separate fresh interactive profile.


### Village expressions and first dungeon guidance

Added a second locally derived MetaHuman head with the rain hood, retaining the attacker weapon and the original event timing. Both characters now blink and react through component-driven eye, brow and jaw materials. Measured rendered eye bounds, corrected the assailant's iris and blink height, then reviewed the new neutral, blink and reaction images in PIE. See Saved/Artifacts/FaceNeutral.png, FaceBlink.png and FaceReact.png. No dialogue animation. The lesson HUD now switches from the equipment prompt to the bound cast key. Development Editor compiled, three separate NullRHI entity trials passed, and the reduced standalone campaign test reached the dungeon. See Testing.md for settings and startup failures.


### Gallery combat and atmosphere

Win64 Development Editor compiled. The passage guards now walk on the existing articulated rig, draw back before contact at 0.40 s, recoil and fold to their knees on defeat. The stag, ram and spider react through torso and head movement. Gallery lights use four slow amber variations around a cool centre. Initial guard recoil assertion failed during the rake and passed after blending. The initial ram test missed tutorial completion despite stone movement. Expanded the same directional movement check to four samples over half a second. Timing as the cause remains provisional. Final standalone NullRHI tests passed for Passage.Combat and PracticeBeast.Victory with all three village creature flags. No rendered, performance or multiplayer review in this pass.


### Gallery first-person review

Built WarlockStoryEditor Win64 Development, refreshed L_FirstPassage with PassageLanterns.py and inspected four gameplay captures across three versions. Added weathered bone, a more visible guard draw, narrower arc, four lanterns and three lancets. Final Passage.Combat passed at 1280 × 720 DX12 offscreen and under NullRHI. No performance benchmark or network run.


### Continuous dungeon traversal

Confirmed and repaired the incorrect west gate requirement in the existing map and generator. Added servant path following, side approach and hit gesture, scaled close Shadow Lash contact, and corrected the stair objective. Added the Passage.Walk regression test. Development Editor built after resolving C4458. The Withered King farmer and stag route passed standalone in fixed-step NullRHI and rendered 1600 × 900, including the saved escape and the companion crossing into Valemere. No network or performance benchmark in this pass.


### Ultrawide verification

All four local 3440 × 1440 Passage.Walk runs passed on the RTX 5060. Verified five PNGs per visual run at full output dimensions in Saved/Artifacts/UltraNative and Ultra75. Screenshot-free native averaged 50.34 FPS across 2,200 frames, p95 21.95 ms. TSR at 75% averaged 70.96 FPS across 3,200 frames, p95 15.81 ms. Saved/Artifacts/UltrawideTiming.csv records the window breakdown. No gameplay, build or persistent graphics configuration changes.


### Display and graphics menu

Added a pause entry, two-column graphics panel and a compact in-scene confirmation strip. Removed forced 1080p windowed flags from LaunchChapter.ps1. Corrected header ordering in HighlandServant.cpp and WarlockStoryTestEnemy.cpp. Win64 Development Editor built. WarlockStory.Pause.Video passed in the disposable user directory and again after restart with no forced window size. Verified 3440 × 1440, 75% scale and 60 FPS cap persisted, actual 1280 × 720 preview, manual restore, real-time timeout, confirmation, discard and resume. The test invoked the pause widget over campaign setup in L_FirstPassage. Offscreen verification excludes physical fullscreen switching and monitor sync.


### Single-player chapter and documentation review

Removed fixed window and 1080p flags from Play Village Preview.cmd and Play Eldermere.cmd. Revised the First Passage HUD, spellbook, gate directions and altar prompts. Moved the existing cool light toward the second guard in the generator and runtime compatibility path. Extended Passage.Walk to cover the three paired lesson and boss cases with door guidance and saved bond checks.

Updated README, the illustrated and Markdown guides, setup, blockout, chapter, decisions, entity status, roadmaps, architecture and issue records. Marked the earlier audit snapshots as historical. Preserved the approved handovers. Added Scripts/CheckChapterSources.py. Both Win64 Development Editor builds passed. The offline route, launcher, file and layout checks passed. The initial offscreen run was stopped on owner request. No further Unreal sessions were started. See Testing.md for the scope and commands.


### Village dungeons and creature attacks

Added three profession-selected architectural studies in four rooms of First Passage. Adjusted the crypt ledger stones and vault supports after Blender review. Revised the chapter ram, stag and spider wind-ups to precede contact. Contact now rechecks range, direction and sight. Added route identity, room and collision checks plus gallery captures to Passage.Walk. Corrected the chapter and demo guides.

Both Win64 Development Editor builds, the native mesh check, clearance and chapter source checks passed. Three separate rendered walks reached the meadow with the bound character and saved victory and escape. Reviewed the gallery captures for each variant. Shared floor plan and separate final art review remain. No online or multiplayer testing or performance profiling in this pass.
