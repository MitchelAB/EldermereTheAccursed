# Open design decisions

## Introductory dungeon

Q37's **one learned spell per entity** is settled. The [v1.1 decision record](GameDesign/magic_resource_revision/OpenDecisions.md) explicitly describes the three names as recommendations, even where the same paragraph lists them beside the approved rule.

| Decision requiring confirmation | Constraint to preserve |
|---|---|
| Final starters | Review Void Bolt for the Unbound Void, Shadow Lash for the Withered King and Sanguine Drain for the Crimson Sovereign. Do not lock the tutorial to these choices yet. |
| Replacement puzzles and routes | Retire assumptions that pulling a stone, raising an undead servant or forming a blood bridge is required before escape. Keep entity-specific instruction and ensure each assigned dungeon can be completed with the one learned spell. No replacement mechanic is approved here. |
| Sovereign sustain | If Drain is selected, ensure starting mana and natural regeneration allow the initial investment and recovery from low mana. Decide the fallback at zero mana, channel interruption, refunds, reversal and exact costs. Do not assume a free cast or a second spell. |
| Progression after escape | Determine levels, order, mastery, slot availability and exact acquisition assignments using existing approved sources. Keep affinity restrictions. A later unlock is independent of its practice-range availability. |

## Resource and implementation questions

- Define the shared recovery limit, time window, ordering, overflow, repeated-target and multi-hit eligibility, natural regeneration treatment and fusion credit amount. A common ledger is proposed engineering guidance.
- Resolve Withering Touch's curse, area, duration, reapplication, mastery and corruption risks. Instant ground targeting remains a working interpretation. Assume no baseline damage or healing.
- Determine Essence Devour's net recovery, Blood HP amounts and thresholds, insufficient nonlethal payment behaviour, Blood Sentinel upkeep and exact summon costs. No upkeep for Raise the Dead and Grave Guardian is already settled.
- Resolve summon capacity, commands, travel and save persistence, eligible corpses, mastery triggers and ultimate interactions. Define Soul Harvest ownership, Soul Sight activation and duration, Gravity formulas and limits, and safeguards against recursive Soul Link damage.
- Keep costs, cooldown lengths, passive balance, fusion coefficients, discovery persistence details and save migration open. Use configurable provisional values only in explicitly authorised tests.

These decisions do not block documentation review or the existing Valemere study. [The roadmap](Roadmap.md) records the separate implementation hold.
