# Codex integration — proposed implementation guidance
Use data-driven stable IDs for denominations, factions, settlements, kingdoms, characters and incidents. Separate hidden reputation from corruption and NPC knowledge. Suggested authoritative host-side event records contain owner, affected scope, severity, known witnesses/evidence, party context and story flags. Persist reputation and known incidents with campaign saves; do not require unloaded region NPC simulation. Exact propagation while unloaded remains open. Avoid exposing scores in HUD or journal. Preserve initiating-player interaction context and serious-offence party effects. Do not add formal political membership, new entities or magic schools. Preserve all 21 profession/entity combinations and regional progression gates. Commercial benefits must not silently introduce merchant equipment acquisition beyond approved loot rules. Use existing systems and assets; no paid assets without approval.
## Proposed acceptance tests (not executed)
- Distinct player, kingdom, settlement and faction records; divergent faction reactions to same event.
- Known incident propagates immediately locally and gradually elsewhere; unwitnessed incident does not automatically identify actor.
- Summon and accidental spell damage retain owner attribution; serious offence affects party; NPC interaction uses initiator.
- Reputation recovery possible outside permanent major story flags; trust unlocks quests; no numeric/rank UI.
- Save/reload and unload/re-enter preserve records and known incidents.
- Three denominations retain distinct beliefs, leaders, symbols, headquarters and pursuit approaches; no true-identity knowledge leak.
- Cult ritual failure spawns hostile supernatural creatures in an approved encounter; no restricted-school leakage.
- Political alliances temporary; regional outcomes respect existing story gates.
Report actual compile, PIE, standalone, co-op and persistence test results, failures and performance; 1080p60 target is not a benchmark.
