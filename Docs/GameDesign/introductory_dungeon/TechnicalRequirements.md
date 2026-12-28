# H — Technical integration and acceptance tests

Status: approved design requirements (subject to explicit qualifications and open values).

- **Q174.** Reconsider the engine and project architecture.
- **Q175.** Modular C++ gameplay systems with designer-facing Blueprint configuration and presentation.
- **Q176.** Data-driven definitions using stable identifiers and appropriate Unreal data assets.
- **Q177.** Reusable handcrafted base layout with configurable environmental variants.
- **Q178.** Authoritative progression states with validated transitions and persistent milestones.
- **Q179.** Separate validated gameplay state from HUD, animation, audio and effects; preserve future cooperative compatibility.
- **Q180.** Configure all 21 combinations through profession, entity and environment definitions.
- **Q181.** Validate progression, affinity, learned knowledge, equipment access and slot eligibility at gameplay authority.
- **Q182.** Use approved shared mana recovery ledger and configurable limits; no final balance invention.
- **Q183.** Test actual encounter/puzzle completion, targeting, resource viability and safe retries across starters.
- **Q184.** Test Sanguine Drain zero-mana recovery, investment, successful channels, interruption and repeated attempts without softlocks.
- **Q185.** Explicit puzzle interaction capabilities and completion events; no general spell effect expansion.
- **Q186.** Reusable boss architecture, configurable behaviours and one continuous phase.
- **Q187.** Transactionally validate and persist boss completion, reward entitlement and passive activation without duplicates.
- **Q188.** One validated escape transition enables four slots, corruption, eligible acquisition and future co-op eligibility.
- **Q189.** Use isolated development profiles/test directories; never modify normal saves.
- **Q190.** Test backup recovery, interrupted writes, incompatible versions and unsupported migrations.
- **Q191.** Gated development fixtures for routing, combat, puzzles, bosses and checkpoints.
- **Q192.** Selectively migrate compatible archive assets/systems with provenance; leave archive intact.
- **Q193.** Audit and extend compatible systems first; document necessary architectural changes.
- **Q194.** Complete one representative route before expanding and validating all 21 combinations.
- **Q195.** Initial representative route: Farmer, Briarhaven, Unbound Void.
- **Q196.** Clearly identified functional blockouts and placeholders before production refinement.
- **Q197.** Preserve painterly gothic dark fantasy, grounded proportions, atmospheric realism and isometric readability.
- **Q198.** Target 3440 × 1440 at 60+ FPS on approved development target, scalable graphics.
- **Q199.** Measured gameplay benchmarks with hardware, settings, resolution and frame-time information.
- **Q200.** Test character visibility, wall cutaways, telegraphs, spell effects and navigation.
- **Q201.** Preserve rebindable controls, subtitles, reduced flashing and visual assistance.
- **Q202.** Focused unit, integration and functional tests with isolated fixtures and stable test data.
- **Q203.** Automated routing/progression coverage of all 21 combinations plus representative complete gameplay tests covering every entity and dungeon variant.
- **Q204.** Report actual commands, compile results, tests, screenshots, measured performance, modified files and limitations.
- **Q205.** Document configurable provisional numbers only for authorised tests; reserve final balance.
- **Q206.** Integrate requirements first; no immediate full campaign/combat implementation without roadmap and explicit authorisation.
- **Q207.** Preserve future multiplayer compatibility and escape eligibility; actual multiplayer on hold.
- **Q208.** Phase 2 Stage 7 remains on hold until explicitly lifted.
- **Q209.** Record explicit supersessions, preserve compatible requirements and report unresolved conflicts.
- **Q210.** Commit structured Markdown directly to main under Docs/GameDesign/introductory_dungeon/.
- **Q211.** Retain numbered decisions for traceability alongside consolidated requirements.
- **Q212.** Include dedicated Codex prompt with scope, supersessions, tests and approval gates.
- **Q213.** Future frameworks preserve baseline and explicitly document amendments/supersessions.

## Engine review gate
Q174 explicitly reopens engine and project architecture selection; it is not approval to migrate. Q175–176 are approved preferences for an Unreal implementation, conditional on the review outcome; C++ modularity, stable data definitions, authority separation and data-driven systems remain architectural goals. Preserve existing Windows Unreal Engine 5.9 C++ main and current authorised work while review is pending. Do not upgrade, downgrade, replace engine, change project template, introduce new architecture or migrate assets/code without explicit approval. A separate options review should compare current baseline against plausible alternatives using tooling, existing assets/provenance, isometric ARPG suitability, workflow, performance, accessibility, future co-op, migration cost and risk. No alternative selected here.
## Proposed implementation structure (not class names or permission)
Profession definition routes village/environment/boss; entity definition provides affinity/starter/passive/guidance/puzzle; shared dungeon uses environment configuration; authoritative campaign milestones gate spell access, encounters and unlocks; encounter and save systems validate completion transactions; presentation observes authoritative state. Preserve compatible existing systems; review AGENTS.md and archive/first-person at baed84a8920b0d2df394eca23cc3c3681b7e2a3f, never merge archive wholesale. If Unreal retained, use appropriate data assets and modular C++ with Blueprint configuration; exact classes and asset organisation follow audited architecture.
## Conditional work order
After explicit implementation approval and architectural decision: audit/integrate requirements; definitions and progression; shared layout; starter casting and resources; tutorial encounters/puzzles; single-phase boss and rewards; save/recovery; complete Farmer/Briarhaven/Unbound Void route; variants and all combinations; testing and refinement. These are work packages, not new project phases. Existing terrain, materials, vegetation, atmosphere and isometric readability priorities remain; do not pivot to campaign, full combat, procedural dungeons or multiplayer. No gameplay implementation or validation claimed by this package.
