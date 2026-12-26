# First playable chapter — specification
Approved sequence: Black Dawn cinematic → character creation (all approved entities/backgrounds) → background-dependent settlement and ordinary activity → background-specific attacker encounter → unwitnessed accidental magical self-defence → fall into abandoned dungeon after first Accursed interaction → entity-specific tutorial guidance/challenges and instinctive starting spells → first boss is corrupted supernatural beast → dungeon escape unlocks co-op immediately → leave region to travel alone or optionally cooperate. Boss placement in dungeon is proposed, not fixed. Chapter duration is determined by natural tutorial pacing.

## Shell acceptance (proposed engineering gate, not final first playable)
- The shell supports the three approved entity records and can use a clearly labelled fixture background while character creation and the introductory variants are built.
- Placeholder cinematic and village/forest/dungeon flow can be traversed; tutorial events and completion gate persist after reload.
- Movement, interaction, spell casting, mana/cooldown, damage, dodge and a test enemy work; no conventional melee.
- Test boss can be defeated with fixture abilities; temporary assets and text/voice stand-ins clearly labelled.
- Co-op gate rejects pre-escape characters and allows compatible post-escape test characters; test standalone and listen server, record actual player count tested.
- Save/load, basic UI, input and corruption event hooks work; no final art required.

## Full first playable acceptance (proposed test checklist)
All three [approved entities](AncientEntities.md) and all approved backgrounds must be playable from character creation through the escape. Each entity needs its permanent passive, three exclusive ultimates, corruption behaviour, distinctive starting spells, guidance, and dungeon challenge. Each background needs its approved encounter. Verify the boss, escape, immediate co-op unlock, and save/load of the bound entity. Placeholder assets are allowed. Tutorial length follows the time needed to teach the mechanics.
