# Local decisions

* The owner selected recommendation C. This is a selective migration on arpg/solo-prototype branched from af2a9b5. No merges into main and no changes to archive/first-person. Existing local edits on main belong to the owner.
* Earlier first-person camera, movement, hand assignments and inputs are superseded. Archive content was inspected for dependencies before reuse. Only original visual packages and authoring references were copied across. The prototype starts directly in a test map.
* Standalone development controls can replace the practice profile. An actual bound campaign character cannot enter this code path in this checkout because no campaign loading exists. Do not carry those controls into a future campaign.
* The initial loadout is pre-equipped to allow immediate testing, with duplicates prevented and cooldowns bound to the spell. One ultimate remains locked. Test keys and temporary tuning are described in TechnicalArchitecture.md. No character progression is inferred.
* Temporary presentation includes a stock mannequin motion source, procedural arm and skeleton movement, collision proxies and an unvoiced range. No new enemy design or campaign art approval is implied. Performance results apply only to the described scene and Windows Development target.
