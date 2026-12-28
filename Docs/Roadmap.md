# Roadmap

The approved [GDD v1.0](GameDesign.md) is the scope baseline. The [handover roadmap](DevelopmentRoadmap.md) supplies the milestone sequence. This table tracks local implementation and evidence.

The active release path and acceptance target are single-player. Co-op stays in the background with its existing fixtures and architecture.

## Current acceptance queue

1. All three standalone First Passage walks passed on separate profiles at 1720 x 720. Review highlights, guard visibility, melee timing and the revised HUD at 3440 x 1440 on the physical display. Recheck the stretched surface near the beast altar.
2. Verify the complete opening through escape for each representative route. The 21 picker checks cover assignment. These three continuous walks begin at dungeon spawn.
3. Test death, same-session character switching and reload into the meadow for each bond. Check that saved escape progress, identity, starter choice and eligibility survive.
4. Review the three dungeon identities and [Valemere exit brief](ValemereExitBrief.md) before expanding beyond the shared exterior. Keep further Stage 6 work in [dependency order](DevelopmentRoadmap.md). Stage 7 remains on hold.

## Local status

| Phase | Scope | Status |
| --- | --- | --- |
| 0 | Toolchain, documentation, local Git, C++ project, first editor build | Build, headless project load, and Blender CLI verified. |
| 1 | Handover audit and first-person shell | Complete. Movement, interaction, health and mana, dodge, rebinding foundation, predicted sprint, and the remote-player placeholder passed standalone and one-host/one-client loopback verification. |
| 2 | Data-driven magic and combat | In progress. The four starting fixtures retain single-hit targeting. Equip Fixture Burst to test server-resolved impact area targeting. School, entity, and ultimate access checks are in the current equip and cast paths. All nine named ultimates and documented opening spell roles have arena prototypes. Combat mana recovery is implemented with provisional tuning. Production effects and campaign spell acquisition remain open. |
| 3 | Character creation, corruption, inventory and versioned saves | Three local slots, permanent bond, seven professions, deterministic village selection, one starter choice, corruption events and a staging conduit prototype. Wider learning, customization, equipment and story consequences remain open. |
| 4 | Quest, dialogue, reputation, travel and UI foundations | The village table is approved. Confirm stable world and faction IDs before persistent incidents and NPC recognition. Keep gateway tests separate until regional streaming and travel are verified. |
| 5 | Cooperative campaign integration, background | Synthetic profile admission is available for targeted listen-server checks. Save-backed sessions and new co-op features are deferred. |
| 6 | Single-player first playable chapter and validation | Partial. Setup precedes the prologue, profession route, awakening, collapse, three dungeon studies on shared collision, route beast and meadow. Verify the other continuous walks, outdoor reloads, full route saves, retry and display behaviour. Separate floor plans, settlement art and the full world handoff remain open. [Acceptance criteria](FirstPlayableChapter.md) |

The [Arcane Testing Grounds](ArcaneTestingGrounds.md) is a parallel development workstream. It has the modular Blender kit, textured stone and iron, practice controls, Niagara Gravity grab, hold, and throw, prototype spell effects for the six schools, and a Withered King undead companion fixture. Grow practice tools, spell presentation, and representative multiplayer profiling alongside core gameplay.

Atmospheric polish, profiling and world expansion follow working introductory gameplay. The old Forgotten Sanctuary concept remains a historical prototype proposal. The approved chapter uses a background-dependent settlement, forest and abandoned dungeon, with exact content open.


The [Eldermere workstream](WorldGeography.md) has owner-approved blockout envelopes pending representative streaming validation. The isolated 1080p streaming probe passed. Build early region and gateway fixtures, profile a representative blockout, then begin production terrain. Campaign work continues along the existing milestones.

The [Religions and Factions workstream](ReligionsAndFactions.md) is approved at design level. Implementation follows the [dependency order](DevelopmentRoadmap.md#religions-and-factions-implementation-order). The first runtime fixtures should use neutral IDs for unresolved political and cult content.

The [Black Dawn chronology](BlackDawn.md) now governs the opening placeholder and lore continuity. The definitive explanation depends on main story design and belongs to the mandatory quest path. Optional historical discoveries supply extra details.

The [standalone dungeon blockout](DungeonBlockout.md) retains the original lesson, beast and escape fixtures. [Village routing](VillageRouting.md) is approved and uses First Passage.

Dungeon tutorial work adds entity-specific physical progression using the existing starter abilities. The next content pass can extend these mechanics into authored routes once designs and visual approval are available. [Entity mechanisms](DungeonBlockout.md#entity-mechanisms)

First-dungeon defeat now returns the player to the entrance so the single-player rehearsal can be retried after a loss. Combat state resets with the room and saved character progress is restored. [Dungeon retry](DungeonBlockout.md#defeat-and-retry)

The old blockout ends at a landing. The village rehearsal continues into a shared prototype meadow. [Final approach decisions](ValemereExitBrief.md) are open.

## Historical milestone notes

The following entries record the state at each pass. Earlier village holds and the watch scene were superseded by the [approved route table](VillageRouting.md). Use the queue above for current priorities.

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

Standalone encounter route passed. Forest approach, three patrols, fighting servant, ruin book, Bone Spear and trail completion are available via Tarn Adventure.cmd. Next review hand casting, combat feedback, beast locomotion, environmental audio, fir silhouettes and collision before expanding. Waterfalls, weather, loot and broader progression remain separate work.

## Tarn Adventure review

Ground placement correction, skeleton, hand presentation and area spell controls passed standalone checks. Next verify rock edges from underneath, integrate the Blender beast animations and review melee timing. No village routing changes.


## Tarn beast playtest, 2026-12-27

Standalone Tarn beast motion and melee timing passed. Review silhouette, attack readability and ground contact on banks with the owner before expanding the prototype.


## Tarn hand and enemy playtest, 2026-12-27

Standalone hand preview, dungeon corruption readout and scarred beast route passed. Existing glove surface study only. Further exposed skin, skeletal changes and blood constructs remain for review. Next combat feedback followed by environmental audio and vegetation collision.


## Trail combat feedback

Trail combat feedback passed. Next verify cast loudness, add environmental ambience and investigate tree trunk collision.

## Playable opening bridge

Local single-player demo now includes an interactive awakening between setup and dungeon. The later village pass supersedes this watch fixture. All three standalone bond walkthroughs passed. Pending production attacker animation, encounter staging and environmental audio. Preserve the direct rehearsal for focused dungeon checks.

## Tarn trail regression

Standalone trail combat, loop attachment and 121 trunk clearance checks passed. Next verify ambient transitions, perceived spell volume and the effects slider by ear, then review steep-bank traversal. Await the owner's new village routing and awakening specifications before revising those scenes.

## Tarn bank access

One dry shore route passed in Explore the Tarn and Tarn Adventure. Next assess the remaining exposed banks, return-route visibility in shadow and first-person audio balance. The campaign village and awakening handover is still pending.


## Village visual pass and verification

Village routing supersedes prior holds. Local rehearsal passed through the first cast in all three villages with one bond each. All 21 picker combinations checked. Next profile the robbery with GPU timings, improve the rigid character performances and replace the plain dungeon fixtures. Verify route-specific encounters through escape and recovery. Dedicated crypt, fortress and flooded settlement layouts await further design. Stage 7 stays on hold.


## Cast and boss rehearsal

Both village performers have distance-driven strides and timed gestures. The first target and stag study are in the dungeon. Next prioritise a jointed stag gait and charge, creature materials at contact distance, guide foot placement and character faces. Then revisit the ram and spider silhouettes and the remaining block-shaped resource stations. Continue to defer Stage 7 design.


## Chapter visual follow-up

The stag has a weighted gait, strike and fall prototype. The ram and spider have revised model studies and have each passed the isolated victory test. New hooded head studies and paired carved fonts are present in the village rehearsal and the shared dungeon respectively. Next check hoof sliding and attack contact from the side, rig the other two creatures, improve the guide's facial proportions and gestures, and assess skin and hair under local lighting. Continue profiling toward 60 FPS and keep Stage 7 content design on hold.


## Ram, spider and village performance

Ram and spider now have weighted procedural motion, verified through the dungeon combat fixture. Paired blink meshes, a guide glance, two carved altars and non-overlapping encounter health are integrated. Next validate combat spacing at the muzzle and chelicerae, test diagonal approaches, and check irregular floor contact. Improve conversational gaze, hair and skin at close range and replace the glowing placeholder on the conduit pedestal. Retain the shared practice layout until route-specific plans are approved. Keep Stage 7 design on hold.


## Chapter attack spacing and surface detail

Completed the two-approach combat checks for the three village encounters and placed the caged conduit and paving in the shared dungeon. Added face detail levels and the mantle. Next check irregular-floor contact, close player push-in, lower camera angles at spider fang height, and the ram's bright keratin under dungeon lighting. Check head transitions and sleeve fit in motion before replacing existing sleeves. Keep the current encounter layout provisional and Stage 7 reserved.


## Creature surfaces and support

Integrated pelt, horn and chitin materials, per-foot height compensation, sleeve detail and carved conduit supports. Verified raised rear contact for each rig. Next cover moving slope transitions and edge cases, spider framing and initial shader readiness, then review skin response and LOD transitions under village lighting. Retain the shared encounter layout and defer Stage 7 content.


### Chapter selection

Manual chapter sessions have their own persistent three slots. Origin arrows show the profession and its village, entity portraits stay selectable until binding, and the primary chapter button names the destination. Keep the chapter rehearsal separate from normal campaign saves. Future work includes a smoother return to the slot selector and more distinct village artwork as settlement production advances.


### Surface handoff

The surface landing remains the playable boundary pending a Valemere destination. Its approach and landing barriers have been raised. Use [the exit brief](ValemereExitBrief.md) to settle the first landmark and objective for each route. Build the provisional road and terrain separately, then validate traversal, streaming and save restoration before replacing the landing.


### First Passage playable prototype

Local scope includes the attack and automatic flight, breaking ground, a bond-specific spell puzzle, guarded gallery, existing beast encounter and an outdoor reveal via the north stairs. Next verify an uninterrupted fresh run and escaped-save resume for every profession and bond, tune guard encounters and finish terrain collision before wider regional production. The temporary vista does not establish final world coordinates or enemy content.


### Proposed village cast benchmark

Evaluate one rigged speaking villager with a fitted period outfit and natural gaze. Reuse the same rig across distinct face shapes, ages, clothing layers and head coverings. Compare a small group with reduced-detail background characters at fixed 1080p settings in the test grounds before wider deployment. Keep the current village performer fallback and check hand, neck, dagger, camera and animation alignment during the assault. No new canon roles assigned.


### Chapter polish

Character-first Black Dawn playback, provisional voice cues and graded building sites implemented. Pending review of voice performance, mix and pronunciation. Check the approach on foot before settlement production.


### First-person visual review

Review the rain court as a standalone companion to the Arcane Testing Grounds. Keep the original benchmark and campaign unchanged until owner review. Next check the hood on the isolated villager, then assess spell contact, animation and tutorial readability during a complete first chapter run. Preserve the brighter outdoor reveal.


### Opening and water boundary

Owner authorised carrying the Rain Arch direction into the Black Dawn prologue. Retain separate lighting for the sunrise and return of normal daylight. The foggy water perimeter is a boundary for the preview court only. Continue villager motion and costume checks before wider character deployment.


### Campaign escort

The standalone neutral head and rain hood are a playable interim step. The separate attacker study and initial procedural facial animation are integrated. Follow with a rigged face, shoulder clearance checks, performance and LOD checks.


### First Passage combat readability

In progress. Review the articulated gallery guard, dodge timing, hit recoil and warm to cool light transitions from the player camera. All attack timings and presentation are provisional. Keep final enemy designs pending the separate creature package.


### Gallery review result

Western guard tested in first person. Next check ordinary walking through the full gallery, both guards with the summoned ally, spell contact and recovery, then the stair transition to daylight. Review pose quality and hand silhouette across other FOVs before accepting production art.


### Dungeon to meadow

Continuous Withered King farmer walkthrough verified from dungeon spawn through the escape on foot. Next review the dark gallery turn and extend traversal coverage to the other entity lessons and boss variants. The Vale remains a prototype.


### Local graphics settings

Pause display controls implemented and tested offscreen at 3440 × 1440 and 1280 × 720. Review exclusive fullscreen, monitor-specific modes and sync on a physical display. Keep the original sound panel available independently.
