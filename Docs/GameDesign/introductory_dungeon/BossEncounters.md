# E — Boss encounters and dungeon escape

Status: approved design requirements (subject to explicit qualifications and open values).

- **Q72.** Retain stag for Briarhaven, ram for Stonebrook and spider for Mistwood.
- **Q73.** Shared technical encounter architecture with unique behaviours and abilities.
- **Q74.** Stag uses antler sweeps, charges, stomps and supernatural ground hazards.
- **Q75.** Ram uses horn slams, charges, tremors, falling debris and recovery windows.
- **Q76.** Spider uses leg sweeps, venom, webs, leaping attacks and limited brood summons.
- **Q77.** One continuous combat phase.
- **Q78.** Automatically at a configurable health threshold (response to second-phase activation; inapplicable under Q77/Q186).
- **Q79.** Readable animation and effects using normal ARPG camera; no prolonged interruption (second-phase transition inapplicable under Q77/Q186; presentation preference retained).
- **Q80.** Every boss defeatable using any of the three starting spells.
- **Q81.** No starting-spell resistance or immunity disadvantaging a bond.
- **Q82.** Recovery periods after significant attacks compatible with all starters.
- **Q83.** Safe channel opportunities for Sanguine Drain with normal interruption risks.
- **Q84.** No timed enrage or introductory damage checks.
- **Q85.** Shared arena structure with environmental variations and compatible hazards.
- **Q86.** Seal arena until victory or defeat; allow ordinary menu and quit functions.
- **Q87.** Prominent named boss health bar with readable progression; separate phase indicators inapplicable for one phase.
- **Q88.** Scale health, damage and selected timing parameters with campaign difficulty; preserve viability.
- **Q89.** No mandatory environmental puzzle mechanics in boss combat; positioning and hazards remain.
- **Q90.** XP, limited guaranteed useful rewards and eligible random loot.
- **Q91.** Guaranteed affinity-compatible introductory conduit; no additional usable spell before escape.
- **Q92.** Permanent passive activates immediately upon confirmed boss defeat.
- **Q93.** Entity-specific voiced dialogue, subtle manifestation and concise HUD notification for passive activation.
- **Q94.** No automatic health/mana restoration; normal recovery and eligible consumable rewards.
- **Q95.** Short playable atmospheric escape traversal, no second boss.
- **Q96.** No mandatory collapse or timer.
- **Q97.** Optional exploration remains available after victory before escape.
- **Q98.** Activate corruption at confirmed escape.
- **Q99.** Enable remaining three standard spell slots immediately at confirmed escape.
- **Q100.** No automatic additional permanent spell from boss victory; approved acquisition only after escape.
- **Q101.** Record future private cooperative eligibility at escape; multiplayer implementation deferred.
- **Q102.** Story boss defeat permanent; no respawn on revisits.
- **Q103.** Cross surface exit to complete introduction and transition into wider campaign.

## Encounter and milestone contracts
One continuous combat phase for each boss (Q77 and Q186). Do not implement a second phase, health threshold transition, mandatory transformation, phase indicators or timed enrage. Q78 and Q79 are retained for traceability only, not a second phase requirement. Telegraph attacks, provide escape space and predictable recovery windows for all three spell ranges and channel durations. Keep boss health bar with name and health. Exact names, visual appearance, damage, health, attack timings, vulnerability windows, spider brood limit and reward quantities are open. No passive benefit during the boss fight. Boss defeat atomically records victory, passive activation and reward entitlement; rewards cannot duplicate. Escape is a separate validated transition; no corruption or extra slots before it. Revisit preserves victory and post-introduction capabilities. No actual cooperative gameplay authorisation.
