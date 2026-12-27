# Known issues

- The installed MSVC 14.52 toolset is newer than UnrealBuildTool's preferred versions. Epic recommends adding the 14.50 LTSC C++ component to Visual Studio 2026 18.10 or later.
- The engine's bundled Fab plugin emitted a warning about an undeclared ToolsetRegistry dependency during the build.
- Sprint has saved-move prediction and is checked on loopback. Validation under simulated or real network latency remains pending.
- The standalone first dungeon respawns the player at its entrance. Other development maps retain their original zero-health behaviour. Production difficulty penalties and other-map recovery remain open.
- The loopback Movement Gym and the synthetic co-op admission fixture use development maps. Private session discovery, save-backed admission, and final campaign compatibility remain pending.
- Input rebinding has a Blueprint API and local profile storage. The settings screen, hold/toggle options, and raw mouse-look binding controls are pending.
- Dodge uses server-authoritative movement and has no local prediction, animation, or invulnerability. Its numbers are provisional.
- The remote body is a collision-free primitive placeholder. An animated character mesh and first-person arms remain pending.
- The test enemy needs navigation coverage on any new map. Final enemy animation, health regeneration, advanced spell targeting, and production spell effects remain pending.
- The Withered King's arena minion uses a static Blender model and a retaliation rule for test enemies. Authored animation, production enemy threat handling, and campaign summon mechanics remain pending.
- Fixture Gravity holds and throws one arena stone. The six schools have prototype Niagara visuals. General-purpose Gravity manipulation, campaign ultimate progression and final VFX accessibility and scalability tuning remain pending.
- Entity access rules run in equip and cast paths. The staging creator and campaign saves support permanent binding. Production character creation, broader learning and equipment grants, story corruption consequences, and authored entity introductions remain pending.
- Spell loadouts are session-local. Persistence, progression unlocks, packaging, and high-latency checks remain pending.

- The arena spellbook uses provisional targeting and balance. The two forms use Niagara overlays without full body transformations. The rehearsal ranged strikes still use traces and cosmetic projectiles. The arena-only Void Bolt and Blood Lance use travelling collision projectiles. The summons still use static meshes.
- The four practice FBXs imported with a smoothing-group warning. The models remain editable in Blender and the Unreal import completed.

- The isolated World Partition probe covers intra-map cell activation and unload. Representative regional terrain, co-op travel, persistence, and the three gateway animations are pending. Cross-region party policy remains open.

- Conduit inventory is a staging foundation. The menu uses a simple owned-item selector, with one conduit slot and a provisional 16-item capacity. Physical hand presentation, inventory grid/icons, trade and loot provenance, and final rune and equipment progression are open. Moving a spell in the loadout is still session-local even when its source conduit is saved.

- The standalone practice escape saves through its staging flag. The campaign chapter gate, private session admission and the approved village routing remain pending.
- The [Religions and Factions requirements](ReligionsAndFactions.md) are integrated in the project docs. NPC recognition, hidden reputation, incident persistence and faction reactions still need runtime implementation.
- Campaign Setup previews the current prototype body and abstract entity portraits. The character render still has a dim silhouette in the standalone capture. Appearance customization, final character art and production opening audio remain pending.
- The [Stage 6 magic package](MagicSystem.md) is integrated in design. The current dungeon rehearsal still uses the working practice kit. Introductory casting progression, full corruption variants, persisted spell discovery, conventional cooldown-only NPC casting and fusion gameplay still need integration.

## 2026-12-27 · Introductory campaign correction

The static portrait replaces the temporary rotating mannequin. No rigged character preview, authored hand animation, or final creature art yet. The dungeon remains a development environment with provisional signage, modular repeats, station proxies and simplified lighting. The opening is a real-time set study. Review normal gameplay framing before expanding its art direction.

Starter tuning, tagged remains and spectral susceptibility are provisional. Full per-entity effects, corruption risks, advanced progression, spellbook acquisition, NPC magic and fusions are incomplete. Gravity costs vary with mass while the menu shows the base value. No new network or performance sign-off.

## Single-player demo · 2026-12-27

The preview requires the local Unreal 5.9 editor build. An existing no-class spawn warning is logged on the pawnless opening map. The cinematic uses a small repeated modular set. The fire and atmospheric layers use projected sprites, and the summon uses a static mesh with minor intersections. The portrait, hands, enemies, audio and animation are incomplete. Earlier arena abilities are separate experiments. Campaign progression beyond the surface, village routing and later spells are outside this demo. See [MagicSystem.md](MagicSystem.md) for unimplemented design requirements.

## Tarn study

The water is an opaque, non-colliding visual plane. The island and far slopes are scenery tests, with no navigation, swimming or authored destination. The new fracture and weathering textures share the test kit's original UVs. Large scaled rocks, cliff outlines and repeated silhouettes still need art review. The outdoor skeleton follows with rigid articulated parts and terrain probes. It has no navigation mesh or combat decisions. Check shoulder joins, foot sliding and cloth clipping. The outdoor dummy and stones exercise only the new spell studies. The other school previews still need individual casting behaviour. Older benchmark views intentionally retain the original side studies.
Review TarnLake.png for smooth distant cliff walls and outcrops that appear poorly anchored. Check mesh contact along steep slopes and improve the island footing before extending this dressing approach.

TarnCliffs adds embedded rock masses and an island apron. Some repeated columns still read as geometric from the road. Reflections depend on Lumen settings and viewing angle. The updated skeleton uses rigid pieces with procedural motion. Cloth deformation, natural elbow bends, attack animations, full combat reactions and network animation validation remain open.


## Tarn Adventure playtest, 2026-12-27

Standalone prototype only. The beast still uses a rigid proxy and direct steering can snag on architecture. The firs are decorative with angular sprays. Bone Spear uses a placeholder shaft. Projectile visuals are approximate and the HUD shows the selected wheel spell when firing the separate spear. Physical keys, death/restart, sustained performance, sound and multiplayer were not independently validated. The standalone log warns about editor HLOD builder imports. Distant HLODs have not been validated.


## Tarn beast playtest, 2026-12-27

All three trail enemies share the same silhouette and attack. Playback switches clips directly. Steep ground, close camera clipping, interrupted attacks and the provisional timings need human review. The previous rigid beast remains available as fallback and in separate fixtures.

## Awakening rehearsal

The dusk watch is a short non-canon substitute for the village route. The hooded stand-in moves along a scripted path without a bespoke combat animation. A save before the fall restarts this short scene. An existing character with tutorial progress goes straight to the dungeon. Use an empty slot for the complete introduction.
