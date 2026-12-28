# Playable Demo v0.1 · Windows Development

The [approved contract](GameDesign/playable_demo_v0.1/DemoScope.md) authorises the Farmer of Briarhaven with the Unbound Void only. This is a prototype. Keep the other combinations, final village identity, production art and voice, multiplayer, Stage 7 and later campaign work outside this build.

## Build and regressions

Use a clean checkout and the [root build instructions](../README.md#build-from-a-fresh-checkout). Avoid reusing binaries or user settings from the old first-person project. The acceptance builds use the installed UE 5.9 template subset locally. Build both maps together with `./Scripts/Build.ps1 -Valemere -Package`. Run [the seven practice checks](../README.md#test-the-staged-game) from the same checkout. Generated logs and screenshots stay local. Review [limitations](../README.md#practice-scope-and-known-issues) separately from the story tests.

## Milestone evidence

M1 integrates the two practice environments and their historical test records. Launch them using the [practice commands](../README.md#launch). Neither practice launcher creates a campaign. Use the [acceptance criteria](GameDesign/playable_demo_v0.1/AcceptanceTests.md) for the separate story route.

### M1 · Merged range and Valemere

D01 passed on a fresh Windows checkout. All seven practice checks passed. No campaign changes were included in this baseline. The old checkout contains a stale first-person module manifest, so use a clean checkout for packaging.

### M2 · Opening and campaign isolation

Run **Scripts/Play Demo.cmd** from the built checkout. This starts L_ValemereStudy with -EldermereDemo at 75% TSR under Saved/DemoPlayer. Use Up/Down for a character record, type a name, Left/Right for difficulty, Tab to preview cloth and Enter to confirm the permanent Farmer and Unbound Void combination. F12 loads the selected autosave. Click ground to move, wheel to zoom, Space to dodge. Approach the byre and well markers and press E at each, then lead the traveller into the woods. Flee towards the marked clearing after the ambush. Esc pauses, with a return to characters option.

Use `./Scripts/DemoTest.ps1 -Name Opening` for the cumulative automated route. It uses a unique UserDir and the actual control, navigation, spell and level travel paths. Fixed-step tests disable rendering. All DemoJourney values in Config/DefaultGame.ini are provisional.

The same exterior represents two different places. The opening uses a transient Level Sequence clock, in-engine pose cues, a camera tint and temporary subtitles. The history is a symbolic view over the valley, without a final Everlight set. Template mannequins and cloth colours stand in for villagers and clothing. The fall uses loose stones and a sinking character pose. The ground mesh stays intact. No final performances, dialogue or settlement identity.

### M3 · Single-slot Void Bolt and crypt combat

At the landing press E to hear the first whisper and learn Void Bolt. Aim at the creature and use right mouse. Press Tab to rebind. The crypt uses the stone range layout with practice controls and targets disabled. Void Bolt is free, limited by cast speed only. Successful enemy hits grant mana. Natural regeneration provisionally shares a rolling one-second budget with hit and kill grants. Costs, pace and recovery remain configurable. Enter retries after defeat.

### M4 · Crypt seal and combat gallery

Search the raised western altar with E after the first encounter. Aim at the violet seal in the arch. Its physical gate stays shut until a Void Bolt impact. The two gallery guardians use different health and size tuning on the same temporary beast rig. The west landing is optional. No dedicated burial art, final sound mix or additional rooms yet.

### M5 · Corrupted Stag and saved Void Hunger

Press E at the east marker to seal the arch and face the Corrupted Stag. Avoid the golden sweep, charge lane, stomp and delayed rupture. Attack during recovery. On victory E claims the guaranteed conduit. The beast is a scaled temporary Tarn rig with its attack animation. It lacks final antlers, unique strike clips and bespoke sound. Arena geometry reuses the eastern court.

### M6 · Checkpoint recovery, inventory and surface escape

Use I for the pack, H/M for draughts, Q for the conduit. Before escape its rune is dormant. Climb back to the west landing after victory to reach the surface. The persisted Surface milestone is the single source for corruption activation, four standard slots and future cooperative eligibility. Equip the Unbound Void-compatible Soul Strike rune provisionally. Removing the conduit clears temporary assignments. No permanent second grant or ultimate. Level is derived from XP at provisional 100 XP intervals. The demo reaches level 3, below the configured second-spell threshold of 4. There is no acquisition UI yet.

F10 creates an independent safe manual record, F11 on character selection loads it and F12 resumes the latest autosave. Esc permits quitting during combat. Retry uses the latest safe autosave. ELD1 records use a verified pending write and immutable timestamped generations per character and stream. There is no pruning or old-version migration. Preserve all previous files. Use -Recovery on DemoTest to exercise failure fixtures in an isolated profile only.

### M7 · Valemere descent and first resident

The surface exit starts on the crypt steps. Walk downhill through the arch to the cluster of houses. Press E near the resident. This saves arrival and leaves the area walkable. The settlement reuses the Valemere study, with one placeholder resident, a line of dialogue and no permanent location name or new quest canon.
