# WarlockStory development status

> **Historical audit.** This snapshot predates the approved village routes, later content packages and current chapter. Keep the original findings and percentages as historical evidence. Use the [live roadmap](Roadmap.md) for status and the [chapter guide](Demo.md) for controls.

Audit scope includes the approved GDD and available content packages, project assets and source, existing automation reports, and a fresh read-only verification pass. The snapshot includes in-progress gateway files created before the audit request. The audit made no gameplay or asset changes.

## A. Executive summary

WarlockStory has a playable Unreal Engine 5.9 first-person combat shell. The Movement Gym and Arcane Testing Grounds support movement, resource interactions, ranged magic, practice enemies, and local listen-server testing. The arena contains prototype versions of all nine named ultimates. There is no playable first chapter, character creator, campaign save, or implemented kingdom.

The GDD, entity and geography packages are integrated into the persistent design docs. The authoritative character-background package remains unavailable in the inspected locations. One native build and an asset authoring run succeeded for the new gateway practice map. Its teleport, gate denial, and peer presentation remain untested.

## B. Design package integration

| Design source | Version and disposition |
| --- | --- |
| Original GDD and requirements register | Approved v1.0. Compared the copy in the original handover with the repository docs. The persistent docs incorporate later entity and geography decisions. |
| Ancient Entities | Content Package v1.0 and Framework v1.3. The repository preserves the approved three-entity matrix, passives, ultimates, tutorial concepts, corruption and seven restricted schools. |
| Character Backgrounds | Framework v1.4 is referenced by the geography handover. The separate package was absent from the workspace and available handover. The located v1.3 dashboard describes the seven professions and three villages and marks the exact mapping as awaiting approval. |
| World Geography and Kingdoms | Approved Content Package v1.0. Eldermere topology, capitals, regional identity, gateway requirements and owner-approved blockout dimensions are integrated. Exact locations, choreography and cross-region co-op policy remain open. |
| Design dashboard | Inspected the copy of overview.html in Downloads. The project root lacks the requested copy. The dashboard is a creative reference, and its older open items do not override later approvals. |
| Eternal Faith | Design in progress. No denomination or faction was inferred as approved or implemented. |

See [the requirement-by-requirement audit](DesignIntegrationAudit.md) for evidence and version precedence.

## C. Gameplay implementation

- **Verified in the shell:** first-person movement and camera, interaction, dodge and digital key rebinding, predicted sprint, health and mana, four cast slots, data-driven costs and cooldowns, targeted and area damage, test enemy chase and leash, and resistance. Owner resources and relevant shared state have loopback checks.
- **Verified in the arena:** Gravity hold and throw, the single undead companion, basic minion combat, and 13 new spell fixtures covering the nine named ultimates and four starting spell roles. The three data definitions enforce their school/ultimate pools during equip and cast. All nine were exercised in standalone. Co-op coverage is selective.
- **Partial:** permanent binding is a native one-time authority API. The three arena passives exercise limited damage/summon paths. The HUD covers resources, prompts, loadout and form timers. Character presentation, production spells, settings and accessibility are unfinished.
- **Absent:** character creator, professions and village routing, campaign corruption, spell fusion, equipment/inventory, skill progression, dialogue, reputation, quests, campaign save/load, and post-introduction campaign co-op.

## D. World and content

Eldermere's regions are defined in the [geography docs](WorldGeography.md). No production terrain or settlement is present. The approved blockout envelopes are Valemere 5 × 4 km, Gravenwald 4 × 5 km, Aethermoor 4 × 4 km and Caelrath 6 × 6 km, pending representative streaming validation.

The standalone 1080p World Partition probe verified same-map cell preloading, landing collision and old-cell unloading. The authoring run for L_GatewayPractice saved a different, non-canon test map with two stone gateways and three distinct Niagara systems. This remains an untested same-map teleport fixture. It provides no evidence for campaign travel, regional story progression, or all four regions streaming.

Briarhaven, Stonebrook and Mistwood exist in the design record. The three opening attacks, tutorial dungeons and bosses, and each entity's challenge still lack playable levels or campaign routes.

## E. Technical validation

| Check | Result | Evidence and boundary |
| --- | --- | --- |
| Win64 Development Editor compilation | Passed | Build completed after the gateway code was authored. No packaged build was attempted. [Build log](../Saved/Logs/GatewayPracticeBuild.log) |
| Blueprint compilation | No project Blueprint assets to compile | Fresh read-only Asset Registry inventory found zero Blueprint or derived Blueprint assets under /Game. Native code, maps, Niagara and Data Assets were checked separately. [Inventory](../Saved/Logs/AuditProjectInventory.log) |
| Editor startup | Commandlet passed | Headless editor and project module loaded during the audit inventory. Normal visible editor startup was not rerun. |
| Play-in-Editor | Not run | Audit runtime verification used separate game processes. There is no current PIE report. |
| Standalone gameplay automation | 5 passed of 5 on rerun | Movement, interactions/resources, dodge/rebinding, spellcasting, and sprint/body placeholder. The first invocation passed four checks and correctly rejected the rebinding check because it lacked the isolated Enhanced Input save slot. [Isolated rerun](../Saved/Automation/AuditMovementStandaloneIsolated/index.html) |
| Listen-server gameplay automation | 6 passed of 6 | Four client checks and two independent host checks in a rendered loopback run. [Client report](../Saved/Automation/ListenSmoke-20261226-204605-1503/index.html) and [host report](../Saved/Automation/ListenSmoke-20261226-204605-1503/HostReport/index.html) |
| Regional streaming and gateways | Same-map probe passed. Gateway gameplay untested. | [1080p probe](../Saved/Automation/RegionStreaming1080/index.html) and [gateway asset compilation](../Saved/Logs/GatewayPracticeAssets.log). Campaign transitions and multiplayer streaming were not tested. |
| Errors and warnings | Known issues recorded | MSVC toolset preference and bundled Fab warnings. Audit input-slot setup was fixed and rerun. Stable fixture passes do not establish a clean campaign runtime. [Detailed audit](DesignIntegrationAudit.md) |
| Git baseline | Missing | git status reported an unborn main branch. git ls-files produced no tracked files. No commits or history changes were made during the audit. |

| 1080p offscreen measurements | Actual result | Scope |
| --- | --- | --- |
| Arcane quiet courtyard | 457 frames, 6.58 ms mean, 8.29 ms p95, approximately 152 FPS | Three seconds after warmup. No combat load. |
| World Partition probe | 492 quiet frames, 6.11 ms mean, 7.55 ms p95. Destination activation 167.4 ms, origin cell release 7.7 ms after relocation. Process working set 2,768.8 MiB at completion. | Two sparse clusters 2.5 km apart. Quiet-frame statistics exclude the transition. |
| Representative 1080p60, peak RAM and VRAM | Not measured | Requires a populated blockout, actual combat and a co-op stress run. |

Reference machine in the rendered reports is Windows 11, AMD Ryzen 7 5700X, NVIDIA RTX 5060 and 32 GB RAM. These numbers are fixture measurements.

## F. What is currently playable

- **Movement Gym.** Move, look, sprint, crouch, jump, and dodge. Use the Drain and Refill stations with E. Cast on the dummy or fight the live enemy. Open Tab to swap spells and equip Fixture Burst for the area test.
- **Arcane Testing Grounds.** Run the [arena launcher](../Scripts/LaunchArcaneTestingGrounds.ps1). Explore the courtyard, ritual chamber and obstacle course. Try moving targets, Gravity stones, temporary ancient entity selection, test enemies, summons, and ultimate spells. [Controls and spell list](ArcaneTestingGrounds.md)
- **Loopback co-op.** Use the automated host/client runner for shared fixture checks. For manual arena play launch once with the listen option and once with the join option. Evidence covers two players on one PC and no campaign.
- **Gateway Practice.** The map exists and is available for experimental inspection. The controller exposes GatewayPractice entity, open, close and clear commands. Teleport gameplay was not accepted or hand-playtested in this audit.

## G. Missing features and discrepancies

- The arena's temporary entity selection, practice spell fixtures, visible training labels and enemy health displays are development behavior. Permanent binding, access at learning and equipment, and the shipped HUD requirements still need campaign verification.
- Current test enemies and summons demonstrate the combat model. No production boss, defeat/respawn loop, complete health recovery, difficulty system, build progression, or campaign interaction is available.
- Older implementation status text in AncientEntities.md and KnownIssues.md predates the spellbook/passives work. The background wording in older GDD/requirements docs has not caught up with the referenced framework. A provisional architecture recommendation for a region map must not be interpreted as a party travel policy.
- Gateway Niagara cues are placeholders for distinct transition animations. There is no authored character transition, shrine feature, or verified story-linked regional destination.

## H. Blockers and technical risks

- The approved background reference and deterministic profession routing table are missing locally. The 21-route acceptance matrix cannot be verified.
- The Git repository has an unborn main branch, zero tracked project files and no commit to diff or restore. Content and source exist as untracked files. Establishing a reviewed baseline is a recovery and reproducibility priority.
- No packaged Win64 run, PIE verification, network latency test, three- or four-player session, or full terrain/VRAM profile is established.
- UnrealBuildTool warns about MSVC 14.52 versus preferred 14.50, and the bundled Fab dependency warning persists. The historic test log includes recoverable navigation, timing/assertion and streaming-probe failures. See the audit for final reruns and limitations.
- Multiple full districts, split party exploration and persistence may change the streaming design. The current single-world probe does not establish scale.

## I. Recommended next development milestones

1. Resolve the background source and exact mapping, and establish the reviewed Git baseline. Keep development paused for audit review.
2. Build character creation and versioned campaign records around the existing permanent entity binding. Add the approved seven professions, deterministic assignment, save/load and ownership tests.
3. Build an end-to-end village, encounter, dungeon, boss and escape vertical path with placeholder assets. Preserve all 21 routes in the test matrix. Wire the three entity challenges, corruption hooks and tutorial completion.
4. Implement campaign co-op eligibility and persistence. Exercise private joins, independent exploration and regroup with two, then four players.
5. Verify the gateway fixture separately, choose a cross-region policy after approval, and profile a representative Valemere blockout before committing the region streaming architecture and producing the other regions.
6. Extend progression, inventory, equipment, fusion, accessibility and presentation against the tested first chapter.

## J. Owner decisions and approvals

- Provide the approved Character Background Framework v1.4 source and the final seven-profession routing table, or identify the definitive reference.
- Review the milestone priorities and confirm when feature work may resume. The blockout envelopes are already approved.
- Clarify cross-region independent exploration and party travel only when needed for the campaign travel implementation. Gateway discovery, combat eligibility, choreography, and shrine interaction remain open.
- Supply Eternal Faith design after approval. Its denominations, factions and rules stay unresolved in this audit.

## Completion estimates and scoring

These figures measure explicit audit checklist items, rounded to the nearest whole percent. They are neither effort remaining nor a release completion forecast. Each item within a row is equally weighted. T earns 1 for tested within that named scope, U earns 0.75 for implemented but untested, P earns 0.5 for partial implementation, and M earns 0 for absent, planned, blocked, or documentation-only implementation. Documentation integration instead awards 1 per available approved package correctly integrated.

| Area | Estimate | Calculation and checklist |
| --- | --- | --- |
| Design documentation integration | 75% | 3/4. GDD, Ancient Entities and World Geography integrated. Character Backgrounds lacks the approved primary package. |
| Technical foundation | 56% | 4.5/8. T editor target, commandlet startup, automation harness, fixture replication. P tooling/reproducibility. M tracked Git baseline, packaged build, PIE validation. |
| Core gameplay systems | 50% | 6/12. T movement, interaction, resources, casting, enemy combat. P controls/accessibility and broader combat/health loop. M character creation, fusion, equipment, progression, corruption. |
| Ancient entity implementation | 45% | 4.5/10. T roster definitions, affinity checks within equip/cast. P campaign binding flow, passives, ultimates, starting spell roles, teleport identity prototypes. M corruption behavior, voices/manifestations, introductory challenges. |
| Starting chapter prototype | 6% | 0.5/9. P ordinary player shell usable by the future chapter. M cinematic, creator, profession routing and village hub, encounter, dungeon/challenge, boss, escape/co-op gate, campaign persistence. |
| World implementation | 16% | 1.25/8. P same-map streaming coverage. U same-map stone gateway fixture. M production regions, capital/settlement content, road/border exploration, discovery map/shrines, regional narrative progression, region-scale/co-op validation. |
| Multiplayer functionality | 23% | 2.5/11. T loopback transport and authoritative gameplay replication. P session tooling. M campaign-linked private joins, post-escape gate, four-player validation, shared narrative/votes, personal loot/trade, revival/pause/host exit, scaling, cross-region/latency validation. |
| Assets and visual effects | 30% | 3/10. T reusable environment-kit and Niagara pipeline. P target/minion art and entity-specific prototype presentation. M animated first-person/remote characters, character cosmetics, production environment art, accessibility/scalability, combat/ambient audio, cinematic content. |
| Overall first playable prototype | 25% | 3/12 direct acceptance gates. T standalone movement/interaction and magic/combat. P three entity kits at prototype level and co-op authority without campaign gate. M cinematic, creator, profession villages, introductory encounters, entity dungeons, bosses, escape gate, and campaign save/load. This is scored independently of the area estimates. |
