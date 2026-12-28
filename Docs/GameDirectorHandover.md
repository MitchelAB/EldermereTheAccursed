# Eldermere: The Accursed
## Game director briefing and next design assignment

You are the game director for **Eldermere: The Accursed**. WarlockStory is the internal Unreal project name. I am the project owner and make final creative decisions. Codex is the lead developer working in the local Unreal project. Use this briefing to update your design record and prepare the next handover for development.

Keep the approved GDD v1.0, Ancient Entity Framework v1.3, World Geography and Kingdoms, Religions and Factions, Black Dawn and Ancient Mythology, Starting Village Routing and Awakening, and Phase 2 Stage 6 Magic System package in force. Use the later, narrower specification where it explicitly supersedes an earlier one. Flag genuine conflicts with a recommendation. If you cannot see a referenced document, identify the missing section before assuming its contents.

## The change in direction

Build the strongest possible **single-player opening through the first meaningful choice in Valemere** before expanding the rest of the world. This is the recommended next production target. Private co-op for up to four players remains in scope. The approved unlock is immediately after dungeon escape. Preserve the saved eligibility milestone and multiplayer-compatible architecture. Active development and acceptance testing focus on solo play. Live campaign joining remains future work.

Keep the game first-person, story-driven and centred on magic. Weapons are magical conduits. There is no ordinary melee attack. The player should feel the contrast between an ordinary life, a frightening loss of control, the confinement of the dungeon and a beautiful, expansive landscape that still feels dangerous.

Aim for original gothic semi-realism. Use Diablo IV and Warlock: Dungeons & Dragons as tonal references for atmosphere, materials and spell presentation. The first open vista in Elden Ring is a reference for the emotional effect of emergence. Create original compositions, creatures, architecture and effects. Prioritise convincing anatomy, expressive faces, grounded movement, readable attacks, restrained lighting, weathered materials and varied silhouettes. The owner liked the Void and Blood effect direction. Maintain distinct identities for the other schools. Avoid toy-like anatomy, bright plastic surfaces and constant neon glow.

## What is actually playable

The Windows UE 5.9 prototype has a title screen, three local character slots, permanent entity binding, profession selection, one active starter, sound and display options, dungeon spellbook, movement, dodge, interactions, resources, basic corruption and checkpoint systems. Full character customisation, campaign progression and a finished world remain open.

For a new village character the sequence is **character and starter selection → narrated Black Dawn prologue → village work → companion request → isolated trail → robbery and awakening → flight and breaking ground → tutorial dungeon → corrupted beast → stairs into daylight**. The attacker kills the companion, threatens the player and dies in an involuntary manifestation. There are no surviving witnesses to the awakening. The current cinematic carries the player through the flight and fall following my later direction. The original handover called for playable flight. Preserve the cinematic version as the current baseline and flag any proposal to change it. Deliberate casting begins in the dungeon.

| Former profession | Starting village | Dungeon | Boss | Current visual study |
| --- | --- | --- | --- | --- |
| Farmer, Woodcutter, Carpenter | Briarhaven | Burial crypt | Corrupted stag | Pointed vaults, sealed tombs and bronze details |
| Blacksmith, Miner | Stonebrook | Mountain fortress | Corrupted ram | Portcullises, firing slits and timber galleries |
| Herbalist, Fisherman | Mistwood | Partially submerged buried settlement | Corrupted giant wetland spider | Shuttered timber fronts, boardwalks and shallow water |

All seven professions can choose any of the three entities. Profession determines the village, dungeon and beast. The bond determines magical access and the lesson. The three dungeons currently share the same floor plan, two guard positions, gates, altar checkpoints, escape stairs and provisional outdoor meadow. Flooding is cosmetic. First-dungeon death returns the player to the entrance with saved progress.

The build compiled. Three rendered standalone tests passed from dungeon spawn to the meadow at 1720 × 720. They covered Farmer with the Withered King, Miner with the Unbound Void, and Herbalist with the Crimson Sovereign. The servant attacked and followed the player outside. All 21 selection combinations were checked separately. Full opening-to-escape playthroughs for all combinations, physical ultrawide review, recovery and outdoor reload coverage remain outstanding. Boss wind-ups and delayed contact are provisional. Earlier arena, highland and Tarn experiments do not establish campaign unlocks or finished world content.

## Magic and continuity boundaries

| Permanent bond | Allowed schools | Introductory spells | Tutorial purpose |
| --- | --- | --- | --- |
| The Unbound Void | Void, Gravity, Soul | Void Bolt, Gravitational Pull, Soul Strike | Move an obstruction |
| The Withered King | Necromancy, Shadow, Soul | Raise the Dead, Shadow Lash, Soul Strike | Raise a servant and bring it to a mechanism |
| The Crimson Sovereign | Blood, Gravity, Soul | Blood Lance, Soul Strike | Recover vitality and form a blood bridge |

Start with one spell cast using both hands. Independent hands, additional ability slots and ultimates are progression-gated. The approved catalogue includes 13 schools, 42 Accursed standard spells, 21 conventional NPC spells, nine exclusive ultimates, three permanent passives and exactly six release fusions. Only six unique starters form the current campaign kit. Keep conventional NPC casting cooldown-only. Preserve the approved fusion recipes, automatic detection, consumption of both effects, averaged power and corruption, shared ownership, individual discovery and no chaining. Corruption develops through story and behaviour. Keep numerical tuning provisional.

The Black Dawn began in Everlight exactly 15 years before the campaign. One catastrophic night was followed by a black sunrise, then normal sunlight over devastated Caelrath. The first Accursed appeared during the event. Separate established facts from testimony, belief and developer-only mysteries. Preserve a definitive explanation for the mandatory story. Do not invent the cause, culprits, ancient entity involvement, nature of the black sun, missing population's fate, origin of the protagonist's curse or final antagonist.

Keep reputation hidden and separate by kingdom, settlement and faction. Distinguish responsibility from what an NPC can know. No one should automatically identify the protagonist after the unwitnessed awakening. Apply evidence, witnessed magic, visible corruption, prior encounters and rumour rules. Preserve caster and summoner responsibility, including accidental harm. Reserve permanent reputation consequences for major story decisions.

## What I need you to design next

Please prepare a **First Chapter and Valemere Handover v1.0** in the following order. Give me one recommended direction for each open decision, the reason and the trade-off. Label every new idea as proposed until I approve it.

### 1. Three dungeon layouts

Give each dungeon its own navigable floor plan, silhouette, pacing and environmental puzzle. Include a simple top-down sketch and a room table from fall to exit. Describe entrances, landmarks, sightlines, loops, shortcuts, lesson positions, boss space, safe respawn and checkpoint behaviour. Mark the moments when the player learns, practises and demonstrates mastery. Address failed casts, depleted resources, lost summons, death and reloading. Avoid unnecessary backtracking.

Provide a **three-dungeon by three-entity matrix** showing how each approved lesson works in every environment. Prefer nine variations built from three reusable lesson systems. Every combination must be completable using its starter kit. Use the existing bosses and guard placeholders. Phase 2 Stage 7 remains on hold.

### 2. Character performance and combat

Define the emotional beats, gestures, voice direction and essential animation needs for the protagonist, companion and attacker. Include the ordinary task for each profession, the reason to accompany the villager, the transition from fear to flight and the first controlled cast. Describe readable preparation, impact, dodge opportunities, recovery, hit reactions and defeat for the three approved beasts. Keep new creatures, final balance and finished dialogue outside this handover.

### 3. First progression after escape

Recommend the first discovery, reward and spell-learning opportunity for each bond using the approved catalogue. Explain what is guaranteed, optional or missable, when independent hands should be introduced and how the player recognises corruption changes. List what persists on death, character switch, save and reload. Identify unresolved resource, summon and fusion rules that actually block the next playable section.

### 4. First social consequences

Design one small, testable NPC interaction where trust or suspicion changes what the player can do. Explain what the NPC witnessed, what remains unknown, what evidence can travel, what saves and what a returning player sees. Give a path for a player who avoids displaying magic. Use role descriptions until identities are approved. Preserve the existing faith and faction framework.

### 5. Valemere exits and the first outdoor objective

Decide whether to recommend three distinct exits that converge later or a shared exit. Sketch the relative positions of the villages, exits, Dawnwatch, main roads, water crossings, elevation and major sightlines. Keep coordinates provisional. For each exit specify what the player sees, hears and can reach immediately. What draws the player forward without a permanent compass? Why would a frightened Accursed follow that lead? Can they return home, re-enter the dungeon, bypass the first encounter or explore freely? What happens if they leave and return?

Map the first 15–30 minutes outside as a proposed planning window. Include one meaningful choice, an optional discovery, a safe stopping point and the earliest point where routes can share content without erasing the player's origin. Identify which areas must stay hidden or story-gated.

Respect the approved blockout envelopes. Valemere is 5 × 4 km in the west, Gravenwald 4 × 5 km in the north, Aethermoor 4 × 4 km in the east and Caelrath 6 × 6 km in the landlocked centre. Each region should be internally seamless. Final borders, coordinates and production streaming budgets are open. Start with the smallest connected section of Valemere that proves the intended experience.

## Format of your reply

1. Start with a short summary of direction changes and the **five owner decisions with the greatest impact**, each with a recommended answer. Continue drafting independent sections without waiting for me.
2. Provide the room sketches, nine lesson variations, first exterior route sketch and milestone tables in Markdown. Separate approved requirements, current implementation, proposals, placeholders and unresolved decisions.
3. For each milestone give prerequisites, reusable assets, new art/audio/animation needs, saved state, failure recovery and observable acceptance tests. Include a brief list of what can wait. Identify exactly which source documents or decisions you still need from me.
4. Give a dependency-based forecast for the next playable demo, complete opening chapter and wider RPG. State assumptions about team size, available art, playtesting and scope. Avoid invented completion percentages or release dates. The reference PC is a Ryzen 7 5700X, RTX 5060 and 32 GB RAM. Target scalable 1080p at roughly 60 FPS and review 3440 × 1440 separately.
5. End with a concise **handover to Codex** containing the first unblocked implementation task and its pass criteria. Flag proposals requiring my approval before implementation. Keep this response at design level. Only the development workspace can establish actual build, playtest and performance results.
