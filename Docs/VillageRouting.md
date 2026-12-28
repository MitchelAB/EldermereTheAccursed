# WarlockStory — Starting Village Routing and Awakening Cinematic

Implement the foundational starting village routing and introductory awakening cinematic systems using the existing approved WarlockStory design documentation.

Read AGENTS.md, the GDD, character background specifications, world geography, ancient entity specifications, magic system documentation and visual direction requirements before making changes.

## 1. Starting village assignment

The player's former profession determines their starting village. Their chosen ancient entity determines their magical abilities, awakening manifestation and dungeon challenges.

| Profession | Starting village |
|---|---|
| Farmer | Briarhaven |
| Woodcutter | Briarhaven |
| Carpenter | Briarhaven |
| Blacksmith | Stonebrook |
| Miner | Stonebrook |
| Herbalist | Mistwood |
| Fisherman | Mistwood |

All 21 profession and ancient entity combinations must be supported.

Do not restrict ancient entity selection according to the starting village.

## 2. Village environments

### Briarhaven
- Rural medieval settlement bordering an ancient forest.
- Timber buildings, thatched roofs and surrounding countryside.
- Awakening encounter along an isolated forest trail.
- Dungeon: ancient underground burial crypt.
- Dungeon boss: corrupted supernatural stag.

### Stonebrook
- Medieval settlement situated among rocky hills and mountainous woodland.
- Timber and stone buildings.
- Awakening encounter along an isolated rocky hillside trail.
- Dungeon: abandoned mountain fortress.
- Dungeon boss: corrupted supernatural ram.

### Mistwood
- Isolated medieval wetland settlement.
- Raised timber buildings, marshland and misty surroundings.
- Awakening encounter along a marshland trail near an abandoned bridge.
- Dungeon: partially submerged buried settlement.
- Dungeon boss: corrupted giant wetland spider.

Exact village layouts, building placements and physical distances will be provided separately. Use clearly documented provisional blockouts where necessary.

## 3. Mandatory introductory gameplay sequence

Implement a reusable introductory sequence:

1. Character creation.
2. Load the profession-assigned starting village.
3. Establish the protagonist's ordinary life.
4. An NPC requests assistance.
5. The player accompanies the NPC outside the village.
6. Both follow an isolated trail.
7. The player reaches the awakening cinematic trigger.
8. The awakening cinematic plays.
9. First-person player control is restored.
10. The protagonist flees towards the dungeon.
11. The protagonist accidentally falls into the abandoned dungeon.
12. Controlled spellcasting is introduced inside the dungeon.
13. The player completes entity-specific challenges.
14. The player defeats the village-specific dungeon boss.
15. The player escapes the dungeon.
16. Private cooperative multiplayer becomes available.

The awakening must never occur within the village itself.

## 4. Awakening cinematic

The awakening encounter must be a real-time in-game cinematic using Unreal Engine Sequencer, not a pre-rendered video or playable combat encounter.

The cinematic must support:

- The player's customised character.
- The correct village environment.
- The appropriate companion NPC and attacker.
- All three ancient entities.
- Entity-specific magical manifestations.
- Seamless transitions between first-person gameplay and cinematic presentation.

### Cinematic sequence

- An attacker confronts the protagonist and accompanying NPC during an attempted robbery.
- The companion is killed.
- The attacker threatens the protagonist.
- The protagonist instinctively manifests uncontrolled ancient magic.
- The magical manifestation kills the attacker.
- The protagonist reacts with shock and confusion.
- The cinematic ends and first-person gameplay resumes.

No surviving witnesses may observe the awakening.

Do not introduce quick-time events or require the player to deliberately cast a spell.

### Entity-specific manifestation direction

**The Unbound Void:** Purple-black supernatural energy, spatial distortion, disrupted lighting and unstable ruptures.

**The Withered King:** Deep crimson necromantic energy, charcoal darkness and supernatural decay.

**The Crimson Sovereign:** Violent fluid crimson energy, supernatural blood manifestations and restrained golden highlights.

These are visual directions. Exact choreography and dialogue will be finalised separately.

## 5. Dungeon escape route

After the awakening cinematic, restore player control and allow the protagonist to flee along a naturally guided route towards the dungeon.

Use terrain, trails, vegetation, landmarks and environmental design to guide movement.

The dungeon entry must feel accidental rather than like a deliberate decision to explore a dungeon.

A short separate in-game sequence may be used for the accidental fall as a provisional implementation.

## 6. Introductory spell availability

### The Unbound Void
- Void Bolt
- Gravitational Pull
- Soul Strike

### The Withered King
- Raise the Dead
- Shadow Lash
- Soul Strike

### The Crimson Sovereign
- Blood Lance
- Soul Strike

Preserve the approved spell acquisition rules, casting restrictions, corruption behaviours and character progression requirements.

Learning several spells does not automatically unlock independent hand casting or additional spell slots.

## 7. Technical implementation

Create a reusable, data-driven routing system rather than hardcoding separate gameplay systems for all 21 combinations.

Support:

- Profession-to-village assignment.
- Village-specific spawn locations.
- NPC meeting points.
- NPC navigation and accompanying behaviour.
- Trail waypoints.
- Cinematic trigger volumes.
- Entity-specific cinematic variations.
- Escape routes.
- Dungeon entry and exit triggers.
- Introductory progression states.
- Spell acquisition triggers.
- Save and checkpoint persistence.
- Prevention of duplicate cinematic activation.
- Cooperative multiplayer unlocking after dungeon escape.

Create development-only controls allowing individual stages of the introductory sequence to be tested without repeatedly completing character creation.

Preserve all existing functional gameplay systems and the Arcane Testing Grounds.

## 8. Mandatory visual direction

Maintain the approved Diablo IV-inspired gothic semi-realistic art direction while preserving WarlockStory's original identity.

Prioritise:

- Realistic medieval architecture.
- Believable environmental scale.
- Weathered stone and timber.
- Natural terrain and vegetation.
- Atmospheric cinematic lighting.
- Realistic character proportions.
- Convincing character animations.
- Layered Niagara magical effects.
- Natural-looking physical materials.

Avoid cartoon-like environments, oversized objects, exaggerated character proportions, plastic-looking materials and generic low-poly fantasy aesthetics in production-quality assets.

Functional blockouts are acceptable but must be explicitly identified as temporary.

## 9. Implementation priority

Work towards a functional vertical slice in the following order:

1. Profession and village routing.
2. Walkable village blockout.
3. NPC meeting and accompanying behaviour.
4. Walkable isolated trail.
5. Awakening cinematic framework.
6. Entity-specific magical manifestations.
7. Player-controlled escape route.
8. Dungeon entry transition.
9. Walkable dungeon environment.
10. Introductory spellcasting.
11. Visual refinement and performance testing.

Establish one complete representative route before duplicating the structure across all three villages.

Do not independently finalise unresolved village layouts, story dialogue or detailed quest content.

## 10. Acceptance testing and reporting

Test all 21 profession and entity routing combinations.

Demonstrate at least one complete functional route from village spawn through the awakening cinematic and into the starting dungeon.

Provide:

- Actual first-person Unreal Engine screenshots.
- Top-down screenshots of provisional village and trail layouts.
- Awakening cinematic screenshots or captured footage where possible.
- Dungeon exploration screenshots.
- Spellcasting test results.
- Compile and gameplay test results.
- Measured performance.
- Files and assets created or modified.
- Outstanding bugs and blockers.
- Any additional design decisions required from me.

Target scalable 1080p gameplay at 60 FPS on the existing development hardware.

Do not claim successful implementation without testing evidence.

Update persistent project documentation and record unresolved routing requirements.

Phase 2 Stage 7 remains on hold while implementation and visual quality catch up.

Begin by auditing the existing project and implementing the reusable village routing and awakening cinematic foundations.