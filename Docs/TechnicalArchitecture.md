# Technical architecture

## Project foundation

The installed UE 5.9 distribution supplies UnrealBuildTool and the engine binaries. The project has one runtime C++ module with game and editor targets. Enhanced Input is enabled for Phase 1. Keep module dependencies limited to systems the code uses.

Phase 1 starts with `AWarlockStoryGameMode` spawning `AWarlockStoryCharacter` on the movement gym map. The character uses a capsule-mounted camera and Unreal Character Movement. A native Enhanced Input mapping is registered for the local player on possession. Movement speeds and look sensitivity can be tuned on Blueprint subclasses.

**Sprint.** The owning player holds Shift to request sprint. `UWarlockStoryMovementComponent` applies the speed locally, carries the request in saved movement custom flag 0, and refuses to combine moves across press or release. The server decodes the same flag and applies its own speed rules. Correction replay restores the flag for each saved move and preserves the live input for the next move. Crouch speed takes precedence.

**Remote body.** Six movable, collision-free engine spheres form a non-canon placeholder attached to the character mesh for network smoothing. Unreal's owner visibility flag hides it in the owning first-person view. This prototype has no locomotion animation or first-person arms.

**Interaction and resources.** A short camera-centered visibility trace targets the first visible actor implementing `IWarlockStoryInteractable`. The owning pawn sends its expected target when E is pressed. Standalone and the listen server re-resolve the target against the authority's view, range and visibility, then dispatch only on a matching actor. The authority owns health, mana and damage. Current values replicate only to the owning client, whose local HUD reads the values and displays the focused prompt. Static fixtures are placed in the test map and have no shared mutable state.

**Dodge.** Q defaults to the held movement direction or forward from rest. The owning client requests a planar direction. The authority checks that the pawn is grounded and standing and that the cooldown has elapsed, then starts a timed Character Movement root-motion source. Prototype duration, speed, and cooldown are exposed as character defaults. Network movement is authoritative and separate from future animation, effects, or damage avoidance rules.

**Rebinding.** The native mapping context registers uniquely named digital mappings with Enhanced Input user settings. `UWarlockStoryInputBindings` exposes read, rebind, reset, and save to Blueprints using the owning local player's active profile. Duplicate keys across actions are rejected. Saves are local preferences, separate from campaign saves. The interaction prompt displays the active key. Mouse-look axes and the settings screen are outside this increment.

**Spellcasting.** The runtime component loads separately editable definitions for the left hand, right hand, and two keybound abilities. The definitions supply presentation, cost, cooldown, damage, and trace range. A local input request carries the slot and aim direction. The authority resolves the equipped definition, checks the selected slot's cooldown, and pays from the shared mana pool before tracing from the authoritative camera position. Misses consume mana and start cooldown. Slot timestamps and mana replicate to the owner, while dummy health replicates to all relevant viewers. These fixtures cannot damage player characters. An unreliable cosmetic event carries the cast origin, resolved endpoint, definition tint, and hit flag. Rendering peers create a local flash, trail, and optional impact pulse using a shared additive material. The original primary Blueprint calls and binding ID still address the left hand. The target dummy can be reset through the existing interaction path.

**Enemy fixture.** A native test character acquires players by line of sight on the server and uses Recast path following to pursue them or return to its placed start. It remembers the last visible position for a configurable interval and requires sight to attack. The gym has navigation bounds and a solid cover obstacle. The enemy definition controls tuning and resistance fractions keyed by Unreal damage type. The Phase 2 fixture gives Fixture Pulse a dedicated damage type and applies 50% resistance. Other fixture spells use full damage. Enemy health, behavior state, and character movement replicate.

**Impact area targeting.** Spell assets choose between single hit and impact area. An accepted cast traces on the authority from the camera. A blocking impact applies full damage to exposed targets within the configured radius, including targets the aim trace misses. Visibility occlusion protects targets behind cover and the current fixtures exclude player characters. A cast into empty space spends mana and starts cooldown with no area damage. The cosmetic multicast carries the resolved endpoint and radius.

**Physics targeting.** Fixture Gravity is limited to the arena and checks Gravity affinity. The server traces, claims one simulated prop, disables gravity during the hold, and drives it toward a collision-checked point in front of the player. The owner sends aim updates at up to 20 Hz while holding. The second cast releases the claim, restores gravity, and applies throw velocity. Props replicate their motion. Reset, loss of eligibility, and actor teardown release the stone.

**Niagara presentation.** Gravity's stone replicates a held-visual flag so relevant rendering peers can attach or remove the hold emitter. Grab and throw use brief unreliable cosmetic events. The existing spell visual event carries a separate, data-defined presentation school for the five other fixture impacts. The server retains authority over targeting, movement and damage. All effects are local Niagara instances using project-authored sprite masks and engine emitter templates.

**Undead summon fixture.** A Withered King practice spell requests one temporary minion per caster. The server places it on clear navigable ground, checks mana and cooldown, and attributes damage to the caster through Unreal damage events. The minion follows its owner and attacks living test enemies within its owner leash and line of sight. Pawn movement and owner replicate. The owner cannot bring the summon into the campaign. A practice entity change, loss of the caster, lifetime expiry, or arena reset removes it.

**Summon combat and passive.** The minion reads Death's Servant from the caster's active entity on spawn and applies the data asset's provisional undead health and damage multipliers. Test enemies can switch from their current target to a visible minion that struck them while it is within their leash. The minion accepts enemy damage on the server and replicates its current and maximum health. Lethal damage destroys the summon and frees its slot.

**Entity access.** The authoritative Player State owns the permanent entity reference and checks school, primary affinity, exclusive entity, and ultimate membership. Existing equip and cast paths share the eligibility check. Save records should store the stable entity ID. Future learning and equipment-granted spells must use the same gate. Definitions reference passive, corruption, and tutorial content by ID so those systems can remain modular. See [entity design and status](AncientEntities.md).

**Development arena.** `L_ArcaneTestingGrounds` reuses the native Game Mode, character, and spell component. Practice commands are gated by local authority and map, with no shipping or test-build access. The temporary practice entity is replicated to the owner and never copied into the persistent binding. Dummy patrol originates on the authority and replicates movement. Physics props have separate authority reset handling.

**Loadout.** The keyboard panel is local presentation. Only the authority changes the player's four equipped assets, and equipped slots replicate to the owner. The server validates the requested slot and catalog index. Moving an already equipped spell swaps it with the selected spell, and both slots must be off cooldown. Equipping leaves mana unchanged. Loadouts are runtime state for this increment.

## Gameplay and networking

Use a C++ character with Unreal's built-in Character Movement replication and locally controlled first-person camera and arms. Represent remote players with a replicated character and a full-body mesh. Place mode rules in GameMode on the authority side, shared match state in GameState, and player data in PlayerState or character components according to lifetime.

Route casting, interaction, damage, and resource changes through server validation. Replicate durable state and send transient presentation events only when needed. Use the same authoritative gameplay path for standalone. Expose default values and presentation hooks to Blueprint. Evaluate Gameplay Ability System in the spell milestone when concrete prediction, cooldown, or effects needs are known.

The map's direct loopback listen session is a development fixture. Campaign identity, versioned saves, private session discovery, compatibility checks, and the post-tutorial co-op gate are future systems. Keep local preferences separate from campaign and runtime pawn state. See [architecture proposals](ArchitectureProposals.md) for options across the remaining domains.

## Rendering and assets

The initial config selects DX12 with SM6, software Lumen, mesh distance fields, and TSR, with hardware ray tracing disabled. Use Nanite selectively. Test scalable lighting, fog, shadows, and effects after representative content is available. Target approximately 60 FPS at 1080p on the owner's Ryzen 7 5700X, RTX 5060, and 32 GB system. Profile before drawing performance conclusions.

**Arena spellbook.** The 13 practice Data Assets declare entity, school, ultimate ID, targeting, effect, and presentation. The server rechecks eligibility during equip and cast, spends resources, and resolves damage, area line of sight, debuffs, temporary empowerment, and summon placement. Niagara impacts are cosmetic multicast events. The sustained form and its expiry use replicated state. Void Hunger and Forbidden Vitality use damage results from the authoritative path, and the existing Death's Servant passive applies to undead summons. Campaign spell acquisition and permanent progression are separate milestones.

**Combat mana.** The existing owner-replicated resource component runs recovery on server authority. Actual damage credited to a player against a live enemy, or controller-attributed hostile damage taken by a player, refreshes a provisional eight-second combat window. Minion strikes already credit their summoner. Recovery restores five mana per second within the window and respects a two-second delay after each successful positive spend. The component timer stops at zero health or combat expiry. The arena reset clears the timer. Rate, window and delay are editable defaults.

**Eldermere regions and travel (proposal).** Evaluate one World Partition world per region, with streaming sources near players and temporary preloading at same-world destinations. Keep stable region and destination IDs independent from coordinates and package paths. Validate unlocks, bound entity, campaign state, and arrival readiness on authority. Replicate travel presentation separately so an ordinary character never gains access from cosmetic state. The three entity animations resolve from the bound entity ID. Retain shrine fast travel. A listen-server map handoff via Unreal's seamless server travel moves every connected player, so it is a candidate only if the owner approves shared region transitions. Also benchmark hosting independently active regions with a single spatially streamed world and region state isolation if independent cross-region exploration is required. No cross-region restriction is adopted. See [Eldermere integration](WorldGeography.md), [World Partition](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine), and [multiplayer travel](https://dev.epicgames.com/documentation/unreal-engine/travelling-in-multiplayer-in-unreal-engine?application_version=5.9).

**Campaign setup and saves.** The separate Campaign Setup game mode uses the existing Player State authority binding. The native menu is local, and the setup game mode rejects network clients before the introductory chapter. The versioned local store validates the campaign ID, name, entity and story flags before load. It stages replacements and retains the prior readable record, with independent test save directories. There is no profession field or routing table in this increment. See [Campaign Setup](CampaignSetup.md).

**Staging spell grants.** The authority initializes the staging spellbook from the permanently bound entity's explicit rehearsal kit when creating or loading a campaign. Entering staging also ensures the kit is initialized. The setup menu's slot selector uses the same validated equip path as the HUD. It shows and assigns only spells the active character can use. Save records store permanent entity and conduit equipment. Spell arrangements are session-local. Arena and gym fixture catalogues retain their own scope.

**Corruption foundation.** Player State owns a bounded corruption value, applies named events from the active entity profile on authority, and replicates the value only to the owner. Standalone staging and arena fixtures use two provisional events, with the practice RPC limited to the calling controller and vetted maps. Eligible spell damage receives a small data-driven multiplier. There is no automatic event emission from casting. Campaign version 2 stores corruption and reads version 1 with zero corruption. Arena practice does not write a campaign save.

**Conduit inventory.** Player State owns individual conduit GUIDs, stable definition IDs, and the equipped instance. Inventory and equipment are owner-replicated. Each authored conduit has a fixed rune grant; the authority checks ownership and the existing entity affinity and cooldown rules. The granted spell is available and castable only while equipped. Unequipping removes the grant and its slots. Spell equip requests identify the selected spell asset and the server checks its own catalogue. Version-3 campaign records store ownership and equipped instance, validating duplicates and unknown equipment references. Version-1 and version-2 records load without owned conduits.

**Tutorial checkpoint practice.** The standalone campaign controller accepts staging-only checkpoints in entry, lesson, and exit order. The lesson checks the immutable entity tutorial ID and receives successful gameplay events from Gravity release, summoning near the remains, or actual Blood Siphon recovery against the marked target. The exit writes existing campaign story flags without changing the save schema, and remains retryable if saving fails. These practice IDs are independent from the eventual chapter escape and co-op unlock.

**Practice beast encounter.** A separate staging marker uses the saved trial checkpoint as a prerequisite. It spawns one authority-controlled enemy using a dedicated definition that supplies combat tuning and a cosmetic mesh. The optional definition reference is sent with the enemy's initial replicated state, while the capsule, AI, damage, resistance handling, and ordinary fixture defaults stay in the shared enemy class. The player claims the victory at the marker after the enemy reaches Defeated. A failed save leaves the victory claim retryable. The practice flag uses the existing story-gate format.

**Practice escape route.** An authority-side staging actor composes three configurable overlap volumes. A living campaign pawn must cross the entrance, interior, and exit in order after saving the beast victory. Route progress is transient until the exit saves `Practice.Dungeon.Escaped` through the existing campaign store. The decorative portal uses separate authored collision walls. Campaign admission is a later milestone with a separate story gate.

**Reputation integration status.** Direct spell damage passes the caster controller and damage causer. The damage path for undead attacks passes the summoner's controller and the minion as causer. Player State already owns permanent entity binding and independent corruption. The campaign store persists identity, story gates, corruption, and conduit state. These are reuse points. There are no persistent incident or reputation records, NPC witness or recognition service, settlement propagation, or production party consequence handling in the current implementation. Keep those contracts in the [architecture proposals](ArchitectureProposals.md) until implemented and verified.

**Local co-op admission fixture.** A separate Game Mode checks remote admission during both PreLogin and Login. An authored asset supplies synthetic server-owned escape, chapter, and entity records. Client URL options only select a fixture ID. Local play is available to pre-escape profiles. Accepted players use the existing authority-side entity binding and owner-only story gate replication. Campaign Setup still rejects remote peers. This map uses no campaign save data or services. [Fixture details](CoopAdmissionFixture.md)

**Single-player opening.** The standalone opening uses a real-time set and camera with three timed movements and lighting changes. The local presentation controls the captions, automatic handoff and skip. Campaign Setup continues to manage the save slots and entity binding. The panels read portrait assets from the entity definitions and render a separate local preview of the player's current third-person proxy. Preview actors are discarded when the menu closes.

**Dungeon blockout.** The development level copies the authored staging fixtures while retaining their shared code and existing practice flags. Blocking doors use the existing interaction interface and consult authority-owned story gates before disabling collision. The provisional surface gate uses the already persisted escape flag and opens onto the exterior landing. The isolation launcher selects the existing GUID-scoped campaign test store. [Map and verification](DungeonBlockout.md)

**Phase 2 Stage 6.** The [magic integration audit](MagicSystem.md) maps current fixture code and tests to the approved spell definitions, including authoritative access and casting, individual persistence and separate conventional cooldown-only casting. The approved deterministic six-recipe list defines allowed fusion pairs. A future authority-owned effect lifetime will enforce atomic consumption, no recursion and shared attribution. Recipe priority in simultaneous eligible overlaps and other unresolved policies remain open in the [design package](../magic_system/OpenDecisions.md).

**Chapter rehearsal handoff.** The opt-in development action verifies standalone authority, the source map and an isolated campaign profile before saving the active slot and opening the dungeon. The destination accepts the slot option only in the blockout with the same opt-in profile configuration. It loads through the existing versioned store and grants the existing starter and equipment spells. Missing or invalid resume options fall back to the ordinary setup menu. The rehearsal introduces no new save format or campaign route.

**Dungeon entity mechanisms.** The lesson door optionally resolves the active entity's tutorial challenge. It checks the existing authoritative lesson flag before verifying the released stone displacement, the presence of an owned living minion, or the completed Blood Siphon proof. The lesson mechanism removes its barrier and enables a separate walkable span collision. The Crimson route selects the blood presentation. Escape doors and Campaign Setup retain their ordinary checkpoint implementation.

**First-dungeon retry.** The resources component announces a transition to zero health. The standalone dungeon controller listens only for its possessed character, freezes input and movement during the retry, and opens the same dungeon with the selected save slot. World and pawn reconstruction reset enemies, effects and resources. The saved campaign data restores through the existing versioned store, with spawn placement determined by the dungeon's entrance Player Start. No placement is derived from the saved lesson or victory.

## 2026-12-27 · Introductory campaign correction

Campaign definitions reference catalogue IDs and are generated by Scripts/CreateIntroCampaignSpells.py. The six IDs are checked against the catalogue’s introductory entity lists during authoring. The primary input represents both hands. The server rejects secondary and ability slots in staging and the dungeon. The arena retains its dedicated fixtures. A save may carry SelectedSpellId. After binding, resolve it only among granted spells and recheck eligibility through the existing equip path. Older saves and unavailable IDs retain a valid default. This is separate from future spellbook discovery.

Raise uses a cancellable authority timer in the solo introduction. Tutorial credit for Pull depends on movement, and the mechanism still checks physical clearance. The dungeon look script keeps hidden collision proxies and separate cosmetic actors. Run CreateDungeonBlockout.py before CreateBlackDawnOpening.py because both use the imported doorway study.

## Single-player demo · 2026-12-27

The opening controller pauses narrative time on the live title shot. The menu creates two transient brazier actors with movable shadowless lights and projects the coal beds to viewport coordinates. UMG uses a looping 8 by 8 flame atlas, five shifting haze layers and 64 fading sparks. Title actors are destroyed on story entry. The audio loop softens during the film and ends on map travel. Begin story opens setup. The development arena has separate travel. The two CMD campaign launchers allocate a new GUID per run. LaunchChapter.ps1 uses the persistent chapter profile.

Spell visual actors resolve a cosmetic school palette while the existing authority path handles casting and damage. The short-lived stroke components have no gameplay collision. The charge preview follows the caster and is removed on cancellation. Moving projectile effects follow their projectile. Low effect quality skips dynamic spill lights. The new static servant mesh only replaces the dungeon rendering. Existing collision, pursuit and attack logic and arena fixtures are independent.

## Eldermere audio options and title · 2026-12-27

WarlockStoryAudioOptions reads and writes local user settings in the Eldermere.Audio section of GameUserSettings.ini. Music and ambience share the existing stereo mix. Master multiplies each category. The starting mix uses 30% master, 35% music and 50% effects, with the prior title trim of 0.8. Keep the looping theme virtualized at zero gain. Future gameplay cues must route through the same gain functions. Introductory spells play one local cue per cast via the visual actor. Solo play pauses under the options overlay. Network play remains live.

## School effects

Scripts/BuildSchoolEffects.py uses AuthorVoidStudy.BOLT and its material graph generator alongside AccursedVigil.py and ConventionalVigil.py. It writes school-named Niagara systems and materials to the existing cooked Dev/Effects/Niagara directory. Only the light tag is added to L_VisualBenchmark. WarlockStoryNiagaraFx resolves the school enum to NS_Vigil<School> and optional Impact assets. PreloadSpellPresentation retains introductory systems alongside the existing impact cache.

School layers are components of a local WarlockStorySpellVisual. They expire with the cosmetic actor. Projectiles supply the actual position for standalone wakes. The existing local charge check handles cancellation. Campaign contacts replace the old generic burst when a matching profile exists. Existing practice effects remain available. No additional RPCs, authority checks, spell grants or save fields are introduced. The benchmark sample selector requires a standalone development world and the explicit review flag. It does not create a spellcaster or issue combat actions.

## Highland streamed terrain test

The development-only StreamedPass automation temporarily substitutes four dynamically streamed level instances for the HighlandWalk collision surface. It exercises the existing sprint request and pawn movement, verifies the terrain actor ahead by tag and checks release at opposite ends. The persistent map remains the control. No streaming manager is installed in campaign gameplay. See [Highland Walk](HighlandWalk.md) for limitations and [Testing](Testing.md) for commands.

## Outdoor visual boundaries

HighlandMagicComponent is bound only on L_HighlandWalk_WP, L_TarnWalk_WP and L_TarnCliffs_WP in non-shipping standalone with -HighlandMagic. A local preview uses one locally owned servant assembly and forward ground probes. Summoning again replaces that visual. G dismisses it. HighlandServant implements a 0.65 s provisional emergence and short-range follow with no gameplay state. Campaign servants continue to use WarlockStorySummonCasting and WarlockStoryUndeadMinion.

The original longitudinal profiles remain available for benchmark comparison. FlightSystem supplies centred axial Void, Blood, Shadow and Soul systems and a ground seal for Necromancy. A valid standalone projectile flight layer hides the opaque body mesh while the actor continues to simulate its normal trajectory. Intro targeting, damage and replication are unchanged.

UHighlandWalkerBody owns eight rigid mesh parts. The viewer computes follow motion, alternate foot placements, terrain probes and knee angles. The standalone dungeon reuses the pose calculation but follows the existing minion capsule and facing after physics. Navigation, health, attacks, ownership and replication remain with the existing pawn. The original static mesh is a fallback when new meshes are unavailable. The arena, blood constructs and network presentation stay separate.


## Tarn Adventure study

L_TarnTrail_WP requires standalone, a non-shipping build and both -HighlandMagic and -TarnAdventure. UHighlandMagicComponent owns the run, HUD objective, local book unlock and servant commands. TarnEnemies spawns three tagged test characters with transient copies of the beast definition. Only tagged trail enemies use direct steering in place of navigation. UTarnCastState stores local cooldowns and moving shots. No regional, reputation, campaign or co-op state is written. This study is unsuitable for multiplayer without moving all encounter decisions to the server.


## Tarn Adventure revision, 2026-12-27

Tarn Adventure selects an alternate set of walker meshes by map name with the original articulated and static fallbacks. The same nine pivots drive follow and strike. The local UTarnHandRig responds to inspect and successful casts. Area controls use the isolated TarnCasting ledger and shared HighlandSpellStudies wave presentation.


## Tarn beast movement study

On the standalone trail, UTarnBeastMotion loads the dedicated 21-bone mesh and four fixed-root clips. The existing character capsule still determines collision. Travel speed drives run playback and death keeps the final frame. The authoritative enemy commits to a target and facing when a swing starts. At the provisional 0.40 s contact frame, it checks life, visibility, reach and facing again and consumes the attempt even on a miss. Recovery ends at 0.83 s. No damage is awarded by animation. Other maps retain the original path.


## Corruption on first-person hands

UTarnHandRig shares a dynamic instance across glove leather sections. It reads the bound entity and normalized player-state corruption every frame, with a separate casting envelope. The unbound development trail alone supports visual overrides. It never sets campaign corruption or access. Profile colours, spread and luminosity are provisional. The current rig is local and standalone only.


## Trail combat feedback

The trail view stores short local hit timestamps and the damage source after actual damage. HUD direction is relative to current view. TarnCasting payment failures report cooldown or insufficient mana and acceptance clears the hint. No feedback authorizes damage or changes the cost.

## Opening rehearsal handoff

The local launcher adds -WarlockAwakening to the existing standalone chapter rehearsal. The controller saves before travel, restores the same isolated slot on L_Awakening and passes it to L_DungeonBlockout. A rehearsal-only story gate records dungeon arrival. Existing tutorial starters bypass the scene. The map gates input after movement and Interact. The scripted manifestation is a cosmetic response to the bound entity and grants no spells, reputation or campaign knowledge. Village routing remains separate.

## Tarn ambience and firs

The local outdoor demo component registers two pawn-owned audio layers on the Tarn maps. A quarter-second update samples the existing effects gain and the approximate basin ellipse from TarnProfile.py, using centimetres in Unreal. This approximation does not trace individual shoreline features. The original Highland pass and campaign are outside the demo mix. The trail fir uses a local 21 cm radius capsule along its lower trunk, scaled per tree. The simple shape also handles complex queries, keeping the needle cards out of targeting collision. The source map generator applies the same settings before partition conversion.

## Tarn bank variant

Scripts/TarnShore.py derives a metre grid from the original basin, limiting the road-facing descent and lateral grade by adding fill. It eases out around the landing, outer cliffs and island. SM_TarnBanks replaces the ground mesh on the Cliffs and Trail studies only. SM_TarnShingle has no collision. Four short-radius lights and existing braziers mark the staircase. A local standalone safeguard on these two partitioned maps remembers walkable ground and restores it when the pawn's feet fall more than half a metre below the lake within the water plane. No campaign save, health or spell changes are involved.

## Profession and village handoff

DefaultGame.ini holds seven profession rows. Profession, settlement, dungeon and boss keys are separate from the character's existing permanent bond. An Intro.Profession.* story gate records the former profession in existing campaign records. No background is inferred for older saves. Intro.HelpAccepted resumes an escort and Intro.Manifested resumes the escape. RehearsalAwakened marks dungeon arrival. The private co-op eligibility gate requires a village character, manifestation and arrival plus the existing ordered trial, victory and passage conditions. The old co-op fixture remains isolated from these saves.

The level owns tagged actors, four waypoints, ambush and fall volumes, and a matching LS_Robbery sequence. The sequence drives the two actors and cinematic camera. The controller synchronizes the involuntary effect to playback time. Input, spell grants and authoritative casting are suppressed on village maps. The menu previews a starter choice before travel and the dungeon uses the saved choice in a single two-handed slot.


## Village character performance

FVillagePerformance binds twelve transient, noncolliding visual components on each existing performer. Keep the original proxy if the part set cannot load. VillageIntro still owns travel and encounter timing. Local distance drives a stance and swing cycle with two-segment knee placement. The Sequencer clock drives the guard, attack and fall poses. The procedurally posed parts are actor-owned and referenced weakly by the controller. They have no replication, input or save responsibilities. This is a rigid-part animation prototype without facial animation, terrain foot tracing or cloth simulation.


## Stag performance

UStagMotion is a transient poseable mesh on the rehearsal stag. It retains the static study as a fallback, caches component-space bind transforms and drives paired diagonal strides from displacement. Upper and lower legs use a two-segment knee solution. Spine, neck and skull use stride, breathing and attack timing. The collapse pose ticks independently after the enemy stops. The rig never supplies collision or damage. Existing authority and encounter timing remain unchanged. The flat rehearsal floor is assumed. No animation clips, multiplayer pose replication or terrain-adaptive contacts are claimed.


## Shared creature animation and encounter feedback

UChapterCreatureMotion supersedes the private transient UStagMotion component. It supports the three named rehearsal meshes, reads reference joints in component space and drives collision-free skeletal presentation. Ram and stag use diagonal leg pairs. The spider alternates four supporting legs and four swinging legs, using the imported knee bend planes. Ankle displacement leaves the last leg segment upright in stance. Turns, slopes and uneven ground still need separate tests. Stag, ram and spider are preloaded asynchronously in the development dungeon to reduce first-use shader delay. Attack timing, authority, damage and the existing capsule remain separate.

Campaign.EncounterOpponent is weak and never serialized. The dungeon objective presents health and suppression when the village encounter is active and prompts the player to return to the altar after defeat. The world-space sign is suppressed on successful rig installation. The guide and attacker use a thirteenth visual part for paired lids. Their clocks are staggered. The guide occasionally glances back while moving. These procedural changes carry no saved state.


### Chapter creature and cast alignment

A fixed local X offset puts the forward body over the existing encounter capsule. Current study offsets are -64 cm stag, -42 cm ram and -20 cm spider. The stag and ram retain X through collapse. The authoritative melee encounter turns toward its victim at strike start. Attack timing, damage, visibility, target selection and collision remain in the existing enemy code. There is no additional network message or camera-dependent model translation.

Before the timed sequence the stationary guide tracks the local player's viewpoint, fading behind the shoulder, on the walk and beyond 390 cm. The head and lids share this rotation. The preview meshes remain transient. The dungeon display retains its transform and no-collision setting and has no pickup responsibility.


### Ground response

ChapterCreatureMotion samples world-static support beneath each foot control, accounting for component placement and the existing zero-height rest soles. Flat support offsets are interpolated into the target before the two-link leg solve. Probes cover 18 cm either side, allow up to 12 cm drop or 14 cm rise, reject steep sides and initial penetrations and fade out on collapse. Sampling is limited to 30 Hz while travelling and 12 Hz while stationary. The cosmetic solve does not change navigation, actor collision or server damage.


### Chapter launch profiles and creation

In development builds with automation support, -WarlockChapterRehearsal without a test-run argument uses Saved/ChapterRehearsal for manual play. Normal campaign slots under Saved/Campaigns remain separate. Valid -WarlockCampaignTestRun GUIDs retain their own Saved/Automation/CampaignProfiles directory, and automated chapter runs still require an explicit GUID. Manual and automated chapter profiles both permit the existing standalone travel gate. No change to permanent binding or normal campaign progression.

Selecting a portrait explicitly refreshes creation after programmatic selection. Previously the handler ignored Direct events, and the opening test supplied a synthetic selection event. The origin arrows use FVillageRoute and the portrait cards use the current available entities. After binding or loading, the existing chapter action appears above the optional practice controls. Spell assignment remains available before travel.


### Standalone pause return

The pause root exposes Return to main menu only in standalone. Validate the title package, then write any active campaign using the existing synchronous SaveCampaign path. On failure keep pause, input focus and the player in place. Successful writes retain binding, profession and story gates, primary spell, corruption and owned/equipped conduits. Resume follows existing checkpoint rules. Exact player position, enemy state and partially finished fights are outside this save format. The title's Characters action creates a fresh setup session. No new network travel or schema changes.


### Village collapse and First Passage

The standalone village route extends the timed assault through automatic flight. VillageCollapse generates matching irregular triangle prisms using the built-in ProceduralMeshComponent plugin. They use the route floor material. The original collider supports the character until 0.68 seconds. Cosmetic pieces separate in a seeded wave, with no Chaos bodies or changes to save data. The camera looks down before travel. Village saves use L_FirstPassage. Keep L_DungeonBlockout for isolated fixtures. Scripts/BuildFirstPassage.py derives the chapter map from that fixture, strips test stations, adds a lesson gate and a guarded gallery and builds an outdoor approach in the same level. PreparePassage filters props by bond and resumes escaped characters outdoors. Existing gates own progression. The exterior is a local preview with perimeter collision, without regional streaming.


### New-character opening

The setup controller distinguishes successful creation from loading for its own lifetime. On Start Campaign, a newly saved village character travels to L_BlackDawnOpening with PrologueSlot. The opening controller reads the local profile, resolves an allowed village through FVillageRoute and starts the film. Skip and film completion share the same destination and DungeonRehearsalSlot. Without a valid option the title opens normally. No schema changes. Voice follows the three caption changes, uses master and effects gain and stops on travel.


### Rain arch preview

Preview Rain Arch.cmd uses the standalone development-only HighlandMagic path on L_RainArch. The local hand rig and a single moving Void light reuse the existing preview component. The camera and projectile share the player view. The light follows the gather, flight and contact state with no new gameplay, affinity or network state. Level regeneration replaces only actors tagged RainArchLayout in the study map.


### Village escort appearance

FVillagePerformance selects the neutral escort mesh and rain hood together when available. The cape tracks the existing torso, and the head rotates around the original neck with a reduced turn to keep clear of the lining. The old eyelid geometry only runs on its compatible heads. The previous component set remains the fallback. No collision, encounter clock, authority or save changes.


### Local facial reactions and tutorial hints

VillagePerformance supplies per-component values 0 through 4 for blink, horizontal and vertical gaze, brow and jaw. FinishEscort uses them for local vertex movement and eye shading. The preview socket heights for root placement are 167.75 and 175.68 cm. The baked eye openings used for shading are at 167.75 and 176.39 cm respectively, measured with Scripts/MeasureCast.py. Both heads use the existing neck and torso pose, original reaction timing and a common target socket height. No separate gameplay state or replicated transforms. This method supports short expressions on neutral geometry. It lacks facial DNA, phonemes and physically articulated eyelids.

First Passage reads the equipped lesson spell and current input binding for the objective. Campaign casting still uses the two-handed primary slot. Tutorial gates and spell mechanics are unchanged.


### First Passage guard presentation

The solo passage spawns its existing two provisional guards. Each uses the Ossuary walker with its capsule depth, a standing initial pose and cosmetic limb placement. The static body remains the fallback. Only guards and the existing Tarn patrol use the committed swing path. At contact the server checks the original target, sight, range, facing and suppression. No client animation grants damage. Hit recoil moves the visual rig only. Defeated guards stop blocking and finish a short kneeling pose on component tick.

The five gallery lights come from BuildFirstPassage.py. The solo controller identifies them by position and radius, changes one to cool fill and varies four amber intensities on a game-time timer. Recheck that selection after map edits.


### First Passage fixture placement

GalleryPractical marks the four existing warm lights moved toward the mounted lanterns. The central cool pool and older levels use position matching. The gallery script updates labelled actors and leaves collision disabled on dressing. The hostile walker uses separate arm arcs for straight ossuary arms. Existing summoned walker poses retain their original timing.


### First Passage companion traversal

The existing server-owned summoned pawn tracks a bounded trail of recent player positions on L_FirstPassage. It moves toward the newest clear position and filters enemies by sight before pursuit. The summoner and servant ignore each other for movement through narrow doors. Enemy collision, spell ownership and the attack cooldown stay authoritative. Other maps keep their AI movement requests. The local dungeon rig animates a strike on successful damage.

The gallery seal uses Practice.Tutorial.Finished, the gate saved by the far altar. Scripts/RepairPassageGate.py corrects the previously authored level in place. BuildFirstPassage.py also assigns the corrected requirement.


### Pause display options

The pause root opens UWarlockStoryVideoOptions over the existing local panel. The player keeps UI focus and standalone pause. Changes stay in the controls until Apply, which previews through UGameUserSettings. Use a real-time deadline during pause. Back, Escape, timeout or widget destruction restore the snapshot. Keep changes confirms and saves. A fixed scale disables dynamic resolution. Borderless follows desktop size. The Balanced shortcut chooses Epic quality and 75 percent scale while leaving frame cap and window mode alone. LaunchChapter.ps1 no longer forces windowed 1080p.


### First Passage presentation and verification

L_FirstPassage uses a dedicated AWarlockStoryHUD path. The left edge is inset from a centered area at most twice the viewport height in width. The single-slot spellbook reads current grants, cooldowns and input mappings. Equipping still uses RequestEquipSpell and the existing authority checks. Staging and arena loadouts retain their original layout. Gate guidance reads live barrier collision and saved objectives, with no extra story flags.

The older First Passage map receives the vault light adjustment at runtime only for the original movable light at (-100, -1630, 227). The generator authors the replacement position (80, -1630, 227). The four lanterns and the light count, intensity and radius are unchanged. No level regeneration was performed.


### First Passage architecture by profession

PreparePassage resolves the existing FVillageRoute dungeon key after campaign load. PassageDressing::Install accepts only standalone L_FirstPassage, creates a single transient set and groups procedural surfaces by material within four independently bounded areas. Installation also runs after death or saved escape travel. No per-frame geometry generation, collision, navmesh changes or extra lamps. Materials use the established wall and floor axes. Animated water shares the existing tarn material. Wet surfaces are shallow visual overlays with a clear lesson trench. Doors, encounter points, save flags and private eligibility remain on the shared map.

First Passage melee uses a provisional 400 ms commitment and 830 ms recovery. Encounter identity drives the authority-side timing independently of mesh availability. On contact the original victim must be alive, visible, within reach and inside the forward arc. Death clears a pending swing. Creature poses anticipate the same contact time. Existing fixture spellcasters and the earlier dungeon maintain their own attack behaviour.
