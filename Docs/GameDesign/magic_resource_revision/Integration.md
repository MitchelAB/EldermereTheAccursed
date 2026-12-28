# Integration and acceptance guidance

## Ultimates and passives
- Unbound Void: Event Horizon, Nullification, Devouring Void; Void Hunger (kills restore mana, shared cap).
- Withered King: Army of the Damned, Death's Grasp, Withered Incarnation; Death's Servant (stronger durable undead, unchanged).
- Crimson Sovereign: Blood Dominion, Crimson Legion, Sovereign Ascension; Forbidden Vitality (eligible Blood damage restores HP, unchanged).
All nine ultimates: long individual cooldowns, no mana. Preserve original unlock conditions. No new ultimate meter. Mana cap does not limit HP recovery by itself.

## Fusion
| Recipe | Pair | Resource roles | Availability |
|---|---|---|---|
| Abyssal Collapse | Void Rift + Gravity Well | Spender + spender | Solo / later co-op |
| Kingdom of Rot | Shroud of Night + Field of Decay | Spender + spender | Solo / later co-op |
| Crimson Maelstrom | Crimson Eruption + Gravity Well | Spender + spender | Solo / later co-op |
| Sanguine Singularity | Void Rift + Blood Lance | Spender + spender | Later co-op |
| Oblivion's Remains | Void Bolt + Bone Spear | Generator + spender | Later co-op |
| Covenant of Agony | Shadow Grasp + Sanguine Bind | Utility + utility | Later co-op |
Preserve all original effects, corruption risks, average power and corruption, shared ownership and credit, individual discovery saves. No extra cost, consume both live instances atomically, no chaining. On fusion activation, grant generator owner's mana once subject to cap; no additional generator grant on resulting hits. Ordinary eligible passive rewards remain subject to cap. No new recipes.

## Proposed implementation (not new design)
Use stable IDs and separate resource role, casting lifecycle, target eligibility, cost timing and recovery events. Validate on the gameplay authority even in solo. Track source/cast/target IDs to avoid duplicate recovery; distinguish initial cost, hit, curse application, channel tick, harvest and fusion. Enforce common mana gain budget; instrument requested/accepted/clamped gains. Define explicit exceptions for Sanguine Drain, Essence Devour and Soul Harvest. Preserve cancellation and spell-specific corruption. Do not automatically grant mana for misses, repeated same curse within one cast, or default summon hits. Test eligible curse applications and per-cast cap; exact recast/reapplication rules open. Use separate HP cost validation with extreme-corruption switch; do not silently choose a final threshold or clamp policy. No additional HP cost for Sanguine Drain; preserve reversal damage.

## Tests when authorised
Verify 42 IDs, fixed roles, four freely assignable slots, affinity restrictions, no generator cooldown, misses, shared rate cap including simultaneous sources, per-cast curse cap, corpse harvest once, summon cost/no upkeep for undead, cooldown-only ultimates, Blood HP exemption and lethal threshold, cancellation, timed Soul Sight, fusion one-time grant without extra cost or recursion, and no NPC resource regression. Verify exactly one learned starter per entity; validate no other spell grants before escape. Test tutorial completion without unavailable spells; obtain approval for revised puzzles and starter assignments before finalising. Keep advanced spells out of campaign test grants. Report actual tests, not definition counts.

Current work: continue environment benchmark and terrain/assets; resource implementation is deferred until explicitly authorised. Keep archive/backups intact, no Stage 7, no multiplayer work.

## Introductory scope amendment — v1.1
Each entity learns exactly one spell during the introductory dungeon: Unbound Void — Void Bolt; Withered King — Shadow Lash; Crimson Sovereign — Sanguine Drain. All other spells unlock after dungeon escape through existing approved acquisition sources; exact levels/order remain open. No spells are removed from the catalogues. This supersedes all earlier multi-spell introductory grants, including Q35 and the earlier Q37 expansion. The specific starter selection is the recommended interpretation of the clarified scope; confirm before locking final tutorial content.
