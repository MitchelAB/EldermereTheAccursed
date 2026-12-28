# Eldermere The Accursed · Playable Demo v0.2.2

**Current Windows playtest** · [Play Demo 0.2.2.cmd](Scripts/Play%20Demo%200.2.2.cmd) after [building and staging](Docs/Guide022.md). Choose a separate character slot for each bond. After the introductory dungeon, follow the gold marker to the resident or explore Valemere. The house symbol points home after the conversation. See [measured results and limitations](Docs/Review022.md). Local packages, profile data, captures and footage are excluded from Git.

## Earlier release · 0.2.1

[Play Demo 0.2.1.cmd](Scripts/Play%20Demo%200.2.1.cmd) uses a separate staged package. [Installation and review](Docs/Guide021.md).

**Earlier UI build** · [Play Demo 0.2 UI.cmd](Scripts/Play%20Demo%200.2%20UI.cmd) opens the redesigned menu in a separate installation. Choose an empty record, type a name and press Enter. I opens inventory, Tab opens the grimoire after the first spell, and Esc opens settings. See the [UI build and review guide](Docs/Interface02.md).

[Demo progress and launch guide](Docs/Demo02.md) · [Approved scope](Docs/GameDesign/playable_demo_v0.2/README.md) · [Test evidence](Docs/DevelopmentLog.md) · [Asset provenance](Docs/AssetRegistry.md)

**Earlier Windows v0.2 installation** · Open [Play Demo 0.2.cmd](Scripts/Play%20Demo%200.2.cmd) from its existing staged package. Type a name, press Enter, collect the last rye sack and meet your neighbour. This is the Farmer and Unbound Void opening with a dedicated nine-area crypt. [Story and objectives](Docs/Opening02.md). Owner visual acceptance pending.

**Preserved v0.1.1 installation** · Open [Play Demo 0.1.1.cmd](Scripts/Play%20Demo%200.1.1.cmd) after [staging the versioned package](Docs/Stabilisation011.md). The first run uses new slots. Type a name, press Enter and follow the marker. F12 resumes. [Performance, recovery tests and remaining issues](Docs/Stabilisation011.md).

**Original M8 installation** uses the previous Saved/ValemereBuild installation. Run [Scripts/Play Demo.cmd](Scripts/Play%20Demo.cmd) in the built Windows checkout. Type a name, press Enter and follow the byre marker. F12 resumes a selected character. For the reduced-load preset run `& './Scripts/Play Demo.cmd' light` in PowerShell. See [the controls and acceptance report](Docs/Demo.md) before testing.

The remaining launch instructions reproduce the two development environments. They use practice profiles. The single-player story follows separate rules.

## Build from a fresh checkout

Use Windows 11, PowerShell 7, Unreal Engine 5.9 with the high-quality character template resources, Visual Studio C++ game development tools, a Windows SDK and DX12/SM6 graphics. Choose a short checkout path without spaces. Supply your own installed engine path. This is a source delivery. No packaged executable, shader cache, personal configuration, playtest save or local report is required.

```powershell
git clone --single-branch --branch main https://github.com/MitchelAB/EldermereTheAccursed.git EldermereVale
Set-Location EldermereVale
$engine = 'F:/EpicGames/UE_5.9'
./Scripts/PrepareRig.ps1 -Engine $engine
./Scripts/Build.ps1 -Engine $engine -Package -Valemere
./Scripts/Stage02.ps1 -InterfaceBuild -WindowsPackage ./Saved/BriarhavenBuild/Windows
```

PrepareRig checks the installed mannequin and its dependencies under `Templates/TemplateResources/High/Characters/Content`. If it reports a missing asset, check the engine path and installed template content. Keep those Epic assets local. The project-authored C++, levels, material and Niagara assets, input and gameplay configuration are included. There are no separate gameplay Blueprint classes required. The committed maps and meshes are sufficient. Blender is optional for authoring. Keep the existing Unreal package paths, including WarlockStory content.

## Launch

Use the PowerShell command below, or double-click **Explore Valemere 75.cmd** in Scripts for 75% TSR. The combined package defaults to the range when no map is supplied. The separate Play.cmd launcher expects a different staging directory.

```powershell
# Valemere at native resolution
& './Scripts/Explore Valemere.cmd'
# Alternatively start the range from this same package
$exe = "$PWD/Saved/BriarhavenBuild/Windows/EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe"
& $exe /Game/Prototype/L_ArcaneTestingGrounds "-UserDir=$PWD/Saved/SoloRange" -WindowedFullscreen -ResX=3440 -ResY=1440 -NoSplash
```

**Valemere** · Follow the cobbled road past the cottage and well, take the woodland fork, then head through the ruined arch and climb the crypt steps. Check the roof fades at both zoom limits and the path behind the relocated fence. Use F6 in the clearing to call a beast. The crypt door is closed. Buildings are exterior studies. The map has a bounded walkable area and no campaign entrance. [Exploration notes](Docs/Valemere.md).

**Combat range** · Click exposed ground to navigate, use the wheel to zoom and Space to dodge towards the cursor. Test the gate, ramp, stairs and blocked clicks. Use Tab for the grimoire, swaps and rebinding. Escape cancels a cast or closes a panel first, then pauses. Options include render scale, bars and damage numbers.

| Profile | Right mouse | 1 | 2 |
|---|---|---|---|
| F1 · Unbound Void | Void Bolt | Gravitational Pull | Soul Strike |
| F2 · Withered King | Raise the Dead | Shadow Lash | Soul Strike |
| F3 · Crimson Sovereign | Blood Lance | Soul Strike | Empty |

Test moving casts, loose stones, a live beast and a fallen body. F4 changes corruption, F5 restores resources and clears cooldowns, F6 calls a beast, F7 dismisses servants and F8 resets practice. F9 toggles invulnerability. [Range guide](Docs/Prototype.md) covers targeting, controls and limitations.

## Test the staged game

Run from the checkout root. These checks use isolated profiles. Walk needs a rendered viewport for screen picking and runs offscreen at reduced size. The other cases disable rendering. The cast and restart cases deliberately share test bindings. Check for exit 0 and TRIAL PASS in `Saved/Logs/Review*.log`. A failed assertion or load is a failed run.

```powershell
$fixed = @('-benchmark','-fps=60','-benchmarkseconds=90')
./Scripts/Smoke.ps1 -Valemere -Name ReviewWalk -Width 860 -Height 360 -Scale 50 -Extra (@('-WalkCheck') + $fixed)
foreach ($case in 'Action','Cast','Bond') {
    ./Scripts/Smoke.ps1 -Valemere -Headless -Name "Review$case" -Width 1720 -Height 720 -Extra (@("-${case}Check") + $fixed)
}
./Scripts/Smoke.ps1 -Valemere -Headless -Name ReviewRestart -Width 1720 -Height 720 -Extra (@('-CastCheck','-ReadKeys') + $fixed)
$walk = @('-ValeCheck','-benchmark','-fps=35','-benchmarkseconds=100')
./Scripts/Smoke.ps1 -Valemere -Headless -Name ReviewTrail -Width 1720 -Height 720 -Extra $walk
./Scripts/Smoke.ps1 -Valemere -Headless -Name ReviewDetails -Width 1720 -Height 720 -Extra ($walk + @('-ValeDetails'))
```

Expect 21 stops on the baseline trail and 29 on the extended walk, including 25 ground checks and three stair contacts. For visual review run the interactive launchers. Check input feel, animation contact, telegraphs, occlusion and menu clicks. [Testing notes](Docs/Testing.md) include separate capture and timing procedures. Archived local screenshots, generated HTML and raw logs are outside Git.

## Practice scope and known issues

These are development grants for three practice profiles with six distinct spells, four standard slots and a locked ultimate. Costs, cooldowns, passives, summon capacity and corruption are provisional. The [campaign rules](Docs/GameDesign) take precedence over historical notes here. In particular the range does not implement the fixed one-spell introduction, Sanguine Drain starter, new resource framework, passive and escape gates, or checkpoint transactions. The separate demo covers only the Farmer opening through first settlement. No full campaign, full inventory, complete spell catalogue, multiplayer or procedural dungeons. UE 5.9 is retained. Keep the first-person archive separate.

- The character is a temporary mannequin. Combatants can crowd doorways. The servant gait, Shadow Lash visuals and approximate stone collision need refinement.
- Buildings and trees can fade too early. Window outlines can persist during fades and the player can lose contrast on paving. The new steps use a smooth collision slope. Foot placement and lighting need visual review.

## Measured performance

Earlier packaged Development runs on Ryzen 7 5700X, RTX 5060 and 32 GB at 3440 × 1440, D3D12, TSR, offscreen. Audio, VSync, motion blur and dynamic resolution were disabled. Times are game-frame intervals. These are historical measurements, excluding startup. They do not measure interactive latency or guarantee sustained 60 FPS.

| Scenario | Scale | Mean FPS | Mean ms | P95 ms | Worst ms |
|---|---:|---:|---:|---:|---:|
| Combat near gate, before pause and animation changes | 100% | 81.86 | 12.22 | 14.50 | 17.94 |
| Same combat | 75% | 113.88 | 8.78 | 10.84 | 17.51 |
| Valemere, before roadside, workyard, stair and well changes | 100% | 71.39 | 14.01 | 16.07 | 27.13 |
| Same trail | 75% | 96.91 | 10.32 | 12.52 | 16.42 |

No fresh FPS estimate is inferred from fixed-step headless tests. Include the review branch, commit, map, profile, input sequence, render scale, expected result and observed result in bug reports.
