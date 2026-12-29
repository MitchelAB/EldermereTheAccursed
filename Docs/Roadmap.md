# Eldermere The Accursed development roadmap

## Solo v0.3 review build · 29 December

- 3.0 delivered [private ZIPs](PrivatePlaytests03.md) for both frozen game revisions. WAN and clean machine testing still require human verification.
- 3.1–3.4 implemented the [road and hub](Beyond.md), quest, two optional fight patterns across three sites, commerce and gated second spell. [Map for reviewers](CrossingLayout.svg).
- 3.5 packaged and under review. See [test results](Review03.md) for measured limits. Further art, audio, route and controls review remains open. No broader campaign or multiplayer work authorised.

## Consolidated v0.3 submission

Consolidated owner v0.3 package: [active requirements](GameDesign/playable_demo_v0.3/README.md) now include compact standalone compressed tester ZIPs (not development directory), defined environmental detail, limited randomised authored-site encounters, and usable UI with original/verified free licensed icon assets. Package frozen v0.2.3/MP v0.0.1 first, then proceed with bounded solo world population and progression for both bonds. Preserve existing mechanics, prior builds, save isolation and multiplayer branch. No wider scope or merge; pending human acceptance remains.

## Active 29 December milestone

Owner requests [external tester distribution and bounded v0.3 world population](GameDesign/playable_demo_v0.3/ReleaseAndPopulation.md) now. This releases the previous v0.3 gate only for this package; preserves v0.2.3 visual/audio acceptance and MP external tests as pending. Package both frozen builds first, then populate current Valemere on main for both bonds; retain isolated MP branch and archive. No wider scope or merge. Earlier gate wording is historical where conflicting.

## Current two-track review — 28 December 2026

[Consolidated development review](DevelopmentReview023MP001.md): main v0.2.3 (d14906ef85c4e8c3bb95eda2c3176ad948d4a221) and isolated multiplayer v0.0.1 (55fcad913e2889d14b53645c943da573d571f7c2) verified at implementation baseline. Both ready for owner review; real LAN/WAN/UPnP pending. Priority: owner solo playtest and trusted remote preview validation, targeted 183 ms hitch diagnosis and remaining recovery checks; then v0.3 only on owner go-ahead. Do not merge preview into main; preserve archive and prior builds. Multiplayer exception applies only on dev/multiplayer-preview. No new scope authorised by review.

**v0.2.3 • owner playtest** — [Windows build and verification](Playtest023.md). Both bonds reach the settlement. Review choreography, the fracture and landing, organic Drain audio, discovery, wardrobe and the isolated frame hitch. Keep wider v0.3 work on hold.

## Latest v0.2.3 owner feedback

Owner requests [v0.2.3 cinematic, audio, world map and Accursed robes refinements](GameDesign/playable_demo_v0.2/PresentationAndWorldMap023.md): believable collapse/fall, revised first encounter storyboard, organic Sanguine Drain rush, full-screen world map with persistent discovery fog, guaranteed large-hood robes after first boss for both bonds. Implement now, preserve current gameplay and exploration. Full world map supersedes earlier deferred-map scope; robes supplement existing boss reward, not a new progression gate. Wider v0.3 gate remains.

## Previous release · v0.2.2

Packaged the second bond and the Valemere exploration extension. [Playtest guide](Guide022.md) · [Evidence](Review022.md). Both campaigns reach the same resident. Traversal continues beyond the study on a provisional kilometre-square landscape. Height, decoration, entrances and route positions are subject to owner review.

Next, gather feedback on Sanguine Drain contact, the living seal, return navigation, crossing visibility, rough terrain and camera occlusion. Additional content remains on hold. The 5 × 4 km regional planning envelope is unchanged.

## Owner exploration expansion request

Owner explicitly authorises [Valemere free exploration expansion](GameDesign/playable_demo_v0.2/ValemereExplorationExpansion.md) now: larger walkable countryside accessible after crypt escape, even without new gameplay content. Provisional initial 1 x 1 km terrain target, incremental and performance-gated. Preserve existing route and both approved bonds; no wider v0.3 gameplay or final regional geography approval.

## v0.2.2 owner request

Owner explicitly authorises [Crimson Sovereign / Sanguine Drain playtest](GameDesign/playable_demo_v0.2/CrimsonSovereignPlaytest.md) as a narrow v0.2.2 exception to the single-bond/no-new-feature hold. Retain Void and add Sovereign to the same Farmer/Briarhaven route, with approved one-starter mechanics and entity-specific puzzle, presentation and passive gates. All other scope restrictions and v0.3 gate remain.

## v0.2.1 review build

[Finding the way](Guide021.md) implements the active quest presentation, horizontal HUD, narration, movement and animation corrections. The packaged route, recovery and practice regressions passed. Next is an unaided owner playthrough, including foreground audio, held movement, cutscene timing and map clarity. No v0.3 work has started.

## Immediate owner corrections and proposed next milestone

Apply [v0.2 playtest corrections](GameDesign/playable_demo_v0.2/PlaytestCorrections.md) now: restore narration, polish UI, held cursor movement/click feedback, dodge and complete opening cinematic animation pass; add [minimap and quest navigation](GameDesign/playable_demo_v0.2/QuestNavigation.md) for the existing introduction. Preserve existing build and saves. [v0.3 Beyond the Crypt](GameDesign/playable_demo_v0.3/README.md) is proposed settlement/quest/progression planning; no new gameplay until owner go-ahead after v0.2 review.

## Active milestone — v0.2 Visual, Narrative & Dungeon Overhaul

[Interface presentation pass](Interface02.md) adds a packaged UMG campaign view, an isolated UI launcher, rendered inventory and HUD benchmarks and input checks at ultrawide and 16:9. Review the menu, spell assignment, legibility, accessibility settings and frame pacing with the owner. This extends presentation only. The original campaign rules and content holds still apply.

Owner completed introductory playtest and approved [v0.2](GameDesign/playable_demo_v0.2/README.md): dedicated 6–10 area crypt, near-production environment/character/effect quality, fully developed introductory context/dialogue, original and verified free licensed/allowed Unreal assets. Preserve v0.1.1 stabilisation and functional combat; pause new gameplay features. Follow [milestones and acceptance](GameDesign/playable_demo_v0.2/MilestonesAndAcceptance.md). [Windows review build, acceptance and limitations](Demo02.md). V2.1–V2.4 have a playable implementation with a nine-area crypt, a clothed cast, revised creatures, the [opening script](Opening02.md) and two optional branches. V2.5 has a packaged route, recovery checks and a 34-frame gallery. Visual and interactive owner review remains open. Check legibility of the optional routes, character movement, the staged ambush and collapse, stag telegraphs and the distinction between settlements. Keep further gameplay and Phase 2 Stage 7 on hold.

## Historical milestone — v0.1.1 owner playtest

[Stabilisation evidence and launch](Stabilisation011.md) covers the same eight M8 sections. Keep the first-person archive, M8 installation and normal profiles separate. No additional content is authorised. Await human playtest feedback on navigation, visual clarity, combat and recovery.

## Approved baseline — Playable Demo v0.1

Owner approved [Accelerated Playable Demo v0.1](GameDesign/playable_demo_v0.1/README.md) on 28 December 2026. Engine review resolved: retain Unreal Engine 5.9 C++. Full merge of dev/valemere-exploration into main authorised, to be performed by Codex with [merge safeguards](GameDesign/playable_demo_v0.1/ArchitectureAndMerge.md). Implementation authorised for complete character creation/opening → Farmer/Briarhaven/Unbound Void → crypt → stag → surface escape → first provisional settlement. Follow [milestones M1–M8](GameDesign/playable_demo_v0.1/DevelopmentMilestones.md) and [demo acceptance criteria](GameDesign/playable_demo_v0.1/AcceptanceTests.md). No implementation or merge completed by this documentation update. Produce playable builds at meaningful milestones. Other combinations, wider campaign/combat/magic, procedural dungeons, actual multiplayer and Phase 2 Stage 7 remain on hold. Archive read-only. Use provisional configurable values, labelled placeholders and existing assets within scope.

## Implementation status

See [build, launch and test evidence](Demo.md). **Historical M8 delivery; current review build v0.2.3**. See the scoped evidence and outstanding review items in the demo notes.

## Retained full introduction roadmap (future expansion)

The following previous roadmap is preserved for traceability and wider obligations; its earlier engine-review and documentation-only gates are superseded ONLY for the approved demo. All other scope restrictions remain.

## Current scope

Documentation integrated on `main` for [Magic Resource Revision v1.1](GameDesign/magic_resource_revision/README.md) and [Introductory Dungeon & Spell Acquisition v1.0](GameDesign/introductory_dungeon/README.md). Consult the [requirements index](RequirementsIndex.md) and [open decisions](OpenDecisions.md). Preserve the supplied specifications and review later changes against the numbered decisions. Require explicit amendments for conflicts.

**Next decision — engine and project architecture (Q174).** Preserve the existing UE 5.9 C++ baseline pending a separate review and explicit approval. The modular C++, Blueprint and Unreal data asset preferences in Q175–176 are conditional. No engine change, version change, template replacement, architectural rewrite or migration is authorised.

Keep the existing isolated Valemere study focused on terrain, materials, vegetation, atmosphere and isometric readability. Its practice kits, walk tests and crypt exterior do not demonstrate campaign progression. Keep the first-person archive read-only. Full campaign, combat and magic implementation, procedural dungeons, multiplayer and Phase 2 Stage 7 remain on hold.

## Conditional sequence after architecture decision and implementation approval

These are dependencies for future work. No new phase has started. All [AT01–AT16](GameDesign/introductory_dungeon/AcceptanceTests.md) remain unexecuted for this framework.

| Order | Work and required evidence | Future criteria |
|---|---|---|
| 1 | Audit reusable systems and provenance. Define stable profession, bond, environment and campaign identities. Separate authoritative transitions from presentation. Isolate fixtures and profiles. | AT13, AT16 |
| 2 | Start **Farmer → Briarhaven → Unbound Void**. Prove permanent binding, Black Dawn, playable task and escort, gameplay-camera Awakening, controlled flight and accidental fall. Block out the shared handcrafted route, optional rooms and arena before art refinement. | AT01–03, AT06 |
| 3 | Verify zero spells before the grant, Void Bolt in one slot afterwards, resource limits, combat teaching, seal and recoverable retries. Check every acquisition path for premature access. | AT03–06 |
| 4 | Prove the single-phase stag encounter, atomic victory with passive and reward entitlement, then separate surface escape. Test slot, corruption and eligibility transitions, the later level requirement and independent equipment access. | AT07–10 |
| 5 | Verify milestones, rollback, full-resource retry, unclaimed rewards, safe manual snapshots, combat quit, interrupted writes, backup recovery and unsupported saves. Complete the representative route end to end. | AT08–13 |
| 6 | Expand to every bond and environmental variant. Test real puzzles, Drain recovery from zero, all nine boss pairings and automated routing and progression for all 21 combinations. Complete representative gameplay covering every entity and variant. | AT01–13 |
| 7 | Review navigation, cutaways, telegraphs, accessible controls, subtitles and visual settings. Record actual gameplay captures, hardware, settings and frame times against 3440 × 1440 at 60+ FPS. Include compile results, regressions, commands and limitations. | AT14–16 |

Apply [resource acceptance guidance](GameDesign/magic_resource_revision/Integration.md) within its compatible scope. Record future private co-op eligibility on escape only. Keep tuning provisional and configurable in authorised tests only.

[Earlier practice branch record](PracticeRoadmap.md).
