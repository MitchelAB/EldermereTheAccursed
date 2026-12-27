# Phase 2 Stage 6 — magic system

The [approved package v1.0](../magic_system/README.md) defines 13 schools, 42 Accursed standard spells, 21 conventional NPC spells, 9 entity ultimates, 3 permanent passives and exactly 6 initial-release fusions. The 81 abilities and fusion effects include all 21 shared Soul variations and 14 Gravity variations. Each entity can eventually learn 21 standard spells according to its fixed pool. The package defines mechanics and catalogues. [Numerical balance and implementation decisions remain open](../magic_system/OpenDecisions.md).

## Introductory dungeon

| Entity | Introductory spells | Additional school access |
| --- | --- | --- |
| The Unbound Void | Void Bolt, Gravitational Pull, Soul Strike | Void, Gravity and Soul are its full pool. |
| The Withered King | Raise the Dead, Shadow Lash, Soul Strike | Necromancy, Shadow and Soul are its full pool. |
| The Crimson Sovereign | Blood Lance, Soul Strike | Blood, Gravity and Soul are its full pool. Gravity unlocks later. |

An Accursed initially equips one spell and casts it with both hands. Independent hand casting permanently replaces two-handed casting at an approved progression point whose level remains open. Two additional ability slots unlock separately. One selected ultimate has its own binding and requires progression, mastery and entity story milestones. Charged and sustained casts can be cancelled voluntarily. A conduit rune temporarily replaces the corresponding hand spell. Weapon conduits have no conventional melee attacks. Exact teaching order and unlock levels remain open. [Framework](../magic_system/MagicSystemFramework.md) · [Entity abilities](../magic_system/EntityAbilities.md)

The authored `DA_IntroSpellCatalogue` Data Asset stores six stable IDs, casting and resource rules, introductory acquisition sets and approved variants. It has no numerical tuning or active grants. The asset authoring commandlet completed with zero errors and warnings, and `WarlockStory.MagicCatalogue.Introductory` passed in fresh standalone with NullRHI. The test checks each approved ID, school, cast mode and resource policy, including that Crimson's later Gravitational Pull variant does not grant that spell in the introduction. See the [authoring script](../Scripts/CreateIntroSpellCatalogue.py) and the [standalone report](../Saved/Automation/IntroSpellCatalogue/index.html).

## Current implementation audit

| Requirement | Status and evidence |
| --- | --- |
| Spell data, targeting and authority | Working fixture foundation. Editable definitions drive slot costs, cooldown, targeting, damage, summon settings and effects. The server resolves casts and equip requests, checks resource/cooldown and validates spell access. Single-hit and occluded areas, push and hold/throw, summons, rift pull, root, suppression and empowerment exist. The introduction activates catalogue spells and supports one cancellable charge. General sustained casts and persistent spell fields remain open. |
| Schools and binding | All 13 schools have enum entries. The existing entity allowlist restricts Accursed players to the six Accursed schools and checks primary affinity, required entity, ultimate IDs and staging grants. Permanent binding and separate practice identities already work. No conventional NPC role/catalogue runtime uses the other seven schools. |
| Introductory spells | The six [campaign assets](../Scripts/CreateIntroCampaignSpells.py) use catalogue IDs and entity allowlists. Bolt and Lance travel, Lash and Strike trace, Pull moves physics objects, and Raise charges and persists. Spectral tagging, tutorial remains and passive recovery are development implementations. Enemy coverage, full variants, authored casting animations and corruption visuals remain incomplete. |
| Loadout and progression | One active two-handed spell in the campaign. Four test slots remain in the arena. Independent hands, ability unlocks, ultimate progression and rune overrides by hand are pending. |
| Costs, corruption and passives | Mana, cooldown and combat regeneration work in fixtures. Authority tracks corruption and a provisional entity-based damage curve. Void Hunger restores mana in the tested lethal damage path. Death's Servant boosts controlled undead stats. Forbidden Vitality recovers health on Blood damage. Event attribution and passives require broader path testing. Per-spell corrupt variants, consequences, side effects and high-corruption HP costs for standard Blood spells remain pending. |
| Nine ultimates | All nine have arena assets with the approved names. The fixture test suite exercises them in standalone with selective host/client coverage. These assets simulate basic effects and remain practice-only. Dedicated ultimate equip, unlocks, full behaviours, per-spell risks and final presentation remain pending. |
| Conventional NPC spells | Absent. The AI can be configured as a ranged practice caster, attack by its fixture range and receive temporary Nullification suppression. This is not the 21-spell conventional catalogue, role-based spell selection or independent NPC cooldown scheduler. |
| Fusions, learning and saves | Optional SelectedSpellId restores only an allowed starter. Binding, gates, corruption and equipment persist. Spellbook discoveries, mastery, fusion discovery and runtime remain outstanding. |
| Target filtering, consequences and environment | Existing direct and area spells target practice enemies/dummies and exclude players. Summons use owner attribution in damage and the enemy can retaliate. Physics props, practice puzzle markers and visibility filtering are reusable. Designated living/dead/spectral/team targets, effect-specific accidental/friendly damage, durable ownership and reputation witnesses/evidence are pending. |

Source of truth for existing runtime is the [spell definition](../Source/WarlockStory/Public/WarlockStorySpellDefinition.h), [casting component](../Source/WarlockStory/Private/WarlockStorySpellcastingComponent.cpp), [target and damage effects](../Source/WarlockStory/Private/WarlockStorySpellEffects.cpp), [summons](../Source/WarlockStory/Private/WarlockStorySummonCasting.cpp), [player state](../Source/WarlockStory/Private/WarlockStoryPlayerState.cpp), [campaign save](../Source/WarlockStory/Public/WarlockStoryCampaignSave.h) and fixture [automation guide](Testing.md).

## Conventional schools and corruption

Conventional mages use their own seven schools and cast independently by role, using cooldowns only. The 21 spells cover Infernal, Arcane, Lightning, Illusion, Healing, Protective and Nature. No Accursed mana/corruption simulation is needed for NPCs. Keep targeting limited to designated objects and mechanisms. Illusions are nonphysical, Healing cannot resurrect, Purification cannot remove the Accursed curse/corruption/binding, and Protective magic cannot make a target permanently invulnerable. Licensing, ailment lists, AI timing, services and stacking remain open. [Conventional catalogue](../magic_system/ConventionalMagic.md)

Accursed cast with mana, with corruption effects and risks described separately for each spell. All seven Blood standard spells also cost HP at high corruption. Raise the Dead and Grave Guardian persist until destroyed or dismissed. Blood Sentinel remains temporary. Withering Touch is instant and its proposed vitality recovery still needs clarification. Keep Soul harvesting once per eligible defeated enemy and leave co-op harvesting ownership open. Do not let Rift Step bypass sealed locations, Gravity manipulate incompatible mass/targets, or ordinary magical synergies act as additional fusion recipes. [Approved open decisions](../magic_system/OpenDecisions.md)

## Arena projectile increment

In Arcane Testing Grounds, use `Arcane entity UnboundVoid` or `Arcane entity CrimsonSovereign`, then open **Tab** and equip Void Bolt or Blood Lance. The authoritative cast launches a travelling, swept projectile instead of immediately applying trace damage. World cover stops it, and one contact can damage a practice target or test enemy. A projectile times out at its configured range. The caster owns resource spending, cooldown, damage and any applicable passive feedback. The development assets preserve the existing arena defaults and campaign rehearsal grants.

| Provisional arena value | Void Bolt | Blood Lance |
| --- | ---: | ---: |
| Mana | 14 | 14 |
| Cooldown | 0.9 s | 0.9 s |
| Damage | 23 | 22 |
| Travel speed | 1,200 cm/s | 1,200 cm/s |
| Maximum range | 1,350 cm | 1,350 cm |
| Sweep radius | 5 cm | 5 cm |

The optional meshes are cosmetic. The two original Blender studies imported and were assigned to their arena-only assets at 56.2 cm and 91.6 cm along the travel axis. The server sweeps the separately configured radius. Material and Niagara presentation remains provisional. Corruption fractures and shards, Blood's high-corruption HP cost, canonical two-handed casting and grant timing remain implementation work.

Run `Scripts/CreateIntroSpellCatalogue.py`, `Scripts/CreateIntroProjectileFixture.py`, then `Scripts/ImportStage6ProjectileStudies.py` with Unreal's `-run=pythonscript -NullRHI -Unattended` commandlet. The projectile definition authoring and mesh import each reported zero errors and zero warnings. Run `WarlockStory.IntroProjectiles.Standalone` on `L_ArcaneTestingGrounds` with `-game -NullRHI -Unattended`. It passed affinity, flight before damage, cover, single-hit contact, resource and cooldown checks for the scoped shots. [Standalone report](../Saved/Automation/IntroProjectileStandalone/index.html)

`WarlockStory.IntroProjectiles.Host` and `.Client` passed in independent NullRHI processes on `127.0.0.1:17894`. The client equipped and fired Void Bolt, both peers saw flight and a single damage result, the server charged the client’s mana, and the host’s mana stayed full. This peer check covers Void Bolt's shared projectile path. [Host report](../Saved/Automation/IntroProjectilesListen-20261227-000953-4088/HostReport/index.html) · [Client report](../Saved/Automation/IntroProjectilesListen-20261227-000953-4088/ClientReport/index.html)

The same standalone test passed at 1920 × 1080 with `-RenderOffscreen -NoVSync -WarlockStage6Shots` and `r.ScreenPercentage 100`. It captured both in-flight models at first-person camera height. A second pass also passed with `r.MotionBlurQuality 0` for that review process, sharpening the silhouettes. The default-motion captures remain available for comparison. The courtyard exposure still clips stone highlights and mutes the projectile colors, so production visual approval remains open. [Clear rendered report](../Saved/Automation/Stage6ProjectileFirstPersonClear/index.html) · [Void Bolt](../Saved/Artifacts/Stage6VoidBoltFirstPerson.png) · [Blood Lance](../Saved/Artifacts/Stage6BloodLanceFirstPerson.png) · [Default-motion report](../Saved/Automation/Stage6ProjectileFirstPerson/index.html) · [Default Void Bolt](../Saved/Artifacts/Stage6VoidBoltDefaultReview.png) · [Default Blood Lance](../Saved/Artifacts/Stage6BloodLanceDefaultReview.png)

## Initial-release fusion registry

| Recipe | Required interaction | Availability | Result |
| --- | --- | --- | --- |
| Abyssal Collapse | Void Rift overlaps Gravity Well | Solo or co-op | Persistent attraction and Void damage, ending in implosion weaker than Event Horizon. |
| Kingdom of Rot | Shroud of Night overlaps Field of Decay | Solo or co-op | Persistent darkness and decay for living targets, reducing visibility and Necromancy resistance. Controlled undead are immune to its damage. |
| Crimson Maelstrom | Crimson Eruption overlaps Gravity Well | Solo or co-op | Vortex attracts and repeatedly damages with sharpened blood. |
| Sanguine Singularity | Blood Lance enters active Void Rift | Co-op only | Repeated crimson-purple damage pulses. |
| Oblivion’s Remains | Void Bolt collides with Bone Spear | Co-op only | Area burst of Void and bone fragments. |
| Covenant of Agony | Shadow Grasp and Sanguine Bind affect the same susceptible enemy | Co-op only | Immobilisation and gradual vitality damage. |

On compatible overlap, automatically consume both original effects once and emit one non-fusible outcome. Use average contributing spell strength and average contributing player corruption, with each approved recipe's corruption consequences. Charge no additional mana or HP. Record both contributors as owners and preserve eligible passive and kill credit without duplicating it for one solo owner. Each participating player discovers the recipe in their own spellbook and campaign save. Discoveries grant no restricted school access. Exact overlap tolerances, competing recipe precedence, disconnection ownership, reward and passive policies, and thresholds remain open. Actual responsibility stays separate from witnesses and NPC knowledge, including uncontrolled summons and serious party offences. [Fusion framework](../magic_system/SpellFusion.md) · [Reputation framework](../religions_and_factions/FactionReputation.md)

## Implementation and acceptance order

1. Implemented the introductory catalogue and the first six campaign grants. Keep tuning separate from approved mechanics. All six remain partial implementations.
2. Complete the gaps below before treating the opening as representative. Keep the approved acquisition order open and isolated from pending village routing. Verify interruptions, quest gating, local VFX and all three physical tutorials.
3. Add versioned individual spell acquisition/loadout persistence, compatibility handling for older saves, independent hands/abilities/ultimate progression, safe rune override and per-spell corruption effects. Integration must keep the permanent binding. Preserve authority-owned damage, status, physics and summon ownership, with minimal replicated state and cosmetic-only client effects. Run targeted listen-server checks for owner validation, cancellation, resource use and shared effect state. Campaign co-op admission remains its existing background fixture.
4. Extend reusable effects to the remaining standard spells and ultimates using approved catalogues and known test targets. Build the separate conventional cooldown-only cast source on the same effect resolution without inheriting Accursed resource simulation. Use the existing practice caster and licensed environment fixtures for testing and defer Stage 7 creatures.
5. Add the exact fusion registry after overlapping effect instances, versioned spellbook, attribution and save migration are verified. Check three solo and three co-op-only recipes, invalid overlap or incompatible schools, cancellation, simultaneous overlaps, disconnects, atomic consumption, nonchaining, idempotent credit and save/reload, including separate players' discoveries. Keep provisionally defined ties and credit rules explicit.
6. Retain the existing representative visual benchmark as baseline, then capture actual Stage 6 cast/recovery and impact from first person in the Arcane Testing Grounds before wider art rollout. Test native game and UI feedback, readable conventional vs Accursed effects, reduced flashing, motion and intensity options, and report actual render settings, frame timings, hardware, AI, physics, and Niagara workload. Test a small standalone scene first, then a targeted listen-connection and a representative four-player performance case when that integration is available.

## Existing verification and measurement boundaries

Both Stage 6 baseline runs used `WarlockStory.VisualBenchmark.FirstPerson` in separate offscreen Development Editor processes on Windows 11 with a Ryzen 7 5700X, RTX 5060, and 32 GB RAM. The DX12 viewport was 1920 × 1080 with `r.ScreenPercentage 100`, `r.VSync 0`, and `t.MaxFPS 0`. The test sampled wall-clock frame spacing for five seconds after its two-second warmup.

| Stage 6 baseline view | Frames | Mean frame time | p95 frame time |
| --- | ---: | ---: | ---: |
| Arcane Testing Grounds courtyard | 515 | 9.70 ms | 10.01 ms |
| Isolated gothic visual study | 468 | 10.68 ms | 10.46 ms |

Both automation runs passed. The courtyard sample used quiet practice scenery. The visual study included its looping cosmetic Void Bolt display. The maps and workloads differ, so the results describe those views. The in-flight Void Bolt and Blood Lance screenshots came from separate rendered gameplay checks. The one-client NullRHI run verified replication and authority. Combat load, simultaneous effects, GPU-only cost and four-player performance remain unmeasured. [Arena log](../Saved/Logs/Stage6ArenaBaseline.log) · [Visual study log](../Saved/Logs/Stage6VisualStudyBaseline.log)

[Historical first-person screenshots](VisualQualityAudit.md#isolated-benchmark) show the untouched courtyard and an isolated gothic passage, whose moving Void Bolt is a presentation study. At 1920 × 1080 the prior passage sampled 505 frames at 9.90 ms mean and 10.11 ms p95, and its prior courtyard baseline sampled 561 frames at 8.92 ms mean and 9.01 ms p95. Both are offscreen Development Editor frame spacing with 100% screen percentage and VSync disabled. An earlier quiet courtyard sample recorded 457 frames at 6.58 ms mean and 8.29 ms p95 under its documented separate configuration. These measurements do not validate Stage 6 gameplay, overlapping effects, four-player performance or production art. See the [arena launch and reports](ArcaneTestingGrounds.md).

The [historical fixture checks](Testing.md) cover standalone spellcasting, area, entity/pool rules, passives, arena spellbook, mana recovery, Gravity, summons and dungeon lessons. The authority paths have selective one-host/one-client loopback checks. Stage 6 verifies the introductory catalogue and the two scoped arena projectiles. Fusion, spellbook progression, conventional AI and performance under combined spell workloads remain unverified.


## Introductory spell review · 2026-12-27

| Spell | Current playable behaviour | Required follow-up |
| --- | --- | --- |
| Void Bolt | Instant release with travelling projectile | Purple-black distortion and the corrupted impact rupture |
| Gravitational Pull | Instant impulse on eligible props and test enemies, mass-dependent cost | Spatial disruption, corruption risk and later Sovereign variation |
| Soul Strike | Instant hit with bonus against tagged spectral targets | Entity-specific disruption, decay or vitality effects and corrupted fragments |
| Raise the Dead | Hold, cancel, summon, dismiss. Nearby test remains strengthen the servant | General corpse eligibility, animation, corruption behaviour and hostile disobedience |
| Shadow Lash | Medium-range instant hit | Articulated tendril presentation and unintended lashes under corruption |
| Blood Lance | Travelling projectile and Forbidden Vitality recovery | High-corruption health cost, uncontrolled shards and final liquid motion |

These are the gaps in the introductory pass. The other 36 standard spells, conventional catalogue, ultimates, passives and fusions retain their separate implementation status above. The arena's existing prototypes do not count as completed campaign spells.

## Single-player demo · 2026-12-27

All six starters now have distinct temporary presentations. Void Bolt has a violet rotating wake and fracture marks at contact. Blood Lance adds a crimson coil, gold filaments and falling spray. Shadow Lash has a dark curving tendril and a crimson edge. Gravitational Pull contracts toward the caster. Soul Strike spins pale strands with an entity accent. Raise the Dead has a charge ring, rising bone shapes, smoke and an armoured servant. These visual variations are independent of the still-pending gameplay differences listed in the audit. Full animation, corruption branches, accessibility controls and final VFX budgets remain open.

## School art integration - 2026-12-27

| School | Introductory or review treatment | Current use |
| --- | --- | --- |
| Void | Dark core, violet filament wake, brief discharge | Void Bolt |
| Blood | Tapered moving crimson ridge, liquid tail and gold edge | Blood Lance |
| Necromancy | Weathered ivory ribs, charcoal recesses and crimson mist | Raise the Dead charge and release |
| Shadow | Torn charcoal lash, muted crimson edge | Shadow Lash |
| Gravity | Inward pressure and curved particle streams | Gravitational Pull |
| Soul | Pale spiritual filaments with the existing entity accent | Soul Strike |
| Infernal | Rising flame and embers | NPC visual study |
| Arcane | Silver-blue geometric seal | NPC visual study |
| Lightning | Branching drifting discharge | NPC visual study |
| Illusion | Violet-silver optical interference | NPC visual study |
| Healing | Soft warm ascending light | NPC visual study |
| Protective | Translucent shield tracery | NPC visual study |
| Nature | Thorny growth and sparse leaves | NPC visual study |

Six separate contact accents provide visual feedback. The regular Void contact has no persistent tear. A corruption-specific spatial rupture, as well as the per-spell corruption behaviours in the catalogues, still needs implementation. These are school-level studies and six playable starter presentations. They do not complete the advanced catalogue, 21 conventional NPC casts, passives, ultimates or six fusions.

## School impact review

The six Accursed impact profiles now have distinct motion studies. Use the optional contact phase run in Testing.md to compare four synchronized frames per school. The gallery offers an optional centre zoom and links to full 1080p frames. The approved Void benchmark remains the style reference. Only contact presentation changed. Review actual impact timing, depth against irregular surfaces and readability when multiple effects overlap before sign-off.

## Flight presentation and first summon

The owner identified the longitudinal projectile card and flying ribcage during Walk and Cast. Void and Blood now have centred, foreshortened flight views in the outdoor viewer and standalone campaign intro. The benchmark retains its original inspection samples. The level-one Necromancy example is Raise the Dead. The outdoor viewer places its seal on the ground and raises one existing grave servant. G dismisses it. The demo uses no gameplay grant or damage for this preview. The separate Withered King campaign cast retains charge, mana, affinity and actual servant simulation. Keep Shadow Lash available and the exact teaching order open.

## Additional outdoor spell studies

Void and Blood firing views received owner approval. Shadow and Soul have separate axial Niagara presentations for the outdoor viewer and standalone introductory campaign, preserving the approved school palettes. The old stationary samples are still available. Shadow Lash and Soul Strike retain trace-based gameplay.

HighlandSpellStudies isolates two further mechanics behind standalone, authority, map and local viewer checks. Void Pulse propagates radially to visible owned practice dummies. Force Repulsion checks angle, distance, occlusion and mass before applying impulses to owned test stones. T replaces these transient targets. Range, timing and strength are provisional. This validates only the basic mechanics. The two spells still need campaign definitions, approved unlocks, costs, corruption branches and applicable entity variations. They remain outside the six starter spells.


## Tarn Adventure study

The local outdoor study samples Void Bolt, Blood Lance, Gravitational Pull, Shadow Lash, Soul Strike and Raise the Dead. Mana and cooldowns come from introductory assets. The independent viewer permits trying different schools on an unbound test pawn. Bone Spear uses provisional single-target projectile tuning, 16 mana and a 1.15 second cooldown. The book unlock lasts until the level restarts. No new campaign spells, fusion recipes or changes to approved access.
