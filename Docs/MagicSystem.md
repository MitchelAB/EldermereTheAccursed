# Magic resources · approved revision v1.0

[ResourceFramework](../magic_resource_revision/ResourceFramework.md) and the [42-spell catalogue](../magic_resource_revision/SpellResourceCatalogue.md) govern conflicting resource rules. Use the [supersession register](../magic_resource_revision/SupersessionRegister.md) and [integration guidance](../magic_resource_revision/Integration.md) together with the original magic_system catalogues. Preserve their targeting, progression, corruption effects, resistance, environmental restrictions and variations except where explicitly changed. ARPG Conversion v1.0 governs camera, movement and loadout. Earlier hand-slot rules are historical.

**Implementation is deferred.** The six-spell practice range still charges on release, sets individual cooldowns and regenerates at a fixed rate. Void Bolt and Shadow Lash still spend mana there. The practice Blood cost cannot kill. Sanguine Drain is absent from the executable. The tests for this build protect that existing behaviour and provide no evidence of revised mana behaviour.

## Permanent bonds and introduction

| Bond | Eligible schools | Introductory acquisition record pending Q37 | Permanent passive |
|---|---|---|---|
| The Unbound Void | Void, Gravity, Soul | Void Bolt, Gravitational Pull, Soul Strike | Void Hunger restores mana on kills within the shared cap |
| The Withered King | Necromancy, Shadow, Soul | Raise the Dead, Shadow Lash, Soul Strike | Death’s Servant strengthens undead and improves durability |
| The Crimson Sovereign | Blood, Gravity, Soul | Blood Lance, **Sanguine Drain**, Soul Strike | Forbidden Vitality restores health on eligible Blood damage |

The Sovereign addition is explicitly approved. Soul Strike remains common. Sovereign Gravity access comes later. Do not infer starting equipment, unlock order, reductions or a testing restriction from this table. See [Q37 and other decisions](OpenDecisions.md).

Keep 13 schools, 42 Accursed standards, 21 conventional NPC spells, nine exclusive ultimates and three permanent passives. Retain all 14 Gravity and 21 Soul variations. Conventional NPC casting uses cooldowns alone, with no mana or Accursed corruption. Preserve affinity exclusions in both directions. Players can assign any four eligible standards plus one separately equipped ultimate. There is no required generator slot. Rune grants occupy an existing slot and cannot bypass affinity. Casting permits movement and voluntary cancellation of sustained and charged spells.

## Resource rules

All three bonds use mana. Natural regeneration slows significantly in combat. Fixed roles survive mastery. Generators have no separate cooldown beyond casting speed. Ordinary generation requires successful enemy hits. Misses yield nothing. Spell-specific exceptions follow the authoritative catalogue.

| School | Generator | Spender | Mana utility | Summoning | Recovery |
|---|---|---|---|---|---|
| Void | Void Bolt | Void Pulse, Void Rift, Oblivion Mark | Rift Step, Void Shroud | — | Essence Devour |
| Gravity | — | Gravitational Launch, Crushing Gravity, Gravity Well | Gravitational Pull, Force Repulsion, Gravity Suspension, Gravitational Barrier | — | — |
| Necromancy | Withering Touch | Bone Spear, Corpse Rupture, Field of Decay | Unholy Restoration | Raise the Dead, Grave Guardian | — |
| Shadow | Shadow Lash | Tormenting Shadows, Shroud of Night | Veil of Darkness, Shadow Grasp, Dread Manifestation, Mark of Suffering | — | — |
| Blood | Sanguine Drain | Blood Lance, Crimson Eruption | Sanguine Bind, Crimson Carapace | Blood Sentinel | Sovereign's Tribute |
| Soul | — | Soul Strike, Soul Fracture, Soul Convergence | Soul Ward, Soul Link, Soul Sight | — | Soul Harvest |

* Void Bolt and Shadow Lash generate on hit. Essence Devour consumes mana while active and recovers more from affected enemies. Preserve its channel instability.
* Gravity cost varies with strength and affected mass. Check target mass, size and strength before use. Preserve variable sustained costs and exclusive interactions.
* Withering Touch applies an area curse. Count each successfully cursed enemy once per cast and cap that cast before applying the common rate limit. Instant ground area is the working interpretation. Assume no baseline damage or healing.
* Raise the Dead and Grave Guardian charge once with no upkeep. They persist until destroyed or dismissed, subject to capacity. Raise may use a corpse for a stronger servant. Guardian and Corpse Rupture require suitable corpses. Only selected passive or mastery upgrades enable undead mana recovery. Blood Sentinel remains temporary and costs mana to summon.
* Sanguine Drain invests mana once, then restores mana and health during successful channel contact. It retains flow reversal but is exempt from additional casting HP. Other mana-consuming Blood standards also charge HP at high corruption. Only extreme corruption permits lethal casting costs. Uncontrolled damage is separate. Sovereign's Tribute retains delayed healing and rupture risk.
* Soul Harvest costs no mana, has no cooldown and can claim each eligible defeated enemy only once. Preserve reversal and variants. Soul Ward and Soul Link each cost mana and have individual cooldowns. Prevent recursive transfers. Soul Sight pays once for a limited activation instead of sustaining a channel.
* Enforce one maximum mana recovery rate across generator hits, curse applications, kill/passive rewards, channels, harvests, fusion and unlocked summon rewards. The mana cap does not itself cap health recovery. Natural regeneration's exact treatment remains open.
* All nine ultimates use individual long cooldowns, no mana or new meter. Keep entity ownership and progression, mastery and story unlocks. Do not extend standard Blood HP charges to ultimates. The [integration table](../magic_resource_revision/Integration.md) lists each trio.

## Six release fusions

| Recipe | Inputs | Availability |
|---|---|---|
| Abyssal Collapse | Void Rift + Gravity Well | Solo and later private co-op |
| Kingdom of Rot | Shroud of Night + Field of Decay | Solo and later private co-op |
| Crimson Maelstrom | Crimson Eruption + Gravity Well | Solo and later private co-op |
| Sanguine Singularity | Void Rift + Blood Lance | Later private co-op only |
| Oblivion's Remains | Void Bolt + Bone Spear | Later private co-op only |
| Covenant of Agony | Shadow Grasp + Sanguine Bind | Later private co-op only |

Use only approved overlaps. Consume both live effects atomically once at no additional cost. Average contributing strength and corruption separately. Retain effects, risks, shared ownership, responsibility, eligible passives and kill credit without duplicating an owner. Save discoveries individually in spellbooks and campaign saves. No recursive chaining, extra recipes or affinity grants. Ordinary synergy remains separate.

Only Oblivion's Remains contains a generator. Credit the eligible Void Bolt owner immediately on activation, once within the common cap. Subsequent fusion damage never grants that generator reward. Independently eligible mana passives still share the limit. This rule does not authorise multiplayer work.

## Proposed implementation after authorisation

Keep stable spell IDs separate from the six practice indices and display names. Validate authority, affinity, targets and resource timing independently. Track cast, target, defeated-enemy and fusion instance identities. Send eligible gains through one ledger recording requested, accepted and clamped amounts. Keep health costs, healing and reversal damage distinct. No new runtime values are selected. Use the [acceptance list](Testing.md) before reporting revised gameplay.
