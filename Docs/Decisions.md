# Decisions

| Decision | Rationale |
| --- | --- |
| Base the project on installed UE 5.9.0 | Use the available local engine and matching C++ target defaults. |
| Start with one native runtime module and a blank project | Keep the foundation small and build the first-person controller deliberately in Phase 1. |
| Plan for standalone and listen-server authority | Share gameplay rules from the first feature and add session services when requirements are known. |
| Start with DX12, software Lumen, and TSR | Establish an initial Windows rendering baseline for later profiling. |
| Keep project content under `Content/WarlockStory/` | Give game-authored assets a stable Unreal content root. |
| Adopt the owner-approved GDD v1.0 for creative scope | The private 1–4-player model and 13 magic schools replace earlier provisional counts. Conventional melee is outside scope. Exact entities, backgrounds, spells and final art are open. |
| Keep the current C++ module and movement gym | Preserve the verified standalone shell. Treat the stations and balance values as non-canon fixtures for standalone and loopback tests. |
| Replicate current health and mana to the owner | The current HUD needs personal resource state. Other players' status and revival presentation will have separate requirements. |
| Start dodge with an authoritative Character Movement root-motion source | Reuse swept movement and network correction. Q and the movement tuning are prototype defaults. |
| Keep bindings in Enhanced Input user settings | Preserve local preferences independent of character and campaign data. Stable mapping names connect future UI with existing controls. |
| Carry sprint requests in Character Movement saved moves | Predict the requested speed locally and use the same move input on the server and during correction replay. |
| Use engine sphere primitives for the remote-player placeholder | Validate visibility and movement without committing to a character model or adding collision. |
| Start Phase 2 with one data-defined primary spell and a trace fixture | Prove mana, cooldown, targeting, and replication using the existing player systems. Fixture Bolt is non-canon and its debug tracer is replaceable independently of gameplay. |
| Use two numbered ability slots alongside the hand slots | Follow the GDD's separate keybound abilities while reusing authority, shared mana and per-slot cooldowns. The default bindings and fixture spells are provisional. |
| Use direct steering and a data-defined damage-type resistance for the test enemy | Verify detection, attacks, leashing, and damage behavior before investing in encounter navigation and enemy content. |
| Swap equipped spells in a runtime loadout | Keep one copy per slot arrangement when moving an equipped spell. Checking both cooldowns on the authority keeps swaps from resetting cast limits. |
| Use Recast path following for the navigation fixture | Support obstacle routing and a brief configurable search at the last visible position. Keep detection, pursuit, attacks, and return on the authority. |
| Preview accepted casts with local emissive effects | Show cast, travel, and impact stages using the existing cosmetic network event and spell tint. Use a project-authored material for the fixture. |
| Add Fixture Burst to the available loadout | Exercise radial targeting, cover, cooldown and replication while preserving the four original starting spells. |
| Adopt the approved Ancient Entity Framework v1.3 | Preserve the exact three affinity pools and keep binding and permissions on Player State. Store practice selection separately from the permanent campaign entity. |
| Author a separate arcane practice map and Blender kit | Keep reusable geometry, scripts and FBXs together. Test encounter layouts and network mechanics ahead of production content. |

- Approved Eldermere topology and regional identities come from [World Geography and Kingdoms v1.0](../world_geography/README.md). The owner approved the [first blockout envelopes](WorldGeography.md) pending representative streaming validation. Valemere is 5 × 4 km, Gravenwald 4 × 5 km, Aethermoor 4 × 4 km, and Caelrath 6 × 6 km. Exact borders, locations, travel policies, and final architecture remain open.
- Adopt the [approved Religions and Factions v1.0 framework](ReligionsAndFactions.md) as additive to GDD v1.0. The three denominations refer to the existing entities. Reputation rule 17 controls permanence and limits it to major story decisions. Distinguish actual ownership, NPC knowledge, and party consequences. Record a design approval for the behaviour only. Implementation contracts and numerical policy remain proposed.
- Adopt the [Black Dawn and Ancient Mythology v1.0 framework](BlackDawn.md). It fixes the date at 15 years before the campaign, Everlight as the origin, the single night, the brief black sunrise and restored sunlight, and the first Accursed appearance. Mandatory main quests provide the definitive explanation after the protected details are authored. Optional lore adds historical detail.
- Prioritise the single-player campaign for implementation, art, and feature acceptance. Keep the verified listen-server fixtures and authority-compatible foundations in the background. Defer production co-op work pending a change in priority.
- On defeat in the first dungeon, respawn at the dungeon entrance. Saved practice progress is retained in the standalone rehearsal, while the active encounter resets. Final difficulty-specific death penalties elsewhere remain open.

## 2026-12-27 · Introductory campaign correction

Use a single active spell in the introduction. The first offered choices are provisional and do not establish a canonical acquisition order. Preserve the independent arena harness. Use a rendered Blender costume study until a rigged character can replace it. Treat the crypt and opening as limited look development, pending visual review.

## Single-player demo · 2026-12-27

The title uses Everlight and the approved black sun as an atmospheric composition. Its set dressing, soundtrack, framing and caption language are provisional. It adds no explanation of the catastrophe. Standalone demo slots are local to the fixed rehearsal GUID in the launcher. The demo intentionally retains the testing grounds as a separate development-only route.

## Eldermere audio options and title · 2026-12-27

The owner selected **Eldermere: The Accursed**. Use this name on player-facing screens and the launcher. Keep WarlockStory as the module, asset path, project and save namespace. The original launcher forwards to Play Eldermere.cmd. No save migration is required.

## 2026-12-27 - Void art approval and scope

The owner approved the first-person Void test as the art reference for all Void magic. Other schools receive distinct candidates at the same quality bar. Keep their gameplay identity, affinity restrictions and provisional balance intact. Conventional studies demonstrate appearance only. The review launcher cannot unlock spells or save progression. Acceptance of the Void style does not imply final approval of environment assets, the other schools, or every individual spell.

## Tarn presentation decisions

Owner accepted the Void and Blood flight profiles. Preserve those materials while independently tuning the remaining schools. Keep the broader study art selectable without granting spells. The standalone intro uses the same forward profiles for Shadow and Soul while preserving their trace targeting. The viewer uses an articulated local body with terrain checks. The standalone dungeon attaches the same visual parts to its authoritative pawn without transferring navigation or damage to the mesh. These are development presentation choices.


## Village preview isolation

Use the approved profession mapping in VillageRouting.md. Keep village entry opt-in for the demo until replacements for proxy characters and route-specific dungeon spaces are reviewed. Preserve the previous watch encounter and isolate the village slots. The historical opening can be reviewed offline. The robbery stays in live Sequencer so village and bond can vary. Visual dressing has no blocking collision or gameplay authority.


### Campaign tutorial and flight

Owner direction extends the automatic awakening sequence through flight and collapse, superseding the earlier player-controlled stretch between manifestation and fall. Control returns for the dungeon lesson. Keep the development blockout and its tools separate from the chapter. A temporary shared Valemere overlook demonstrates the outdoor reveal. Its layout, landmarks, opponents and placement are provisional. No final regional exit routing or Stage 7 enemy design is established.


### Character-first prologue

Owner direction places the Black Dawn after confirming a new character. Begin story opens the shared creation and load panel. Starting the new character saves the binding and chosen spell before travel. A previously loaded character skips the film. A local British male timing voice is provisional. No narrator identity or new historical facts are established.


### Black Dawn narrator selection

The owner chose audition A (The Old Storyteller) for the opening. Retain the audition edit and existing shot timings. The choice establishes no narrator identity or canonical pronunciation.


### Chapter review

Keep the village preview as the fresh-start path and LaunchChapter.ps1 as the persistent rehearsal. Keep the watch fixture available separately. Respect saved display settings in all three. Preserve the cinematic flight requested after the original village handover. Treat player-controlled flight as a documented difference until the chapter is reviewed. No story, balance, save schema or spell access changes.


### Three first dungeon studies

Keep one First Passage traversal shell for the first village art pass. Select architecture with the profession route, never the bond. Preserve the authored lesson prop selection and physical seals. Geometry, timing and mood remain adjustable. Review sightlines and traversal before introducing divergent floor plans or changing level travel.
