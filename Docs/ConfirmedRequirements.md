# Confirmed requirements register

Stable section IDs below index the approved baseline. Each paragraph is a requirement group; qualifiers explicitly marked proposed/open are not approved requirements. See GameDesign.md for context and OpenDesignDecisions.md for unresolved details. Do not interpret implementation readiness as completion.


## 1. Core vision

**REQ-01** — Original first-person story-driven dark fantasy action RPG in Unreal Engine 5, standalone singleplayer and private 1–4 player cooperation. Gothic stylised realism inspired by Diablo IV, atmospheric world and spectacular cinematic magic. PC-first development; Windows 11 reference machine Ryzen 7 5700X, RTX 5060, 32 GB RAM. Scalable graphics, recommended 60 FPS; 1080p initial test resolution is proposed, not a benchmark. No conventional melee combat: weapons are magical conduits.


## 2. Character and curse

**REQ-02** — The protagonist is one of the Accursed, extremely rare mortals with an ancient entity bound to their soul. Fully customisable character; select former background and entity at creation. Awakens cursed without remembering how; mystery revealed through story. Reluctant hero seeking solitude, drawn into world events. Corruption is part of existence, not a consumable or separate progression tree; develops naturally through story and consequences of actions. Power depends on choices and corruption. Ordinary people mostly fear the Accursed; some cult followers exist. Other Accursed encountered in story. Subtle glowing veins and eyes, progressive changes to hands/body; entity-specific appearance intensifies during casting. Fully voiced protagonist with selectable dialogue. Dark mystery, mild horror and epic fantasy.


## 3. World and mythology

**REQ-03** — Late medieval gothic architecture, civilisation recovering from a catastrophe that awakened powers. Magic common, warlock magic rare and dangerous. Humans only intelligent mortal race; supernatural creatures/entities exist. Ancient entities mistaken for gods; communication develops as curse strengthens. Separate explorable regions unlocked by story. Villages, towns, cities and kingdoms; NPC routines and dynamic events. Choices affect relationships, reputation and faction alliances. Starting settlement depends on background. Eight environments: ancient forests, gothic cities, medieval villages, haunted swamps, coastal regions, underground caverns, abandoned castles, rolling countryside. Predominantly dark but also beautiful peaceful areas. Horror primarily atmosphere and unsettling creatures.


## 4. Magic and spellcasting

**REQ-04** — Different entities grant different powers. Discovery via levelling/skill trees, books/scrolls/artefacts, story/entity and powerful enemies. First-person hand casting, weapon conduits and independent abilities; one spell per hand plus a couple of keybound spells. Elemental interactions and compatible spell fusion, including cooperative fusion. Mana/magical energy regenerates during combat; cooldowns also used; exact resource relationship open. Corruption influences magical capacity, power, abilities and appearance. Progression through skill points, use, knowledge, corruption mastery as part of natural development, and behaviour modifiers; no separate corruption progression tree. Instant, charged, sustained and ritual casting; styles depend on build. Physical, visual and environmental interactions. Entity powers and cinematic ultimates. Summoned creatures, companions and constructs (not travelling narrative NPC companions). A summoned skeleton may attack villagers, increasing owner's corruption and reducing settlement reputation. Player uses warlock magic, not conventional magic. Thirteen schools: Void, Infernal, Blood, Shadow, Necromancy, Arcane, Lightning, Gravity, Illusion, Healing, Protective, Nature, Soul. The approved entity roster and access rules are in [Ancient Entities](AncientEntities.md). Exact spells and balance remain open.


## 5. Combat and gameplay

**REQ-05** — Pace depends on build; selectable difficulty. Weapons including melee-shaped weapons are conduits only; engraved permanent runes grant spells, no ordinary melee attacks. Defence through dodging and movement. Targeting depends on spell. Crowd control with appropriate resistances. Enemy intelligence varies by type; bosses powerful, multi-phase, cinematic, with environmental interactions. Health recovery via regeneration, consumables, healing magic and rest. Death penalties depend on difficulty. Basic crouch/avoid-detection stealth. Enemy-specific weaknesses, resistances and tactics. No finishing moves. Most ordinary NPCs attackable with consequences. No survival mechanics. Equipment has stats, appearance and unique magical effects; flexible builds with meaningful specialisation. Enemies stop pursuit after distance. Twelve enemy categories: human bandits, corrupted humans, hostile conventional mages, undead creatures, supernatural beasts, cultists, ancient guardians, hostile Accursed, ancient entities, wild animals, religious hunters, corrupted wildlife.


## 6. Exploration

**REQ-06** — Regions vary in size; revisit unlocked regions via designated travel points. Travel on foot and via magical movement; fast travel through gateways/shrines. Rewards: equipment, resources, secret quests, characters, ancient knowledge and magic. Map revealed through exploration, optional markers. Handcrafted story dungeons plus optional repeatable dungeons with randomised enemies, encounters and rewards; layout randomisation undecided. Magical puzzles require specific abilities. Physical/magical environmental interaction; magic reveals hidden passages/secrets. Dynamic day/night with time-specific quests and supernatural events. Dynamic weather atmospheric only. Locations change through story, choices and dynamic events. Settlement services vary by size/importance; no property ownership. Side quests via noticeboards, rumours and conversations. All enemies scale with player level. Optional activities: hidden treasure, ancient rituals, rare roaming bosses, bounty hunting, faction encounters, rescuing travellers, secret cult gatherings, collecting lore/historical records, settlement defence.


**REQ-06A** — Eldermere comprises western Valemere, northern Gravenwald, eastern coastal Aethermoor, and central landlocked Caelrath. Caelrath is the largest region. Each region is internally seamless with story-gated entry, and inactive regions may unload. Ancient stone gateways appear inert to ordinary inhabitants and awaken through the bound entity of an Accursed player. Each approved entity receives distinct teleport animation. Shrine travel remains supported. See the [world integration and blockout envelopes](WorldGeography.md).

## 7. Story

**REQ-07** — The Black Dawn occurred 10–20 years ago; survivors remember it. True cause is a story mystery. Entity origins and relationships mysterious, revealed during story; religions and kingdoms have conflicting accounts. Protagonist awakens cursed with no memory of how, selects entity at creation, discovers affliction and voluntarily travels alone. Main story combines uncovering Black Dawn, entity intentions, conflicts between kingdoms/religions/Accursed and preventing another catastrophe. True antagonist hidden until later. Entity relationship depends on decisions. Main campaign 15–25 hours; branching regional storylines with major consequences, morally grey choices, competing major faction paths. No travelling narrative NPC companions (summons and co-op allowed). Multiple endings based on decisions, corruption, entity relationship and factions. Continue exploration and quests after main story.


## 8. Progression and equipment

**REQ-08** — XP from combat, quests, exploration and magical mastery. Level cap after balancing. Attributes, school and entity progression; simple stats health, mana, magical power. Skill reset via specialist NPCs/shrines. Equipment quality defined by magical properties and runes rather than conventional rarity emphasis. Loot from enemies, dungeons, quests and hidden discoveries; merchant equipment acquisition not approved. Randomised stats/modifiers; permanent runes unique to each weapon. Unlimited materials, limited equipment storage. Original equipment appearance retained, no transmog. No crafting or equipment upgrading. Universal gold; sell/discard/dismantle. Only certain magical items deteriorate. Powerful equipment requires level and affinity. Unique named artefacts with history, appearance and powerful abilities. Material uses and restoration rules open.


## 9. Multiplayer

**REQ-09** — Private 1–4 player sessions hosted on a player's PC. Characters tied to campaign saves. Join after individual introduction or compatible chapter; exact compatibility open, no co-op before tutorial escape. Every participating player's story progresses. Important decisions voted on; host breaks ties. Personal loot visible only to owner. Trade only items discovered during current cooperative session. Individual enemy scaling plus party-size difficulty scaling. Compatible cooperative spell fusion. Friendly fire only certain dangerous/uncontrolled spells. Teammates revive fallen players, affecting corruption of both. Individual reputation; serious incidents may affect whole party. Independent exploration, regroup for major story events. Host departure saves and closes session for everyone. External communication only (e.g. Discord). Difficulty established at campaign creation, cannot change during session. Public matchmaking, dedicated servers, competitive PvP and integrated chat outside approved scope.


## 10. Graphics, effects and sound

**REQ-10** — Stylised realism inspired by Diablo IV; cinematic light/dark contrast; large environments with moderate detail; subtle mist/particles; gothic realism with elaborate fantasy clothing/armour. Adjustable blood/gore. Each school has unique runes, symbols, animations, effects and environmental identity. Casting complexity depends on casting type. Powerful spells may use lighting, smoke, shockwaves, distortion, debris, physical reactions and lingering residue as appropriate. Entity-specific corruption appearance intensifies during casting. Brief cinematic first-person ultimate sequences. Adjustable personal and teammate spell intensity. Atmospheric ambient music dynamically responds to combat, story and corruption. Basic environmental ambient sounds. School-specific spell sounds evolve with power/corruption. Unique entity voices become clearer with corruption. Scalable graphics recommended 60 FPS; full graphics customisation including spell intensity, bloom, motion blur, camera shake and upscaling.


## 11. UI and accessibility

**REQ-11** — Minimalistic dark fantasy UI; fully configurable HUD visibility; horizontal health/mana bars; corruption indicator plus physical changes. Only elite/boss enemy health bars; optional damage numbers. Inventory equipment slots, item grid and character preview. Spellbook organised by school. Quest journal with optional on-screen objectives. World map navigation, no permanent compass/minimap. Cinematic dialogue with selectable responses. Compare equipment stats, magical effects and permanent runes. Keyboard/mouse only; fully rebindable controls, sensitivity, hold/toggle. Extensive accessibility including reduced flashing, visual assistance and motion sensitivity. Tutorials integrated into introductory chapter. Autosaves and multiple manual slots. Singleplayer pause; multiplayer pause via party voting. Main menu displays player's character in atmospheric environment.


## 12. First playable chapter

**REQ-12** — Opening cinematic introduces Black Dawn, then character creation. Select entity from list with descriptions; all planned entities and backgrounds available in first playable build. Background determines settlement and first combat encounter. Initial environment village, forest and abandoned dungeon. Protagonist accidentally manifests powers defending themselves from attacker during ordinary life, initially unwitnessed. Entity instinctively grants unique starting spell selection. After first Accursed interaction protagonist falls into abandoned dungeon serving as tutorial. Entity-specific guidance styles and magical challenges. First boss corrupted supernatural beast. After escape leave region and begin travelling alone; co-op unlocks immediately after dungeon escape. Chapter lasts as long as necessary to teach core mechanics naturally. First playable milestone is functional gameplay prototype with placeholder assets, not release-quality art. The three approved entities and all approved backgrounds must be playable. Exact background content and count remain open. See [Ancient Entities](AncientEntities.md) for the three entity-specific introductions.
