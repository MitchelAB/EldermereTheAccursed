# Roadmap

The approved [GDD v1.0](GameDesign.md) is the scope baseline. The [handover roadmap](DevelopmentRoadmap.md) supplies the milestone sequence. This table tracks local implementation and evidence.

The active release path and acceptance target are single-player. Co-op stays in the background with its existing fixtures and architecture.

| Phase | Scope | Status |
| --- | --- | --- |
| 0 | Toolchain, documentation, local Git, C++ project, first editor build | Build, headless project load, and Blender CLI verified. |
| 1 | Handover audit and first-person shell | Complete. Movement, interaction, health and mana, dodge, rebinding foundation, predicted sprint, and the remote-player placeholder passed standalone and one-host/one-client loopback verification. |
| 2 | Data-driven magic and combat | In progress. The four starting fixtures retain single-hit targeting. Equip Fixture Burst to test server-resolved impact area targeting. School, entity, and ultimate access checks are in the current equip and cast paths. All nine named ultimates and documented opening spell roles have arena prototypes. Combat mana recovery is implemented with provisional tuning. Production effects and campaign spell acquisition remain open. |
| 3 | Character creation, corruption, inventory and versioned saves | Standalone campaign setup uses the approved entity definitions, permanent binding, named characters, and three versioned local slots. Campaign staging now grants a data-defined starting kit for each entity. Backgrounds and village routing await the approved package. Corruption has an authority-side event foundation, owner HUD, practice effects and backward-compatible campaign save data. A conduit prototype covers owned pickups, one equipment slot, affinity-checked rune grants and backward-compatible saves. Story consequences, entity presentation, cosmetic customization, broader spell learning and persistent progression remain open. |
| 4 | Quest, dialogue, reputation, travel and UI foundations | Define world and faction IDs, then build reputation and known incident persistence before connecting NPC recognition, dialogue, or trust quests. Use the approved Valemere routes when the authoritative background mapping is available. Add region gates, discovery, shrines and gateways after character persistence. |
| 5 | Cooperative campaign integration, background | Synthetic profile admission is available for targeted listen-server checks. Save-backed sessions and new co-op features are deferred. |
| 6 | Single-player first playable chapter and validation | The Black Dawn opening prototype leads to character creation. Staging rehearses the three entity lessons, corrupted-beast combat and an ordered escape route with persisted practice completion. The authored dungeon, chapter boss, campaign escape and village routing remain open. See [acceptance criteria](FirstPlayableChapter.md). |

The [Arcane Testing Grounds](ArcaneTestingGrounds.md) is a parallel development workstream. It has the modular Blender kit, textured stone and iron, practice controls, Niagara Gravity grab, hold, and throw, prototype spell effects for the six schools, and a Withered King undead companion fixture. Grow practice tools, spell presentation, and representative multiplayer profiling alongside core gameplay.

Atmospheric polish, profiling and world expansion follow working introductory gameplay. The old Forgotten Sanctuary concept remains a historical prototype proposal. The approved chapter uses a background-dependent settlement, forest and abandoned dungeon, with exact content open.


The [Eldermere workstream](WorldGeography.md) has owner-approved blockout envelopes pending representative streaming validation. The isolated 1080p streaming probe passed. Build early region and gateway fixtures, profile a representative blockout, then begin production terrain. Campaign work continues along the existing milestones.

The [Religions and Factions workstream](ReligionsAndFactions.md) is approved at design level. Implementation follows the [dependency order](DevelopmentRoadmap.md#religions-and-factions-implementation-order). The first runtime fixtures should use neutral IDs for unresolved political and cult content.

The [Black Dawn chronology](BlackDawn.md) now governs the opening placeholder and lore continuity. The definitive explanation depends on main story design and belongs to the mandatory quest path. Optional historical discoveries supply extra details.

The [standalone dungeon rehearsal](DungeonBlockout.md) now connects the Black Dawn opening and isolated character setup to the dungeon blockout. The dungeon reuses the verified lesson, beast and escape fixtures. Background-specific village and encounter routing awaits approved source data.

Dungeon tutorial work adds entity-specific physical progression using the existing starter abilities. The next content pass can extend these mechanics into authored routes once designs and visual approval are available. [Entity mechanisms](DungeonBlockout.md#entity-mechanisms)

First-dungeon defeat now returns the player to the entrance so the single-player rehearsal can be retried after a loss. Combat state resets with the room and saved character progress is restored. [Dungeon retry](DungeonBlockout.md#defeat-and-retry)

The isolated escape route now has a provisional surface gate, staircase and exterior landing beyond the existing escape save. Village routing and the final destination remain pending. [Dungeon rehearsal](DungeonBlockout.md#start-a-rehearsal)

Phase 2 Stage 6 begins with the introductory spell catalogue and reusable cast lifecycle. Keep the existing three dungeon routes playable during integration, then validate permanent affinity, spell discovery saves, conventional NPC cooldowns and exactly six fusion recipes in dependency order. [Approved magic package](../magic_system/README.md) · [Implementation audit](MagicSystem.md)

Pause production-intent environment and effects rollout at the [isolated gothic visual benchmark](VisualQualityAudit.md). The owner reviews an actual first-person capture against the [mandatory art direction](ArtDirection.md) before the benchmark's choices are applied to campaign environments. Standalone gameplay and existing proxies can proceed in parallel.

## 2026-12-27 · Introductory campaign correction

Rehearsal now uses the [six introductory spells](MagicSystem.md) and a saved single selection. The next pass should verify each entity's specific Soul and Gravity behaviour, high-corruption consequences and readable real-time casting against the approved package. Continue the first-person art review before wider reuse. Permanent progression, later spell unlocks, NPC casts and fusion work remain open. Village routing remains pending.

## Single-player demo · 2026-12-27

[Playable demo](Demo.md) uses a dedicated local profile. Title screen, historical captions, character selection, introductory effects and the isolated dungeon path are available for owner review. The development arena remains separate. The demo skips village routing. Next priorities are rigged hands, servant movement and attacks, readable spell impact variants and the approved corruption consequences. No story or final presentation sign-off is implied.

## Stage 6 - school visual integration

Void reference approved. Six introductory campaign presentations and six matching contact accents integrated. Seven conventional school treatments available for visual review. Next verify school-specific motion and visibility with the owner, improve three-dimensional trails, implement individual corruption consequences and preserve approved acquisition and entity restrictions. Conventional casting still needs its cooldown-only NPC system. Stage 7 and village routing stay deferred.

## World exploration · parallel development test

[Highland walk](HighlandWalk.md) is playable locally. A generated 320 m square static terrain sample provides a traversal and dressing baseline. Next reproduce the path across adjacent streamed terrain cells and test collision, sightlines, memory residency and frame times in both directions before expanding the regional blockout. Preserve the four approved envelopes. No settlement placement or village routing is implied.

Adjacent terrain collision and release passed in both directions with streamed level instances. Next investigate the 46.31 ms outlier and test visual continuity, streamed props and memory in World Partition. Keep the existing launcher on the continuous ground until the visual comparison passes.

## Walk and Cast

The standalone highland art preview combines the partitioned scenery with 13 selectable presentations and six impact profiles. It runs only with -HighlandMagic on L_HighlandWalk_WP outside Shipping. Next check visibility of short contacts on terrain, run isolated traces for frame spikes, and compare distant foliage and geometry before expanding. Combat, acquisitions and the pending opening village remain separate.

## Highland feedback pass

The tarn extends the northern scenery test and reuses Walk and Cast. Retain the smaller partitioned route for comparisons. Isolated priorities are better shoreline transitions, distant rock silhouettes, refining the rigid servant gait, testing uphill aiming and fast movement, and CPU/GPU tracing under controlled load. The viewer remains outside the campaign. Village routing stays pending.

## Tarn cliffs and additional mechanics

Explore the Tarn uses the new cliff map with an animated lake. The separate study supports two additional provisional mechanics, Void Pulse and Force Repulsion. Next take them through the spell definition, resource and test pipeline while keeping advanced campaign unlocks out of the introductory dungeon. Validate terrain transitions, wet stone, highland follower turning and attack poses before wider use. No new village or story routing.


## Tarn Adventure playtest, 2026-12-27

Standalone encounter route passed. Forest approach, three patrols, fighting servant, ruin book, Bone Spear and trail completion are available via Tarn Adventure.cmd. Keep village routing pending. Next review hand casting, combat feedback, beast locomotion, environmental audio, fir silhouettes and collision before expanding. Waterfalls, weather, loot and broader progression remain separate work.

## Tarn Adventure review

Ground placement correction, skeleton, hand presentation and area spell controls passed standalone checks. Next verify rock edges from underneath, integrate the Blender beast animations and review melee timing. No village routing changes.


## Tarn beast playtest, 2026-12-27

Standalone Tarn beast motion and melee timing passed. Review silhouette, attack readability and ground contact on banks with the owner before expanding the prototype. Village routing is pending.


## Tarn hand and enemy playtest, 2026-12-27

Standalone hand preview, dungeon corruption readout and scarred beast route passed. Existing glove surface study only. Further exposed skin, skeletal changes and blood constructs remain for review. Next combat feedback followed by environmental audio and vegetation collision. Keep village routing pending.


## Trail combat feedback

Trail combat feedback passed. Next verify cast loudness, add environmental ambience and investigate tree trunk collision. Keep routing pending.

## Playable opening bridge

Local single-player demo now includes an interactive awakening between setup and dungeon. Continue with background-dependent routes after approval. All three standalone bond walkthroughs passed. Pending production attacker animation, encounter staging and environmental audio. Preserve the direct rehearsal for focused dungeon checks.
