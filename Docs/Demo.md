# Playable Demo v0.1 · Windows Development

For the separate current release use the [v0.1.1 playtest guide and measurements](Stabilisation011.md). The following evidence and launcher describe the preserved M8 baseline.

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

### M8 · Windows demo delivery and scoped acceptance

The M8 build uses the [launcher and controls above](#m2--opening-and-campaign-isolation). Rendered review moved the robbery farther into the wood, kept NPCs beside their markers, made character selection clickable, covered the blue space outside the crypt and removed an overlapping boss notice. The user can also run `& './Scripts/Play Demo.cmd' light` from PowerShell for reduced load at 58% TSR. The normal launcher uses 75% TSR. No online dependencies.

Temporary assets include the symbolic Black Dawn sequence, mannequin clothing, handheld grain represented by text, pose-driven robbery, ring of falling rubble instead of a fractured landscape, range architecture, beast rig, rune and NPC dialogue. The follower steers toward the player and can cut corners. The resident uses a fixed interaction marker. The presentation and limited map reuse are suitable for a route review. A final art and onboarding pass is outstanding. No additional story revelations are implied.

All measures below use Windows 11, Ryzen 7 5700X, RTX 5060, 32 GB, D3D12, Development game, borderless-resolution offscreen test at 3440 × 1440. VSync, frame limit, dynamic resolution, motion blur, screenshot writes and audio disabled. Each run starts at creation. Game-frame intervals are sampled on the playable parts of the route, excluding scene locks, the first 1.5 seconds per world, loading and the interaction screen. Measurements include gameplay saves. Do not compare directly to the earlier narrow single-map benchmarks. A separate capture run at 75% produced 19 local 3440 × 1440 PNGs.

| TSR | FPS | Mean ms | P95 ms | P99 ms | Worst ms | Frames over 16.67 ms |
|---|---:|---:|---:|---:|---:|---:|
| 100% | 17.12 | 58.43 | 85.93 | 100.44 | 150.26 | 1073 of 1073 |
| 75% | 58.58 | 17.07 | 23.34 | 26.68 | 34.86 | 1802 of 3489 |
| 58% · light | 118.67 | 8.43 | 13.27 | 14.97 | 33.89 | 35 of 7050 |

Only the light run met the mean and P95 frame time target. One 3D engine utilisation sample at 18:06:37 during the 75% TSR run showed Eldermere at 43% and other processes at 54%. A separate native run GPU sample showed 98% device-wide usage. Load varied. These runs do not isolate quality settings or replace an idle-machine benchmark. The native run was particularly slow in the crypt. Repeat on a quiet machine and use GPU timing before assigning cost to a particular shader or effect. The scaled test uses lower shadows, reflection, GI, postprocess and anti-aliasing quality at 1, texture and effects quality at 2. The first two runs used shadow, effects and texture quality 3.

## Scoped acceptance · 28 December 2026

The game tests operate through the character controller, navigation, real-time sequences, combat and save paths. The driver uses known world destinations and directly submits cast targets. It does not emulate all mouse input. The practice walk separately checks projected screen picking. The negative recovery scenario is separate from the normal new-character run.

| Test | Observed result |
|---|---|
| D01 · Pass | Two-parent merge, unchanged designs, unchanged archive and prototype assets. Fresh Windows build and both maps. |
| D02 · Pass for demo | New Farmer, cloth preview, identity, difficulty, Unbound Void, history, grain, well, forest ambush, flight and fall. The woodland uses an isolated marker. Symbolic cinematics and placeholder performers. |
| D03 · Pass for route | 70 HP and 100 MP on first entry. Dodge before the grant. No attacks or practice switch. One learned spell. Checked unavailable slots, ultimate and off-affinity/equipment access. |
| D04 · Pass for tested cases | Miss, wall rejection, impact, depleted pool and shared budget, zero cost and no recharge. Cast animation has a separate cadence. Natural gains use the same ledger. Numeric tuning remains provisional. |
| D05 · Pass for route | First creature, optional altar on stairs, unsuccessful seal shot, retry, door opening, gallery and victory checkpoint. Limited enemy and hazard variety. |
| D06 · Pass for standard difficulty | One continuous fight. Named bar, sweep, charge, stomp, telegraphed rupture, recovery, sealed arch, death and retry. Other difficulties and manual pause during the boss need playtesting. |
| D07 · Pass | Reloaded victory before claiming without a living boss. One payout despite repeated interaction. Health preserved. Void Hunger and entitlement are derived from the committed victory milestone. No later demo enemy is required to exercise the passive. |
| D08 · Pass for tested cases | Health consumable rollback, independent cache and gold, equip and revoke temporary Soul Strike after escape. Combat slot change blocked. Mana draught input was not separately tested. |
| D09 · Partial | Manual snapshot remained independent. Tested automatic recovery from interrupted sequence, interrupted fight, death, pending file, corrupt newest and unsupported version. No power-loss simulation at OS level, full manual-record reload playthrough or simultaneous multi-character UI test. |
| D10 · Pass for route | Playable walk out, independent Surface commit, four slots, equipment-only access, no automatic second learned spell. Escape enables future eligibility only. No network features. The later acquisition screen is deferred. |
| D11 · Pass | Eight exterior landmarks from crypt threshold to houses, E interaction, settlement save. Final identity unresolved. |
| D12 · Partial | Fixed-step checks assert the hint toggle, reduced-flash setting and binding swap. Viewed rendered screenshots. No final accessibility sign-off or exhaustive input test. |

### Reproduce after the full build

```powershell
./Scripts/DemoTest.ps1 -Name M8
./Scripts/DemoTest.ps1 -Name M8Recovery -Recovery
# Run the seven README practice checks using M8 instead of Review in the log labels.
./Scripts/DemoTest.ps1 -Name M8Capture -Capture -Scale 75
./Scripts/DemoTest.ps1 -Name M8Native -Measure -Scale 100
./Scripts/DemoTest.ps1 -Name M8TSR -Measure -Scale 75
./Scripts/DemoTest.ps1 -Name M8Light -Measure -Light -Scale 58
```

Check Saved/Logs and the isolated Route-* directory printed by the command. Each fresh run creates a disposable test character, independent of the Play Demo launcher. Use J to hide tips and K to reduce flashes. These toggles are session settings. The K option suppresses Niagara bursts and projectile lights. It does not remove every bright material. The playtest build uses 75% TSR by default.
