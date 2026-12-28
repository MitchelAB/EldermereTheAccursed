**Historical review snapshot at b33fba2.** [Demo authority](GameDesign/playable_demo_v0.1/README.md) and [current requirements](RequirementsIndex.md) govern implementation. Older permissions and Q37 questions below are historical.

# Outstanding decisions

## Q37 · introductory scope only

**Approved** — add Sanguine Drain alongside Blood Lance and Soul Strike for the Crimson Sovereign. Keep all three entities and all catalogue entries. The earlier six spells across eight grants describe the existing practice setup. The addition does not settle how many spells a character knows or equips at the start.

**Needs owner clarification before further introductory changes** — does “one ability” mean one equipped spell per entity, one learned introductory spell per entity, testing one entity temporarily, or a different scope? No other removals, introductory grants, progression changes or restrictions are authorised. This does not block Valemere.

## Resource decisions still open

Follow the full [revision decision list](../magic_resource_revision/OpenDecisions.md). Retain compatible open questions from magic_system and arpg_conversion.

* Determine the common mana cap, window, gain ordering, overflow, repeated hits, recovery values and natural regeneration treatment. Routing all gains through one ledger is proposed. No independent bypass is approved.
* Define Withering Touch's curse, area, duration, reapplication, mastery and spreading or self-decay risks. Confirm exact placement, per-enemy amount and per-cast maximum.
* Resolve Sanguine Drain's investment, zero-mana fallback, recovery, reversal, interruption and refund policy and Essence Devour's net recovery. Define high and extreme corruption thresholds, HP amounts, insufficient nonlethal payment handling and passive healing interactions.
* Determine Blood Sentinel cost and upkeep, capacity and commands, undead upgrade triggers, corpse eligibility, ultimate capacity and summon travel/save persistence. Raise the Dead and Grave Guardian upkeep is settled at none.
* Determine Soul Harvest eligibility and ownership, Soul Sight activation and duration, Gravity mass and strength formulas, collision damage, exclusive interactions, progression and rune edge cases. Confirm fusion gain amount, timing tolerances, competing overlaps, passive eligibility, disconnect credit, saves and migration. All cooldown lengths and numerical balance remain open.

Only explicitly authorised tests may introduce configurable provisional numbers. Approval of the framework does not start its implementation.

## Environment and later work

Owner review of the isolated terrain, architectural silhouettes, foliage, colour and lighting precedes broader production use. Keep exact production budgets, village layouts and campaign placement provisional. Multiplayer implementation, procedural dungeon construction, campaign work and Phase 2 Stage 7 remain on hold.
