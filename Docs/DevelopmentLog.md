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
