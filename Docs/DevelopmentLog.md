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

## Magic Resource Revision v1.1 · documentation integration

Fast-forwarded `main` from `af2a9b5` through the v1.0 submission at `fe40d54` to `864fac10dad9d484f51fed69864674aa96f18145`. Read the seven files under [the design package](GameDesign/magic_resource_revision/README.md), repository instructions and project documentation. Compared the ARPG and art handovers with the relevant retained GDD, first chapter, entity and magic records on `archive/first-person` at `baed84a`. Used read-only archive inspection. No branch or content migration took place.

The [requirements index](RequirementsIndex.md) records the approved single learned spell in the introductory dungeon, later acquisition and the preserved resource model. Q35's automatic Soul Strike and the earlier Q37 expansion no longer apply. [Open decisions](OpenDecisions.md) separate the three proposed starters, replacement gates, Drain recovery and balance from approved rules. Updated the [roadmap](Roadmap.md) and future intake instructions. The prototype's older practice grants have no authority over campaign acquisition.

Verification used `git fetch --no-tags origin refs/heads/main:refs/remotes/origin/main`, `git merge --ff-only origin/main`, `git diff fe40d54..864fac1` and `git show archive/first-person:<path>`. PowerShell checks matched all 42 standard spells by school against the archive and confirmed the resource table was unchanged from v1.0. Checked 21 NPC rows, nine ultimates by bond, three passives and six fusion pairs. All recommended starters have generator roles. Relative links resolved. The incoming package, Unreal project, assets, archive and isolated prototype were left unchanged. No compile, playtest or GPU work was needed for documentation only.

## 28 December 2026 · Introductory Dungeon & Spell Acquisition v1.0

Fast-forwarded local `main` from `97558c6` to `5097657a9287d1e1b52c1cc0b83fdbf576cea9cb` with `git fetch origin main` and `git merge --ff-only origin/main`. The incoming change added only the 15 [framework documents](GameDesign/introductory_dungeon/README.md). Reviewed all 15 alongside the seven [Magic Resource Revision v1.1 files](GameDesign/magic_resource_revision/README.md), project instructions, requirements, roadmap and log. Compared the ARPG conversion rules and read the archived GDD, confirmed requirements, first chapter, village routing, Black Dawn, campaign setup, entity and magic records using `git show archive/first-person:<path>` at `baed84a`.

Updated AGENTS.md, [requirements](RequirementsIndex.md), [open decisions](OpenDecisions.md) and [roadmap](Roadmap.md). The [supersession register](GameDesign/introductory_dungeon/SupersessionRegister.md) resolves the earlier starter recommendations, multi-spell puzzles, flight and camera conflicts, separate layouts, passive and corruption timing, second-phase responses, slot timing, second spell eligibility and entrance-only recovery. Kept compatible magic and lore. Q182 confirms a shared recovery ledger while cap treatment and balancing stay open. Boss victory and surface escape require separate consistent saves. Q174 requires an architecture review before a decision. No engine change was approved.

Documentation checks used read-only Python comparisons and `git diff --check`. All 213 answers in sections A–H matched the register in sequence and text. Checked seven profession assignments against the archive, the 21 possible profession/bond pairs, nine entity/boss pairings, three starter roles and passive mappings, 42 resource classifications, six recipes and local Markdown links. Verified unchanged supplied packages, Unreal files, archive tip and isolated prototype at `016fde0`. Preserved the existing local subagent-limit edit separately.

[AT01–AT16](GameDesign/introductory_dungeon/AcceptanceTests.md) are future criteria. No gameplay tests, build, migration, profile changes or benchmarks were performed for this documentation pass. Farmer, Briarhaven and the Unbound Void form the first route only after the architecture decision and explicit implementation approval.
