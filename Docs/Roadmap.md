# Roadmap

The approved [GDD v1.0](GameDesign.md) is the scope baseline. The [handover roadmap](DevelopmentRoadmap.md) supplies the milestone sequence. This table tracks local implementation and evidence.

| Phase | Scope | Status |
| --- | --- | --- |
| 0 | Toolchain, documentation, local Git, C++ project, first editor build | Build, headless project load, and Blender CLI verified. |
| 1 | Handover audit and first-person shell | Complete. Movement, interaction, health and mana, dodge, rebinding foundation, predicted sprint, and the remote-player placeholder passed standalone and one-host/one-client loopback verification. |
| 2 | Data-driven magic and combat | In progress. The four starting fixtures retain single-hit targeting. Equip Fixture Burst to test server-resolved impact area targeting. School, entity, and ultimate access checks are in the current equip and cast paths. All nine named ultimates and documented opening spell roles have arena prototypes. Combat mana recovery is implemented with provisional tuning. Production effects and campaign spell acquisition remain open. |
| 3 | Character creation, corruption, inventory and versioned saves | Standalone campaign setup uses the approved entity definitions, permanent binding, named characters, and three versioned local slots. Campaign staging now grants a data-defined starting kit for each entity. Backgrounds and village routing await the approved package. Corruption has an authority-side event foundation, owner HUD, practice effects and backward-compatible campaign save data. A conduit prototype covers owned pickups, one equipment slot, affinity-checked rune grants and backward-compatible saves. Story consequences, entity presentation, cosmetic customization, broader spell learning and persistent progression remain open. |
| 4 | Quest, dialogue, reputation, travel and UI foundations | Use the approved Valemere starting settlement routes and placeholder forest and dungeon content for the tutorial flow. Add data-driven region gates, map discovery, shrine and gateway foundations after character persistence. |
| 5 | Cooperative campaign integration | Planned. Private sessions, post-escape gate, voting, loot, trading, revival, pause, host exit, and scaling. Cross-region policy requires approval before committing to a party travel model. |
| 6 | Full first playable chapter and validation | The three approved entities and their distinct tutorial variants are required. Background details remain open. See [acceptance criteria](FirstPlayableChapter.md). |

The [Arcane Testing Grounds](ArcaneTestingGrounds.md) is a parallel development workstream. It has the modular Blender kit, textured stone and iron, practice controls, Niagara Gravity grab, hold, and throw, prototype spell effects for the six schools, and a Withered King undead companion fixture. Grow practice tools, spell presentation, and representative multiplayer profiling alongside core gameplay.

Atmospheric polish, profiling and world expansion follow working introductory gameplay. The old Forgotten Sanctuary concept remains a historical prototype proposal. The approved chapter uses a background-dependent settlement, forest and abandoned dungeon, with exact content open.


The [Eldermere workstream](WorldGeography.md) has owner-approved blockout envelopes pending representative streaming validation. The isolated 1080p streaming probe passed. Build early region and gateway fixtures, profile a representative blockout, then begin production terrain. Campaign work continues along the existing milestones.
