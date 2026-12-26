# Ancient entities

[Ancient Entities Content Package v1.0](../ancient_entities/README.md) is the approved source. Its [Framework v1.3 and entity specifications](../ancient_entities/AncientEntities.md) govern the roster and override earlier affinity assignments. The rest of GDD v1.0 remains in effect.

| Playable entity | Primary | Secondary | Permanent passive | Exclusive ultimates |
| --- | --- | --- | --- | --- |
| The Unbound Void | Void | Gravity, Soul | Void Hunger restores magical energy on defeating enemies | Event Horizon, Nullification, Devouring Void |
| The Withered King | Necromancy | Shadow, Soul | Death's Servant strengthens summoned undead and increases their durability | Army of the Damned, Death's Grasp, Withered Incarnation |
| The Crimson Sovereign | Blood | Gravity, Soul | Forbidden Vitality restores health from a portion of damage dealt by Blood spells | Blood Dominion, Crimson Legion, Sovereign Ascension |

Choose a binding from a descriptive list at character creation. It remains fixed for that campaign character. Learning, equipment-granted spells, equipping, and casting must check the character's three schools on the authority. Primary affinity grants exclusive spells and interactions. Infernal, Lightning, Arcane, Illusion, Healing, Protective, and Nature are restricted to non-Accursed users. Similar effects confer no extra school access. The Withered King's vitality mechanics remain Necromancy.

The Unbound Void starts with Void projectiles and gravity manipulation, with a tutorial that moves objects around obstacles. Corruption brings dark veins, eyes and cracks, spatial distortions, and uncontrolled rifts dangerous to the caster. The Withered King starts with summoning, offensive magic, and vitality manipulation, with a tutorial that reanimates corpses to open passages. Corruption brings skeletal deterioration, crimson features, disobedient summons, unintended resurrection, and dangerous soul manipulation and curses. The Crimson Sovereign starts with Blood projectiles and life drain, with a tutorial that forms blood bridges and removes obstacles. Corruption brings crimson and golden markings, visible constructs, and risks that include health drain, unintended targets, unruly constructs, and unpredictable vitality.

All three entities are required in the first playable prototype. Preserve the Black Dawn opening, the background-specific first manifestation, the tutorial dungeon with entity guidance and challenges, the corrupted supernatural beast boss, and the immediate co-op unlock after escape. Entity voices and temptations develop with corruption and choices. Corruption increases power and introduces entity-specific danger through story and behaviour, without a separate skill tree or forced player actions. Final spells, timing, effect values, layouts, and exact consequences remain [open](../ancient_entities/OpenDecisions.md).

## Implementation status

Unreal entity data assets contain stable IDs, the approved schools, passive and ultimate IDs, starting ability roles, and tutorial and corruption profile IDs. Player State owns an authority-only one-time binding and validates spell access through equip and cast. The Withered King's arena minion exercises Death's Servant with provisional durability and damage multipliers. Campaign creation, save integration, learning and equipment grants, the other passives, ultimate mechanics, corruption events, and playable introductory variants remain pending. Arena practice leaves the campaign binding intact.
