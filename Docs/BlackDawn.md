# The Black Dawn and ancient mythology

The [approved v1.0 framework](../black_dawn_mythology/BlackDawnFramework.md) fixes the campaign-relative chronology and adds historical requirements. It preserves the prior entity, magic, religious, faction, background, village, and world specifications.

## Established history

- The Black Dawn began in Everlight, then the capital of Caelrath, exactly 15 years before the campaign. It unfolded over one catastrophic night. Caelrath was enjoying unprecedented prosperity and people had no obvious warning.
- The following sunrise briefly showed a black sun, giving the event its name. Normal sunlight returned after sunrise and illuminated the devastated kingdom. The campaign's present-day sky follows the existing world direction.
- The first Accursed appeared during the Black Dawn. People initially reacted with uncertainty. Religious persecution developed later. The origin of the protagonist's curse remains a separate story decision.
- Surviving kingdoms sent rescue, refugee assistance, and investigation efforts before imposing border restrictions. Before the event, knowledge of ancient entities survived in forgotten manuscripts, ruins, and forbidden teachings.

## Testimony and belief

- Survivor accounts recall darkness, magical disturbances, disappearances, and supernatural creatures. Official accounts of surviving kingdoms are limited to what survivors reported. Ruined archives, ancient artefacts, survivor accounts, and forgotten sanctuaries are sources the campaign can investigate.
- The Eternal Faith interprets the catastrophe as divine punishment. Preserve denomination perspectives and what individual characters can know. Treat reported experiences and religious teaching as distinct from the campaign's established history and eventual revelations. [Religions and factions](ReligionsAndFactions.md)

## Quest delivery and protected decisions

The mandatory main quest line must eventually provide a definitive explanation of the Black Dawn. Optional discoveries add detail. Finishing the mandatory explanation must remain possible without finding optional records. The opening cinematic may rehearse the night, black sunrise, and restored sunlight with clearly labelled placeholders. Exact shots and assets are open.

The cause, responsible individuals, involvement of the ancient entities, nature of the black sun, fate of the missing population, first Accursed emergence mechanism, protagonist's curse, warning signs, future catastrophe, antagonist, and final revelation sequence remain reserved for story design. Exact calendar date, archive content, dialogue, and cult names or histories remain open. No secret research programme has been approved. [Protected decisions](../black_dawn_mythology/OpenDecisions.md)

Classified lore records with stable IDs, source labels, and quest-gated revelations are an implementation proposal. The real-time standalone cinematic shows the established historical beats after new character and starter spell confirmation using a provisional, reusable Everlight set. The revelation itself remains reserved for the mandatory story. [Implementation guidance](../black_dawn_mythology/CodexIntegration.md)

## Opening review · 2026-12-27

The standalone opening remains three seven-second in-engine shots. The street tracks toward the lower arcade, the black sun appears during the second shot alone, and the last camera rises above the ruins in daylight. Towers, lighted windows and the arcade are provisional scenery. They establish no new geography, cause or survivor account.

To reproduce the silent review movie, run WarlockStory.Opening.Story in a fresh standalone 1920 × 1080 development process with -WarlockCinematicCapture and a fresh isolated test profile. Omit -WarlockPresentationShots for this capture. Check 504 consecutive Dawn0000 through Dawn0503 frames in Saved/CinemaFrames and a successful travel result before running Blender in background mode with Scripts/EncodeBlackDawn.py. This samples camera and caption time at 24 fps. Offline capture throughput is unrelated to game performance.


### Campaign narration

New characters hear the selected Hearth performance after character creation, before arrival in the starting village. Existing saves bypass the prologue. The three narration cues follow the existing camera cuts at 0, 7 and 14 seconds. The script and historical facts are unchanged.


### Rain court visual pass

The owner approved extending the Rain Arch look into the opening. Everlight uses the carved gateway at two depths, shallow rainwater, broken paving, iron lamps and cool volumetric haze. The original three camera paths, narration, captions, transitions and historical sequence remain intact. Water in Everlight is local to the street. The surrounding open water is confined to the separate non-canon Rain Arch preview.
