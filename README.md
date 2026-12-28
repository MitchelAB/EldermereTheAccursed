# Eldermere The Accursed

The `main` branch is the new Windows ARPG project for Unreal Engine 5.9. It contains a minimal C++ runtime module and game and editor targets. The editor opens an engine template level. The game map is the engine's empty Entry level. There is no playable ARPG build yet.

## Build

With Unreal Engine 5.9, Visual Studio C++ tools and the Windows SDK installed, run the following in PowerShell from the repository root. Change the engine path if necessary.

```powershell
$engine = 'F:\EpicGames\UE_5.9'
$project = (Resolve-Path .\EldermereTheAccursed.uproject).Path
& (Join-Path $engine 'Engine\Build\BatchFiles\Build.bat') EldermereTheAccursedEditor Win64 Development "-Project=$project" -NoHotReload
```

Open [EldermereTheAccursed.uproject](EldermereTheAccursed.uproject) after the build succeeds. See the [roadmap](Docs/Roadmap.md) and [build record](Docs/DevelopmentLog.md).

## First-person prototype

The complete earlier project, assets, handovers and tests are on `archive/first-person` at commit `baed84a8920b0d2df394eca23cc3c3681b7e2a3f`. It still uses `WarlockStory.uproject`. To inspect it alongside the ARPG without switching your working directory, create a separate checkout from the repository root.

```powershell
git fetch origin
git worktree add --detach ../Eldermere-FirstPerson origin/archive/first-person
```

Build the old editor target in that checkout before using its launchers. Local save profiles and generated files are excluded from Git. For selective reuse, review dependencies, module names, Unreal asset references and licensing before bringing a system across.
