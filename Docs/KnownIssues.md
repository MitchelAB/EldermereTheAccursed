# Known issues

- The installed MSVC 14.52 toolset is newer than UnrealBuildTool's preferred versions. Epic recommends adding the 14.50 LTSC C++ component to Visual Studio 2026 18.10 or later.
- The engine's bundled Fab plugin emitted a warning about an undeclared ToolsetRegistry dependency during the build.
- Sprint has saved-move prediction and is checked on loopback. Validation under simulated or real network latency remains pending.
- At zero health, the Phase 1 character remains controllable and can use the refill station. Death and respawning are pending.
- The loopback listen test uses the non-canon movement gym. Private session discovery, the post-tutorial gate, and campaign compatibility are pending.
- Input rebinding has a Blueprint API and local profile storage. The settings screen, hold/toggle options, and raw mouse-look binding controls are pending.
- Dodge uses server-authoritative movement and has no local prediction, animation, or invulnerability. Its numbers are provisional.
- The remote body is a collision-free primitive placeholder. An animated character mesh and first-person arms remain pending.
- The test enemy needs navigation coverage on any new map. Final enemy animation, health regeneration, advanced spell targeting, and production spell effects remain pending.
- The Withered King's arena minion uses a static Blender model and a retaliation rule for test enemies. Authored animation, production enemy threat handling, and campaign summon mechanics remain pending.
- Fixture Gravity holds and throws one arena stone. The six schools have prototype Niagara visuals. General-purpose Gravity manipulation, campaign ultimate progression and final VFX accessibility and scalability tuning remain pending.
- Entity access rules run in the current equip and cast paths. The character creator, save/load, learning and equipment grants, passives, corruption consequences, and entity-specific chapter sequences still need their gameplay systems.
- Spell loadouts are session-local. Persistence, progression unlocks, packaging, and high-latency checks remain pending.

- The arena spellbook uses provisional targeting and balance. The two forms use Niagara overlays without full body transformations. Ranged opening strikes use traces and cosmetic projectiles. The new models are static meshes, including the two summons.
- The four practice FBXs imported with a smoothing-group warning. The models remain editable in Blender and the Unreal import completed.

- The isolated World Partition probe covers intra-map cell activation and unload. Representative regional terrain, co-op travel, persistence, and the three gateway animations are pending. Cross-region party policy remains open.

- Conduit inventory is a staging foundation. The menu uses a simple owned-item selector, with one conduit slot and a provisional 16-item capacity. Physical hand presentation, inventory grid/icons, trade and loot provenance, and final rune and equipment progression are open. Moving a spell in the loadout is still session-local even when its source conduit is saved.
