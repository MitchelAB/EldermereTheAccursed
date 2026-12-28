# Local decisions

* The owner selected recommendation C. This is a selective migration on arpg/solo-prototype branched from af2a9b5. No merges into main and no changes to archive/first-person. Existing local edits on main belong to the owner.
* Earlier first-person camera, movement, hand assignments and inputs are superseded. Archive content was inspected for dependencies before reuse. Only original visual packages and authoring references were copied across. The prototype starts directly in a test map.
* Standalone development controls can replace the practice profile. An actual bound campaign character cannot enter this code path in this checkout because no campaign loading exists. Do not carry those controls into a future campaign.
* The initial loadout is pre-equipped to allow immediate testing, with duplicates prevented and cooldowns bound to the spell. One ultimate remains locked. Test keys and temporary tuning are described in TechnicalArchitecture.md. No character progression is inferred.
* Temporary presentation includes a stock mannequin motion source, procedural arm and skeleton movement, collision proxies and an unvoiced range. No new enemy design or campaign art approval is implied. Performance results apply only to the described scene and Windows Development target.

* The latest art package governs environmental work. Valemere is a compact original walkable study with an exterior threshold. Treat no placement, name or size here as a campaign decision. Keep the source image private. Owner visual review precedes broad production use.
* Keep the active playtest and its preferences intact. Stage both maps separately under Saved/ValemereBuild. The new launchers select the trail and Saved/ValePlay. No original profiles or campaign data are read.
* [Magic Resource Revision v1.0](MagicSystem.md) governs future costs and generation. Preserve the six practice spells until implementation is authorised. Sanguine Drain joins the Sovereign introduction by design. [Q37](OpenDecisions.md) remains open and no further introductory changes are assumed.
* Use static terrain for this study to verify path composition, weathering and camera behaviour cheaply. Retain editable assets and deterministic generation. This choice makes no commitment about region streaming, final shaders or landscape tooling.
