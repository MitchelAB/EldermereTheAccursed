# Open design decisions

## Crossing review

Ashford Crossing, the road names, contact names, dialogue, terrain detail, economics, cooldown, accessory and XP thresholds remain test content. No resolution of wider death penalties, capital location, progression, other eligible spells or faction decisions. Decide presentation and tuning after human review. External connectivity and clean-PC setup require actual testers.

## Consolidated v0.3 submission

Consolidated owner v0.3 package: [active requirements](GameDesign/playable_demo_v0.3/README.md) now include compact standalone compressed tester ZIPs (not development directory), defined environmental detail, limited randomised authored-site encounters, and usable UI with original/verified free licensed icon assets. Package frozen v0.2.3/MP v0.0.1 first, then proceed with bounded solo world population and progression for both bonds. Preserve existing mechanics, prior builds, save isolation and multiplayer branch. No wider scope or merge; pending human acceptance remains.

## Active 29 December milestone

Owner requests [external tester distribution and bounded v0.3 world population](GameDesign/playable_demo_v0.3/ReleaseAndPopulation.md) now. This releases the previous v0.3 gate only for this package; preserves v0.2.3 visual/audio acceptance and MP external tests as pending. Package both frozen builds first, then populate current Valemere on main for both bonds; retain isolated MP branch and archive. No wider scope or merge. Earlier gate wording is historical where conflicting.

## Current acceptance gates

See [consolidated review](DevelopmentReview023MP001.md). Owner visual/audio/interaction acceptance of v0.2.3, historical-save robe migration and dressed recovery, hitch diagnosis, real LAN/WAN/router preview validation and separate-machine performance remain open. Preview branch integration and campaign co-op are separate future decisions. v0.3 scope remains proposed; release gate requires owner go-ahead. Engine selection remains resolved as UE 5.9 C++ for current scope.

## v0.2 review gates

Owner approved 6–10 area crypt, near-production visual target and introductory narrative development. Proposed eight-area arrangement is flexible; exact layout and assets remain implementation choices within scope. Owner reviews actual visual benchmark and story presentation; protected lore, permanent settlement identity, final voice performances and balance remain open. No new gameplay features authorised. See [v0.2 package](GameDesign/playable_demo_v0.2/README.md).

## Accelerated demo update

Engine review resolved: retain UE 5.9 C++. Owner authorises full Valemere merge and limited complete opening-to-settlement demo; see [demo scope and approvals](GameDesign/playable_demo_v0.1/README.md). Final first settlement identity, final balance, production voice/art and wider design remain open. Configurable provisional values and labelled placeholders allowed within demo. Previous architecture and implementation gates below are superseded only as specified in the demo package.

Read the [dungeon decision register](GameDesign/introductory_dungeon/DecisionRegister.md) with its [open decisions](GameDesign/introductory_dungeon/OpenDecisions.md), the [remaining resource questions](GameDesign/magic_resource_revision/OpenDecisions.md) and the [requirements index](RequirementsIndex.md). Use the framework name with each question number.

## Architecture review required

Dungeon Q174 reopens engine and project architecture selection. No alternative has been selected. Preserve the UE 5.9 project, template, assets, worktrees and archive. A separate options review should compare the baseline and alternatives on isometric gameplay, workflow, tooling, asset reuse and provenance, performance, accessibility, future co-op, migration effort and risk. Obtain explicit approval before changing architecture, engine, template or version. Q175–176 apply conditionally if Unreal stays. The approved real-time Awakening uses the gameplay camera. Sequencer is the Unreal-specific production choice.

## Decisions closed by the introductory framework

- Resource Q37's recommended names are now fixed by dungeon Q13–15. The [starter and puzzle table](RequirementsIndex.md#what-changes-at-each-milestone) replaces earlier multi-spell requirements. A puzzle target does not automatically qualify as an enemy for mana recovery.
- Q17 requires eventual natural recovery from zero mana. Keep Sanguine Drain's initial investment. No free fallback, additional spell or melee attack.
- Q77 and Q186 settle one phase per introductory boss. Q78–79 second-phase answers are inapplicable. Q87 needs a named health bar only. This leaves later encounters unaffected.
- Q92 and Q158 separate permanent passive activation at boss victory from the Q166 escape unlocks. Q104–106 require escape and level eligibility for a limited second-spell choice. Q123–126 settle temporary rune access and removal.
- Q139–146 replace the fixed three-slot assumption and entrance-only respawn. The initial fall reduces health. Defeat recovery restores full resources. Victory does not refill them.

## Decisions still needed

| Area | Outstanding detail |
|---|---|
| Progression | Level for the second permanent spell, limited eligible choices per bond, the wider 42-spell acquisition matrix, prerequisites, skill costs, mastery tiers, respec costs, book retention, duplicate item value and conduit/rune specifics. |
| Starting spells and puzzles | Target eligibility, completion events, retries and recovery timing. No repeatable mana, XP or reward farming. Drain investment, tick behaviour, cancellation, interruption, refunds and post-escape reversal tuning remain open. |
| Encounters and terrain | Shared dimensions, room count, art, hazards, checkpoint locations and safe channel windows. Boss names, appearance, attack and recovery timings, difficulty scaling, brood limits, starting health, consumables, loot and reward quantities. |
| Story and presentation | Village plans, profession activities, character assets, exact dialogue, choreography and onward travel. Preserve protected Black Dawn, curse and entity revelations for approved story design. |
| UI and persistence | Bindings, camera tuning, HUD, spellbook, accessibility details, manual save UI, maximum slot count, additional autosave cadence, supported schema mappings, recovery beyond safe preservation and later campaign death penalties. |

## Resource and implementation questions

- Define the shared recovery limit, time window, ordering, overflow, repeated-target and multi-hit eligibility, natural regeneration treatment and fusion credit amount. Dungeon Q182 requires a shared ledger. Its implementation remains open.
- Resolve Withering Touch's curse, area, duration, reapplication, mastery and corruption risks. Instant ground targeting remains a working interpretation. Assume no baseline damage or healing.
- Determine Essence Devour's net recovery, Blood HP amounts and thresholds, insufficient nonlethal payment behaviour, Blood Sentinel upkeep and exact summon costs. No upkeep for Raise the Dead and Grave Guardian is already settled.
- Resolve summon capacity, commands, travel and save persistence, eligible corpses, mastery triggers and ultimate interactions. Define Soul Harvest ownership, Soul Sight activation and duration, Gravity formulas and limits, and safeguards against recursive Soul Link damage.
- Keep costs, cooldown lengths, passive balance, fusion coefficients, discovery persistence details and save migration open. Use configurable provisional values only in explicitly authorised tests.

These decisions do not block documentation review or the existing Valemere study. [The roadmap](Roadmap.md) records the separate implementation hold.

[Earlier practice branch record](PracticeOpenDecisions.md).
