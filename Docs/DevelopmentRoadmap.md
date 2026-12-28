# Development roadmap

The [development status](DevelopmentStatus.md) and [design integration audit](DesignIntegrationAudit.md) record the earlier baseline. The [local roadmap](Roadmap.md) tracks current verification. The owner approved the village table and all three routes are in rehearsal.

The standalone campaign is the active priority. Continue through the opening, character identity, authored introductory chapters and core campaign systems in standalone. Retain co-op fixtures and revisit multiplayer features when reprioritised. Routine feature acceptance follows the single-player path.

| Priority | Milestone | Current status | Exit evidence |
| --- | --- | --- | --- |
| 0 | Design baseline and reproducibility | GDD v1.0, the five content packages and [village handover](VillageRouting.md) are recorded. Individual background histories remain open. | Preserve source packages and repeatable build and test records. |
| 1 | First-person shell | Movement, camera, dodge, digital rebinding, predicted sprint, interactions and resource replication are verified in the fixture. | Retain standalone and one-client loopback regressions. Carry known presentation and high-latency gaps forward. |
| 2 | Data-driven magic and combat | Six introductory spells in entity kits. Separate practice and visual studies cover additional mechanics. | Verify variants, corruption and persistent discoveries before broader spells, conventional cooldown-only NPC casting and the six fusions. [Stage 6 integration](MagicSystem.md) |
| 3 | Character identity and saves | Three permanent bonds, versioned slots, saved professions, starter choice and a conduit fixture. Appearance customization and production equipment remain open. | Retest save ownership, route, selected spell and story gates after travel, death and character switching. |
| 4 | Single-player first playable chapter | Creation, prologue, three villages, involuntary awakening and collapse lead to a shared traversal layout with three architectural variants, lessons, route beasts, escape and a prototype meadow. | Extend the three continuous walks and verify the full chapter and persistence across the 21 combinations. Complete village-specific dungeon art and environments. |
| Background | Cooperative campaign integration | The separate admission fixture evaluates synthetic pre- and post-escape profiles, using chapter equality and existing entity binding. Campaign save-backed admission and session discovery remain deferred. | Preserve the tests and provisional policy. When reprioritised, verify the approved co-op requirements and private campaign join after escape. |
| 6 | Eldermere world, gateways and travel | Topology and blockout envelopes approved. Same-map streaming probe passed. Gateway practice map compiled and saved; gameplay untested. | Verify all three gateway identities, unbound and story-gate rejection, landing, interruption, peer presentation and persistence. Profile representative Valemere at 1080p, including VRAM, then adopt architecture after the cross-region co-op policy is approved. |
| 7 | Narrative, RPG, UI and production-quality validation | Basic HUD and spell panel exist. Religions and factions approved at framework level. Reputation and NPC reaction implementation are pending. | Verify quests, dialogue, reputation and knowledge separately, inventory and progression, accessibility, controls, original sound and visual assets, and a packaged first-playable run before world expansion. |

The Arcane Testing Grounds remain a parallel development workstream for fixtures, procedural Blender assets, VFX and network tests. Gateway and streaming work advance as isolated experiments until character/story state and cross-region travel rules are ready. Production terrain remains gated on representative streaming evidence, with the size envelopes already approved.

### Phase 2 Stage 6 magic dependencies

Start with approved introductory spell data, server-owned casts and eligible target handling. Verify the replacement against all three dungeon routes before changing their live kit. Add reusable corruption behaviour and individual discoveries before broadening the catalogue and introducing the separate cooldown-only conventional cast source. Implement the six fusion recipes after persistent overlap handling, spellbook saves and attribution are available. Test the first production-intent spell presentation in the Arcane Testing Grounds before any broader art pass. [Stage 6 acceptance order](MagicSystem.md#implementation-and-acceptance-order)

### Religions and factions implementation order

1. Keep the chapter work and separate campaign admission milestone on course. Reuse existing permanent character IDs and define stable faction, settlement and kingdom keys alongside authored world and narrative data. Use named denomination records from the package and explicitly provisional fixtures for other factions.
2. Capture authoritative action responsibility and evidence separately. Establish independent reputation scopes, ordinary recovery, and a versioned incident record. Verify older save migration and record restoration before regional persistence and travel tests.
3. Add settlement-local sharing, later external propagation, and NPC recognition. Verify evidence-based identification, divergence between factions and resilience when regions unload. Use a provisional policy until delays and evidence mechanics are approved.
4. Add co-op initiator evaluation and serious-offence fallout once campaign party membership is authoritative. Verify independent reputation, hidden scores, and caster attribution with one host and one client before expanding player count.
5. Connect outcomes to dialogue, behavior, access, journal, trust quests and temporary political alliances. Author denomination encounters, regional factions and unstable rituals when their world and story dependencies are ready. Follow the [approved integration](ReligionsAndFactions.md) and the [proposed architecture](ArchitectureProposals.md).

### Black Dawn narrative dependency order

The visual workstream now has an explicit approval milestone. Audit the current content, benchmark a small gothic space in Unreal, record screenshots and a bounded performance sample, then seek approval before producing additional campaign art. [Art direction](ArtDirection.md) · [Visual quality audit](VisualQualityAudit.md)

1. Maintain continuity across the GDD, geography, religious perspectives, chapter outline and placeholder material. Development of the shell, admission and world fixtures proceeds in parallel.
2. Use the approved historical beats for an opening placeholder. Preserve the failed kingdom's late-game access and all introduction routing requirements. Keep exact scenes, assets, and reserved narrative material open.
3. Establish quest and knowledge foundations before writing revelations. When main story decisions are supplied, author the definitive explanation on the mandatory path. Add optional archives, testimony and discoveries afterwards or in parallel without making them prerequisites. [Continuity and protected decisions](BlackDawn.md)


## Starting village handover

[VillageRouting.md](VillageRouting.md) now governs the opening. First validate the profession picker, saved route, live manifestation, escape and first controlled cast. Then verify the full lesson, boss defeat, death recovery and escape on each route. Review character animation, trail readability, lighting, village-specific dungeon spaces and profiling before expanding. Keep Stage 7 on hold.
