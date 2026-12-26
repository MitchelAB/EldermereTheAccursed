# Testing

See [DevelopmentLog.md](DevelopmentLog.md) for Phase 0 build results and [README.md](../README.md) for the build command.

In Phase 0, the Win64 Development Editor target compiled and linked. Unreal then loaded the module and exited successfully during a headless project-only package check.

## Phase 1 results

- Passed `WarlockStory.Standalone.Movement` in a separate single-player game process on `L_MovementGym`. The test sent keyboard and mouse events through the player controller, then verified forward movement, right strafe, sprint speed and recovery to walk speed, crouch and camera height, standing, jumping and landing, and mouse yaw and pitch.
- Passed `WarlockStory.Standalone.InteractionAndResources` on the same map. It sent E through the player controller and verified range and facing, a focused prompt, one use while held, health and mana changes, rejected over-budget spending, zero bounds, and refilling.
- The initial movement run used NullRHI. The follow-up passed both tests in a standalone offscreen D3D12 game with the resource HUD assigned. Manual HUD appearance and hardware input capture were outside the automated checks.

## Pending Phase 1 acceptance checks

- Playtest sprint and dodge feel, including under network latency. Check animated body presentation after production assets are available.
- Validate private campaign sessions, the tutorial gate, and 3–4 players when the corresponding systems are available.
- Record mode, client count, reproduction steps, and results. Benchmark frame rate once the environment represents actual gameplay.

## Listen-server smoke test

`Scripts/TestListenServer.ps1` starts one playable listen host and one separate client on loopback. The client automation checks that the host pawn is a simulated proxy and its health and mana are private. It walks to the existing stations and presses E through Enhanced Input. Drain replicates 75 health and 80 mana to the client's HUD data, and Refill returns the client to 100/100. The client cannot mutate those values directly. The runner uses offscreen rendering by default. Use `-Headless` for a NullRHI run without render-thread visibility checks.

## Dodge and input bindings

The standalone and listen-client dodge tests use the actual player controller and digital input. They cover the Q dodge from rest, the cooldown, conflict and invalid-key rejection, Q changing to F, loading the changed key from disk, old-key suppression, a directional dodge on F, and resetting to Q. The save readback uses a unique `WarlockStoryTest_` slot so tests never write the normal settings slot. The listen-client test observes authoritative movement using the same map and host as the station regression.

## Sprint and placeholder body

The standalone and listen-client tests send W, Shift and Ctrl through Enhanced Input and check local walk, sprint, crouch, resumed sprint and released speed. An independent host test checks the remote pawn on the server and verifies that its received sprint request drives the configured speed, that crouch overrides it and that release restores walking speed.

Rendered tests query Unreal's scene-proxy visibility for the current first-person view. Standalone checks that the owner's body is hidden. The listen host and client each check that their own body is hidden and the other participant's body is shown. The tests also check mesh presence, attachment to the character mesh, and collision and overlap flags.

## Phase 2 spell fixture

The standalone and listen-client tests use both mouse buttons and **1** and **2** against the placed dummy. They verify hand hits and cooldown rejection, then cast ability 1 while a hand cools and ability 2 while ability 1 cools. Both ability recasts are rejected during their cooldowns. The tests cover a right-hand recast during ability 2's cooldown, a paid ability 1 miss, and low-mana rejection on all four slots. The listen client reads replicated mana, cooldowns, and shared target health. A separate host observer checks active independent cooldowns, damage, and the remote caster's total mana spend.

## Phase 2 enemy and loadout

The isolated combat fixture starts with full mana and the original spells. It compares Fixture Pulse's nine resisted damage to Fixture Spark's twelve normal damage, checks a server-side equip rejection while Pulse is cooling, and uses keyboard input to open the loadout, select Pulse, swap it into the left hand, and close the panel. The test checks that casting while the panel is open does not spend mana. It then casts the newly equipped Pulse and verifies that the enemy pursues, attacks, and returns to its start after the player retreats. The one-client loopback host independently verifies the equipped spell, damage, attack, and return.

Run `Scripts/TestListenServer.ps1 -CombatFixture` for a fresh loopback combat run. Omit the switch to run the existing movement and spell regressions.

The standalone fixture and listen host check that gym cover blocks the direct line and that Recast finds a complete path around it. The existing pursuit, attack, and return sequence exercises live path following. With rendering enabled the standalone, host, and client also check that accepted casts create local, nonreplicated effects. This check covers effect lifetime during gameplay and delivery to the peer. Appearance is reviewed in play.

## Area targeting and entity access

Run `WarlockStory.BurstFixture.Standalone` on `L_MovementGym` or `Scripts/TestListenServer.ps1 -BurstFixture`. The fixture equips Burst without changing the original starting loadout, damages two exposed dummies, protects a covered dummy and one outside the radius, checks a rejected recast, and confirms a paid miss deals no additional damage. The listen host checks the client cast's authoritative damage and mana.

Run `WarlockStory.EntityRules.Standalone` on the gym. The test checks all school values against each approved entity, an unknown and repeated binding, primary-only restrictions, ultimate membership, and prevention of practice switching outside the arena.

## Arcane Testing Grounds

Use `WarlockStory.ArcaneFixture.Standalone` on `L_ArcaneTestingGrounds`, or `Scripts/TestListenServer.ps1 -ArcaneFixture`. The smoke check covers floor collision, four placed targets, a moving target, and the authority-side practice console. The standalone 1080p test records a three-second quiet-scene wall-clock frame sample after settling. This measurement does not represent a full combat or GPU benchmark.

Run `WarlockStory.GravityFixture.Standalone` on the arena or `Scripts/TestListenServer.ps1 -GravityFixture`. The standalone test checks the starting loadout, Withered King restriction, Crimson Sovereign access, lifting by looking up, throwing, mana, cooldown, and reset. The listen client grabs, raises, and throws the same prop. The host independently checks the authoritative hold and release.

Use rendering for Niagara verification. The Gravity checks observe the live grab, hold and throw systems and check that hold is gone after release. The spellcasting and Burst checks on `L_MovementGym` verify the corresponding four single-target school effects and the Blood area effect while retaining their mana, hit and cooldown assertions.

Run `WarlockStory.SummonFixture.Standalone` on the arena or `Scripts/TestListenServer.ps1 -SummonFixture`. The test selects the Withered King using the practice command, casts through an equipped slot, checks that Death's Servant boosts health and strike damage, and verifies the minion follows its caster and fights a live enemy. Both peers observe enemy retaliation and minion health change. Standalone checks friendly damage rejection, the one-minion limit, and cleanup after lethal enemy damage.

## Arena spellbook checks

- `WarlockStory.ArenaSpellbook.Standalone` equips and casts all 13 new Data Assets on `L_ArcaneTestingGrounds`. It checks incorrect-entity access, costs and cooldowns, damage, mana and health return, root, suppression, timed forms, and three-minion group placement.
- `.ScriptsTestListenServer.ps1 -SpellbookFixture -Port 17862` tests a remote client switching entity, equipping, and casting Sovereign Ascension. The host confirms its authoritative state and mana cost. The client confirms replicated form, timer, and cooldown.
- `.ScriptsTestListenServer.ps1 -SummonFixture -Port 17863` exercises the original single-summon path with the new model, including follow, damage, retaliation, and authority.

## Combat mana checks

- Run `WarlockStory.CombatMana.Standalone` on `L_ArcaneTestingGrounds` to check spending, the post-spend delay, recovery after applying damage, and expiry.
- Run `.ScriptsTestListenServer.ps1 -CombatManaFixture -Port 17864` to check remote casting and recovery. The authoritative enemy registers the player's damage on the host. The client receives the updated mana and attempts to spend or grant mana locally leave the value unchanged.

## Eldermere World Partition probe

`WarlockStory.RegionStreaming.Standalone` runs on `/Game/WarlockStory/Dev/Streaming/L_RegionStreamingProbe_WP`. It checks that a remote set of cells starts unloaded, preloads it using a temporary streaming source, validates ground collision before relocation, and verifies that the original cells unload and that the player source retains the destination.

The probe generates two small flat clusters 2.5 km apart using the existing Blender floor and ogive assets. It measures the time until destination availability and source unload, plus three seconds of quiet-frame timings and the process working set at completion. It does not exercise inter-map transition, HLOD generation, representative art, VRAM residency, or co-op behavior. See [Eldermere acceptance](WorldGeography.md) for those scenarios.

## Campaign setup and save validation

- Run the Win64 Development Editor build, then open L_CampaignSetup in standalone. The native setup menu belongs to its dedicated game mode. The existing practice maps use the original game mode.
- For automated verification, run WarlockStory.Campaign.Create and WarlockStory.Campaign.Load in separate game processes using the same fresh GUID passed through -WarlockCampaignTestRun. The tests require that isolation before writing files.
- The create test exercises the native menu controls, checks selection and name validation, verifies permanent binding and occupied-slot protection, and saves a story flag. The restart test loads the name, entity and flag, recovers a damaged primary from its backup, and verifies that a future schema is left in place.

## Campaign staging starter-kit verification

Run WarlockStory.Staging.Void, WarlockStory.Staging.Withered and WarlockStory.Staging.Crimson on L_CampaignSetup in separate standalone processes. Give each process a fresh GUID via -WarlockCampaignTestRun so it cannot write a normal save. Each test enters staging through campaign setup, verifies the starter catalogue and the exclusion of Fixture Lance, foreign spells and ultimates, re-equips a starter, and confirms actual damage and the utility cast. The cases cover Gravity grab and release, undead summon ownership and Necromancy vitality, and Blood healing. The Campaign.Load test additionally confirms the starter kit is restored from the saved entity after restart.

## Corruption foundation checks

- Run WarlockStory.Campaign.Create and WarlockStory.Campaign.Load in two fresh standalone Campaign Setup sessions sharing an isolated test GUID. The load case verifies the saved value, backup recovery, version-1 migration and future-version rejection.
- Run the three WarlockStory.Staging tests with separate isolated campaign GUIDs to check each bound kit, the staging exposure actor, bounded exposure and resistance, and the effect on actual spell damage.
- Run Scripts/TestListenServer.ps1 with -CorruptionFixture for a rendered local listen host and client. The client tries a direct write, then uses the permitted practice command to raise and lower its own value. The host verifies the remote update without changing its own corruption.

## Conduit inventory and equipment

- Run WarlockStory.Conduit.Create and WarlockStory.Conduit.Load in separate standalone Campaign Setup processes with one fresh -WarlockCampaignTestRun GUID. The cases check collecting fixtures, duplicates, the affinity lock, owned versus unowned items, actual rune casting, the cooldown replacement guard, item identity after restart, and version-2 migration.
- Run Scripts/TestListenServer.ps1 with -ConduitFixture for one listen host and one client. The host grants two separately owned items. The client checks host inventory privacy, equip/unequip authority, and addition and removal of the rune in the replicated spell catalogue and slot.
