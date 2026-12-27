# Eldermere: The Accursed

**Local single-player demo** · [Launch Eldermere](Play%20Eldermere.cmd) · [Controls and walkthrough](Docs/Demo.md)

On the development PC, double-click Play Eldermere.cmd to reuse three isolated slots. Requires the existing UE 5.9 editor build.


A Windows PC first-person dark fantasy action RPG in Unreal Engine 5.9. Standalone campaign development is the priority. Co-op remains a background workstream with existing listen-server fixtures.

## Build and open

Use Unreal Engine 5.9 with a compatible Visual Studio C++ toolchain and Windows SDK. The local installation is under `F:\EpicGames\UE_5.9`. From the repository root in PowerShell, substitute your engine path if needed.

```powershell
$engineRoot = 'F:\EpicGames\UE_5.9'
$project = (Resolve-Path .\WarlockStory.uproject).Path
& (Join-Path $engineRoot 'Engine\Build\BatchFiles\Build.bat') WarlockStoryEditor Win64 Development "-Project=$project" -NoHotReload
```

Open the project with the same engine after a successful build.

```powershell
& (Join-Path $engineRoot 'Engine\Binaries\Win64\UnrealEditor.exe') $project
```

Use the explicit editor path if Windows has no registered association for `.uproject` files. For compiler recommendations, see [Epic's Visual Studio setup guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine).

## Create or load a campaign

Run the [Campaign Setup launcher](Scripts/LaunchCampaignSetup.ps1) for the separate setup map. Choose a slot, enter a name, and bind one of the approved ancient entities. The campaign can be loaded again after restarting. [Campaign setup and save behavior](Docs/CampaignSetup.md)

## Start the campaign prototype

Launching the project as a game without an explicit map plays the real-time Black Dawn prologue and then opens Campaign Setup. Use **Skip opening** or **Esc** to go straight to creation or load an existing character. The setup panels show the provisional character and entity previews and the active character's staging spells. [Campaign setup controls](Docs/CampaignSetup.md)

## Play the movement test map

The editor opens `L_MovementGym`. From the Play menu, select **Standalone Game**. Click the game window to capture the mouse. Use **WASD** to move, the **mouse** to look, **Space** to jump, hold **Left Shift** to sprint, and hold **Left Ctrl** to crouch. Press **Q** to dodge in the held movement direction or straight ahead from rest. The central lane is open for sprinting, with a crouch tunnel on the left and jump obstacles and steps on the right.

Look toward the two marked stations ahead of the spawn. Approach the **Drain** station on the left or **Refill** station on the right until the interaction prompt appears, then press **E**. Drain deals 25 damage and attempts to spend 20 mana per press. Refill restores both resources to full. The lower-left HUD shows the current totals.

Aim at the marked **Target fixture** on the right side of L_MovementGym.

| Binding | Spell fixture | Mana | Damage | Cooldown |
| --- | --- | --- | --- | --- |
| Left mouse | Fixture Bolt | 30 | 35 | 1.2 s |
| Right mouse | Fixture Lance | 20 | 20 | 0.75 s |
| 1 | Fixture Spark | 10 | 12 | 0.9 s |
| 2 | Fixture Pulse | 10 | 18 | 1.5 s |

All four slots have independent cooldowns and share the same mana pool. Misses still cost mana. Use **E** on the dummy to reset its health, and use the Refill station to restore mana. The spell HUD shows each slot's binding and readiness.

The marked **Test enemy** is behind and to the left of spawn. It follows nearby players it can see, searches their last visible position briefly behind cover, and returns to its start when they escape its leash. It takes half damage from **Fixture Pulse**. The test dummy on the right remains available for baseline damage checks. Fixture casts show a brief flash and trail, with a pulse when the trace hits.

Equip **Fixture Burst** and aim at the floor between the paired targets to the north to try impact area targeting. Open the [Arcane Testing Grounds](Docs/ArcaneTestingGrounds.md) for the ruined courtyard, ritual chamber, dungeon course, and development console.

Press **Tab** to open **Spell loadout**. Use **Up/Down** to select a slot and **Left/Right** to choose a spell. **Enter** equips it or swaps it with its current slot when both slots are ready. **Esc** closes the panel. Changes apply to the current play session.

The native input binding API supports reading, changing, resetting, and saving digital bindings through Blueprints. The player-facing settings screen is a later UI task.

For a local co-op smoke test, run `Scripts/TestListenServer.ps1` after building. It starts a loopback host and one client on the test map, checks sprint and the placeholder body on both sides, and saves reports under `Saved/Automation`.

- `Config/` contains tracked project defaults.
- `Source/` contains the game module and build targets.
- `Content/WarlockStory/` is the root for project-authored Unreal assets.
- `Docs/` contains the [approved design](Docs/GameDesign.md), [local roadmap](Docs/Roadmap.md), [architecture](Docs/TechnicalArchitecture.md), and [verification record](Docs/Testing.md). The movement map and resource stations are development fixtures.
