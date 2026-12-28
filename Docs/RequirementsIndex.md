# Eldermere The Accursed · requirements index

## Authority and intake

Review incoming frameworks on `main` under [GameDesign](GameDesign/). Record the source revision and scope, compare it with existing requirements and preserve compatible decisions. Distinguish approved rules, recommendations and unresolved work. Update this index, [open decisions](OpenDecisions.md), [roadmap](Roadmap.md) and [development log](DevelopmentLog.md) without changing the submitted specification. Design acceptance and permission to implement are separate.

| Source | Governs |
|---|---|
| [Magic Resource Revision v1.1](GameDesign/magic_resource_revision/README.md) · `864fac10dad9d484f51fed69864674aa96f18145` | Resources and introductory acquisition. Use the [framework](GameDesign/magic_resource_revision/ResourceFramework.md), [spell catalogue](GameDesign/magic_resource_revision/SpellResourceCatalogue.md) and [supersession register](GameDesign/magic_resource_revision/SupersessionRegister.md) together. |
| ARPG Conversion Framework v1.0 and Art Direction v1.0 | Retain solo-first isometric play, click movement, adjustable zoom, cursor dodge, moving casts and the painterly gothic environment benchmark. Target 3440 × 1440 at 60 FPS or higher. These handovers remain separate from the seven-file revision. |
| `archive/first-person` · `baed84a8920b0d2df394eca23cc3c3681b7e2a3f` | Consult `Docs/GameDesign.md`, `ancient_entities/` and `magic_system/` for retained lore, bonds, spell effects, restrictions, variations and progression. Earlier hand slots, introductory grants and incompatible resource rules are historical. Do not merge the archive. |

## Approved acquisition rule

Each permanently bound character learns **exactly one spell during the introductory dungeon**. Counting learned spells is independent of how many slots are equipped. All other spells become learnable only after escape through existing approved acquisition sources. Escape does not grant the remaining catalogue automatically.

This resolves Q37 and supersedes Q35's universal introductory Soul Strike, the earlier Q37 addition of Sanguine Drain alongside Blood Lance and Soul Strike, and all other multi-spell introductions. Soul Strike remains a spender available to all three bonds later. Practice kits, past tests and the involuntary Awakening manifestation do not establish learned campaign spells.

| Permanent bond | Retained schools | Recommended starter pending confirmation | Archived prerequisite to revisit |
|---|---|---|---|
| The Unbound Void | Void, Gravity, Soul | Void Bolt | Moving a blocking stone with Gravitational Pull |
| The Withered King | Necromancy, Shadow, Soul | Shadow Lash | Raising a servant to open a passage |
| The Crimson Sovereign | Blood, Gravity, Soul | Sanguine Drain | Creating a blood bridge |

No route may require an unlearned spell. Keep the existing profession and village assignments. Obtain approval before committing to starter choices or replacement puzzles. See [tutorial dependencies](OpenDecisions.md).

## Approved resource rules

- Any four eligible standard spells may occupy the configurable slots. No generator is compulsory. Keep one separate ultimate slot. Runes cannot bypass affinity. Mastery cannot change resource roles. Preserve movement, voluntary cancellation and spell-specific targeting.
- Mana regenerates more slowly in combat. Generators have no individual cooldown beyond casting speed. Void Bolt and Shadow Lash generate on successful enemy hits. Withering Touch generates per successfully cursed enemy in an area, capped per cast. Sanguine Drain invests mana, then restores mana and health during successful channel contact. Misses grant nothing.
- One maximum recovery rate covers generator, curse, channel, harvest, kill, passive, eligible summon and fusion mana gains. Health recovery remains distinct. Treatment of natural regeneration within the limit is open.
- Retain all fixed spender, utility, summoning and recovery classifications in the [42-row catalogue](GameDesign/magic_resource_revision/SpellResourceCatalogue.md). Bone Spear and Blood Lance spend mana. Essence Devour consumes mana while recovering more from affected enemies. Gravity costs vary with strength and mass. Preserve size, mass and strength checks.
- Raise the Dead and Grave Guardian each charge once with no upkeep. Retain corpse rules, capacity and persistence until dismissal or destruction. Undead generate mana only with selected upgrades. Blood Sentinel remains temporary and costs mana to summon.
- Mana-consuming Blood standards charge additional HP at high corruption except Sanguine Drain. Only extreme corruption permits lethal casting costs. Reversal and uncontrolled effect damage remain separate risks. Preserve delayed healing from Sovereign’s Tribute.
- Soul Harvest costs no mana, has no cooldown and permits one harvest per eligible defeated enemy. Soul Sight pays once for a limited activation. Soul Ward and Soul Link each use mana and their own cooldown. Retain variants and corruption risks.
- All nine exclusive ultimates use individual long cooldowns without mana or a new meter. Preserve unlock requirements and permanent passives. Void Hunger's mana gains share the cap. Death’s Servant retains its undead bonuses and Forbidden Vitality retains eligible Blood healing.

## Retained catalogue and fusion contracts

Keep 13 schools, all 42 Accursed standards, 21 cooldown-only conventional NPC spells, nine ultimates and three permanent passives. Retain all 14 Gravity and 21 Soul variations, permanent binding, school restrictions, corruption, summon and environmental rules. Conventional NPCs do not simulate player mana or corruption.

Exactly [six recipes](GameDesign/magic_resource_revision/Integration.md) remain. Abyssal Collapse, Kingdom of Rot and Crimson Maelstrom support solo play and later private co-op. Sanguine Singularity, Oblivion’s Remains and Covenant of Agony remain reserved for later co-op.

Approved overlaps consume both original instances once with no extra cost or chaining. Average contributing strength and corruption separately. Preserve ownership, responsibility, eligible passives, kill credit and individual spellbook and save discovery without duplicate credit. Only Oblivion’s Remains pairs a generator with a spender. Credit the eligible Void Bolt owner immediately at fusion activation within the shared limit. Later fusion hits cannot generate that reward again.

The [integration instructions](GameDesign/magic_resource_revision/CodexPrompt.md) and proposed implementation guidance do not advance development scope. No runtime behaviour or performance result is implied by this index.
