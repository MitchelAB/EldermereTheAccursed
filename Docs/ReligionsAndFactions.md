# Religions and factions

The [approved v1.0 package](../religions_and_factions/README.md) adds the religious, political, supernatural, and reputation frameworks to GDD v1.0. Refer to the source for detailed content. Its `CodexIntegration.md` contains proposals. The approved background routes, regions, ancient entities, and school restrictions continue to govern their own systems.

## The Eternal Faith

The dominant faith comprises three competing denominations. Each claims its own god is the sole divine being. Their leaders sincerely believe the teachings and do not know the true identities. Communities determine influence across kingdom boundaries. Institutions compete with monarchies, magical institutions, and rival denominations. They interpret Black Dawn as punishment, teach repentance and obedience, view conventional magic as dangerous or heretical, and seek to destroy the Accursed. Local ceremonies, charities, religious courts, and public punishments express those beliefs.

Divine punishment is the faith's interpretation. The approved [Black Dawn continuity](BlackDawn.md) distinguishes that belief from the historical events and the explanation reserved for the main campaign.

| Denomination | Worship, leadership, and headquarters | Public practice and Accursed pursuit |
| --- | --- | --- |
| Church of the Silent Light | Aelthar, creation, balance, and harmony. Grand Pontiff in Dawnwatch, Valemere. Three interlocking circles, ivory and dark blue. | Silent prayer, charity, and purification. Religious authorities, courts, and allied political institutions pursue the Accursed. [Specification](../religions_and_factions/ChurchOfTheSilentLight.md) |
| Order of the Sacred Cycle | Seradun, life, death, and rebirth. Voice of Seradun in Grimwatch, Gravenwald. Rooted tree within a circle, ivory, emerald, and bronze. | Funerals, spiritual endurance, and sacred gardens. Religious courts and allied military institutions pursue the Accursed. [Specification](../religions_and_factions/OrderOfTheSacredCycle.md) |
| Order of the Sacred Crown | Aurevian, leadership, unity, and civilisation. Keeper of the Sacred Crown in Silverhold, Aethermoor. Crown within a radiant halo, purple and gold. | Public ceremonies, declarations of devotion, and charity. Loyal followers expose and pursue the Accursed, supported by courts and political pressure. [Specification](../religions_and_factions/OrderOfTheSacredCrown.md) |

**Developer spoilers.** Aelthar is the Unbound Void, Seradun is the Withered King, and Aurevian is the Crimson Sovereign. These identities do not expand the entity roster or magical permissions. Treat each denomination's public beliefs and actual character knowledge separately when authoring dialogue and discoveries. [Eternal Faith framework](../religions_and_factions/EternalFaith.md)

## Political, military, cultist, and supernatural groups

- Political and military factions are mostly local. Valemere has royal governors and merchant guilds, Gravenwald has military loyalists and rival commanders, Aethermoor has royal loyalists and competing convent members, and Caelrath has competing expeditions, scavengers, survivors, and mercenaries with no recognised government. General neutrality toward the Accursed allows local responses to threats and preserves Gravenwald's active hunting. Temporary alliances can affect protection, commerce, political pressure, territory, and encounters. Formal membership is outside the approved design. Equipment rewards follow existing loot rules. [Political and military framework](../religions_and_factions/PoliticalMilitaryFactions.md)
- Cults are independent local groups with varying motives, knowledge, and attitudes. Discovery can come from exploration, investigation, dynamic encounters, and story events. Cooperation and rivalry are situational. Rituals can give ordinary cultists temporary supernatural effects. They grant neither restricted schools nor soul binding. Failed or unstable rituals can release hostile supernatural creatures. Corrupted humans, hostile Accursed, and supernatural creatures have no universal hierarchy. Name and develop larger cults with story and mythology work and smaller groups with regional quests. [Cultist and supernatural framework](../religions_and_factions/CultistSupernaturalFactions.md)

## Reputation and recognition

- Maintain separate, hidden kingdom, settlement, and faction reputation for each player. Use dialogue, behaviour, and relevant journal updates for feedback. Higher trust can open information, commercial benefits, and additional quests. Distrust can lead to avoidance, restrictions, and hostility. Authority responses depend on severity and local law.
- Recognition depends on visible corruption, witnessed magic, rumours, prior encounters, and faction knowledge. Visible corruption remains a separate mechanic. Information shared through witnesses, rumours, faction networks, and story events spreads immediately within the affected settlement once known and gradually elsewhere. Unwitnessed actions may produce evidence, later discoveries, or suspicion. Knowing an offence occurred does not automatically identify its actor.
- Evaluate actions using each faction's own beliefs and interests. Ordinary penalties can recover through actions. Reserve permanent reputation consequences for major story decisions. Trust rewards and commercial benefits follow existing equipment acquisition rules.
- Co-op interactions use the initiating player's reputation. Serious offences affect the entire party while preserving individual relationships. Accidental spell damage and uncontrolled summons always retain caster or summoner responsibility. NPC knowledge depends on evidence and propagation independently of that actual responsibility.
- Save reputation and known incidents with the character or campaign across regional unloading. Preserve authored progression gates, geography, and all approved profession/entity combinations. [Full reputation rules](../religions_and_factions/FactionReputation.md)

## Open design and implementation status

Personal leader names and histories, exact emblems and colour values, local laws and pursuit triggers, alliances, cult histories, ritual details, reputation weights, recovery rates, evidence mechanics, propagation delays, party scope, commercial benefits, and quest thresholds remain open. The [package open decisions](../religions_and_factions/OpenDecisions.md) are authoritative for this list. Existing spell and summon damage already carries live caster attribution. Runtime reputation, recognition, settlements, and faction reactions are pending. See the [proposed architecture](ArchitectureProposals.md) and [development order](DevelopmentRoadmap.md).
