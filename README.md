# Eldermere The Accursed · Arcane Testing Grounds

**Development review · Windows single-player ARPG.** This is the isolated combat and movement prototype immediately before the environment work. Use `dev/valemere-exploration` for the latest two-map build.

This review snapshot uses the source, project configuration, scripts and game content of local revision `2d97ec3fd639389fdd18f86c3e7156b79cad03b6`. The review branch has its own commit ID. See [validation history](Docs/DevelopmentLog.md), [technical notes](Docs/TechnicalArchitecture.md) and [asset provenance](Docs/AssetRegistry.md).

## Build from a fresh checkout

Use Windows 11, PowerShell 7, Unreal Engine 5.9 with the high-quality character template resources, Visual Studio C++ game development tools, a Windows SDK and DX12/SM6 graphics. Choose a short checkout path without spaces. Supply your own installed engine path. This is a source delivery. No packaged executable, shader cache, personal configuration, playtest save or local report is required.

```powershell
git clone --single-branch --branch dev/arpg-combat-range https://github.com/MitchelAB/EldermereTheAccursed.git EldermereRange
Set-Location EldermereRange
$engine = 'F:/EpicGames/UE_5.9'
./Scripts/PrepareRig.ps1 -Engine $engine
./Scripts/Build.ps1 -Engine $engine -Package
```

PrepareRig checks the installed mannequin and its dependencies under `Templates/TemplateResources/High/Characters/Content`. If it reports a missing asset, check the engine path and installed template content. Keep those Epic assets local. The project-authored C++, levels, material and Niagara assets, input and gameplay configuration are included. There are no separate gameplay Blueprint classes required. The committed maps and meshes are sufficient. Blender is optional for authoring. Keep the existing Unreal package paths, including WarlockStory content.

## Launch

Double-click **Scripts/Play.cmd** for native resolution or **Scripts/Play75.cmd** for 75% TSR. A full build stages the range in `Saved/StagedBuilds/Windows`. Its default map is `/Game/Prototype/L_ArcaneTestingGrounds`. The launcher stores practice preferences under `Saved/SoloRange`. If the executable is missing, check the build for BUILD SUCCESSFUL.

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
./Scripts/Smoke.ps1 -Name ReviewWalk -Width 860 -Height 360 -Scale 50 -Extra (@('-WalkCheck') + $fixed)
foreach ($case in 'Action','Cast','Bond') {
    ./Scripts/Smoke.ps1 -Headless -Name "Review$case" -Width 1720 -Height 720 -Extra (@("-${case}Check") + $fixed)
}
./Scripts/Smoke.ps1 -Headless -Name ReviewRestart -Width 1720 -Height 720 -Extra (@('-CastCheck','-ReadKeys') + $fixed)
```

For visual review run the interactive launchers. Check input feel, animation contact, telegraphs, occlusion and menu clicks. [Testing notes](Docs/Testing.md) include separate capture and timing procedures. Archived local screenshots, generated HTML and raw logs are outside Git.

## Scope and known issues

These are development grants for three practice profiles with six distinct spells, four standard slots and a locked ultimate. Costs, cooldowns, passives, summon capacity and corruption are provisional. The campaign rules on [main](https://github.com/MitchelAB/EldermereTheAccursed/tree/main/Docs/GameDesign) take precedence over historical notes here. In particular the range does not implement the fixed one-spell introduction, Sanguine Drain starter, new resource framework, passive and escape gates, or checkpoint transactions. No authored campaign, full inventory, complete spell catalogue, multiplayer or procedural dungeons. Engine review remains open. Keep the first-person archive separate.

- The character is a temporary mannequin. Combatants can crowd doorways. The servant gait, Shadow Lash visuals and approximate stone collision need refinement.

## Measured performance

Earlier packaged Development runs on Ryzen 7 5700X, RTX 5060 and 32 GB at 3440 × 1440, D3D12, TSR, offscreen. Audio, VSync, motion blur and dynamic resolution were disabled. Times are game-frame intervals. These are historical measurements, excluding startup. They do not measure interactive latency or guarantee sustained 60 FPS.

| Scenario | Scale | Mean FPS | Mean ms | P95 ms | Worst ms |
|---|---:|---:|---:|---:|---:|
| Combat near gate, before pause and animation changes | 100% | 81.86 | 12.22 | 14.50 | 17.94 |
| Same combat | 75% | 113.88 | 8.78 | 10.84 | 17.51 |

No fresh FPS estimate is inferred from fixed-step headless tests. Include the review branch, commit, map, profile, input sequence, render scale, expected result and observed result in bug reports.
