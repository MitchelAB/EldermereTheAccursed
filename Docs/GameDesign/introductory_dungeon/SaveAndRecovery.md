# G — Checkpoints, death and recovery

Status: approved design requirements (subject to explicit qualifications and open values).

- **Q139.** Multiple independent character slots; final maximum set during UI design.
- **Q140.** Independent saves retain character, profession, permanent entity and selected difficulty.
- **Q141.** Automatic milestone saves plus permitted manual saves.
- **Q142.** Manual saving allowed outside combat and scripted sequences.
- **Q143.** Separate manual records alongside latest autosave per character.
- **Q144.** Respawn at latest valid safe checkpoint.
- **Q145.** Safe checkpoint immediately before each introductory boss.
- **Q146.** Restore full health and mana following defeat at valid checkpoint.
- **Q147.** No permanent introductory resource or currency penalties.
- **Q148.** No additional XP or level penalties beyond rollback of unsaved progression.
- **Q149.** Persist starter after its acquisition milestone is saved.
- **Q150.** Restore saved mastery and skill points consistently with checkpoint.
- **Q151.** Restore checkpoint inventory, rolling back unsaved consumption and gains together.
- **Q152.** Rollback unsaved loot and restore source consistently; no duplicates.
- **Q153.** Restore ordinary enemy states consistently; reset unfinished encounters.
- **Q154.** Persist confirmed mandatory puzzles and progression routes.
- **Q155.** Safe retry/reset invalid incomplete puzzle without duplicated rewards or changing completed progression.
- **Q156.** Undefeated boss resets to full health; clear transient effects and restore arena.
- **Q157.** No automatic difficulty reduction; contextual hints only.
- **Q158.** Persist boss victory, reward entitlement and passive activation in a consistent transaction.
- **Q159.** Preserve unclaimed boss reward entitlement for collection after reload.
- **Q160.** Passive remains active permanently once saved boss victory confirmed.
- **Q161.** Allow quit in combat; resume latest safe checkpoint, not unfinished combat.
- **Q162.** Full single-player pause including combat.
- **Q163.** Death screen offers retry from checkpoint and return to main menu.
- **Q164.** Do not unnecessarily replay completed mandatory dialogue; replay relevant incomplete events.
- **Q165.** Restart unfinished cinematic from safe preceding state without duplicate progression events.
- **Q166.** Atomically persist escape, four slots, corruption and future co-op eligibility.
- **Q167.** Revisiting completed dungeon retains full post-dungeon capabilities; no tutorial restriction reset.
- **Q168.** Versioned campaign records with stable identifiers and explicit migration rules.
- **Q169.** Validated writes, recoverable backups and non-destructive error handling.
- **Q170.** Preserve incompatible/future saves; explain incompatibility and use supported migrations only.
- **Q171.** Validate spell access, checkpoints, puzzle states, boss flags and unlock consistency on load.
- **Q172.** Isolated development profiles and fixtures never modify normal saves.
- **Q173.** Define wider campaign difficulty-dependent death penalties separately.

## Save milestones and consistency
Autosave meaningful progression, including starter acquisition, confirmed mandatory puzzle/route completion, safe pre-boss checkpoint, boss victory transaction and confirmed surface escape. Earlier proposed character creation, village arrival, dungeon entry and other major milestone save points are candidates for safe implementation; exact coordinates and additional cadence remain open. Initial fall health reduction applies to first entry, while defeat recovery restores full resources. Manual saves only from safe permitted states. Restoring a checkpoint must restore associated enemy, loot, inventory, XP, skill-point and mastery states together; no farming via rollback, no duplication across reward claims, no permanent introductory penalties. Loading earlier manual records is a consistent snapshot restore, not a merge of rewards or later progression. Exact save UI, slot limits and supported legacy migrations remain open. Preserve originals/backups and report invalid states rather than silently grant missing powers. Test actual interrupted writes and incompatible versions in isolated directories.
