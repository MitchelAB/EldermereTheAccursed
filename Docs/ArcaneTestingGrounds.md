# Arcane Testing Grounds

Development map at `/Game/WarlockStory/Maps/L_ArcaneTestingGrounds`. The central outdoor ruin leads east to the ritual chamber and west to a dungeon obstacle course. Combat targets, editable enemy spawn markers, a summon marker, and physics stones provide space for entity abilities. The project default is the campaign opening.

## Launch

Run `.\Scripts\LaunchArcaneTestingGrounds.ps1` from the repository root for standalone. Use `-Listen` on the host and `-Join 127.0.0.1:17861` in a second process to test locally. You can also open the map from the Content Browser and select Play.

Press **Tab** for the fixture spell loadout. Select a slot and spell with the arrow keys and confirm with **Enter**. Equip **Fixture Burst**, aim at a surface near targets, and cast using the selected slot.

Follow the courtyard signs for Gravity, target practice and the ritual chamber. Cast at the training targets to damage them and use **E** to reset them. Aim at the east ritual altar and press **E** to restore health and mana. Use a compatible Gravity spell for the west stones. Architectural and staging display props provide scenery.

The Stage 6 projectile prototypes are available in this arena. Use **Tab** to assign **Void Bolt** while practising as The Unbound Void. To try **Blood Lance**, use `Arcane entity CrimsonSovereign` before choosing the spell. Both travel and can hit intervening geometry. Campaign staging still uses the separate rehearsal kit. [Stage 6 verification](MagicSystem.md)

For Gravity practice, walk through the **west arch** into the dungeon. The dark stones are on the left inside. Aim at a stone and press **2** to grab it. Move your view to guide the stone, then press **2** again to throw it where you aim. The grab costs mana and the throw starts the cooldown. The arena starts with The Unbound Void as your temporary practice entity and Fixture Gravity in ability slot 2. The Crimson Sovereign can also use it. Enter `Arcane reset` to drop held stones and restore their starting positions.

For Necromancy practice, enter `Arcane entity WitheredKing` in the console. Press **Tab** and equip **Fixture Raise Undead** in any spell slot. Cast toward clear ground in the courtyard. The minion follows its caster on the navmesh and attacks nearby live test enemies. Use `Arcane spawn` to spawn an opponent at the nearest practice marker. Each caster can have one active summon group at a time. The single-minion fixture costs 25 mana and lasts 35 seconds. `Arcane reset` clears all practice summons.

Test enemies retaliate against a visible minion that strikes them inside their leash. The minion displays its health and disappears when defeated. The Withered King's Death's Servant passive grants the arena summon 90 HP and 17.5 strike damage, up from its 72 HP and 14 damage base values. These are provisional values.

## Practice controls

Open the Unreal console and enter `Arcane help`. Shared commands run on the local host in co-op.

| Command | Action |
| --- | --- |
| `Arcane entity UnboundVoid` | Set a temporary practice identity. Other options are `WitheredKing` and `CrimsonSovereign`. |
| `Arcane restore` | Restore the host's health and mana. |
| `Arcane cooldowns` | Clear the host's spell cooldowns. |
| `Arcane spawn` | Spawn a melee test enemy at the nearest enemy marker. |
| `Arcane caster` | Spawn a ranged test caster whose magic can be suppressed by Nullification. |
| `Arcane clear` | Clear enemies spawned by the practice console. |
| `Arcane invulnerable` | Toggle the host's damage response. |
| `Arcane reset` | Clear practice enemies, reset targets and physics props, restore host resources and cooldowns, and return the host to normal damage handling. |
| `Arcane status` | Show frame delta, health, and mana. Unreal's `stat fps` and `stat unit` give live engine statistics. |

The practice choice is separate from the permanent binding. Co-op clients can choose their own practice entity. The host controls shared commands such as spawning and resetting. The console is disabled outside the arena and in shipping and test builds. Use `CorruptionPractice Expose` and `CorruptionPractice Resist` to adjust your own temporary corruption in 20-point steps. A new practice entity resets this value. The owner HUD displays it and eligible spell damage scales with it. Permanent spell learning remains a later increment.

## Entity spellbook

Use `Arcane entity UnboundVoid`, `Arcane entity WitheredKing`, or `Arcane entity CrimsonSovereign`. Open **Tab** and choose a spell with the arrow keys, then press **Enter**. The loadout shows eligible spells, school, tier, mana, cooldown and description. Use **1**, **2** or the mouse button matching the chosen slot. The HUD displays the active form and its remaining duration.

| Entity | Ultimate | Prototype behavior |
| --- | --- | --- |
| The Unbound Void | Event Horizon | Aim into a group to damage enemies and pull them toward a rift. |
| The Unbound Void | Nullification | Suppress nearby hostile casters. Use `Arcane caster` to spawn one. |
| The Unbound Void | Devouring Void | Damage one target and recover mana from damage dealt. |
| The Withered King | Army of the Damned | Aim at open ground to raise up to three undead. |
| The Withered King | Death's Grasp | Aim into a group to pin enemies in place. |
| The Withered King | Withered Incarnation | Temporarily empower Necromancy spell damage and gain a spectral aura. |
| The Crimson Sovereign | Blood Dominion | Drain opponents nearby and recover health. |
| The Crimson Sovereign | Crimson Legion | Aim at open ground to summon up to three Blood constructs. |
| The Crimson Sovereign | Sovereign Ascension | Temporarily empower Blood spell damage and gain a crimson aura. |

Starting roles include Void Projectile, Necromantic Bolt, Blood Projectile and Blood Siphon, plus the existing Gravity and Raise Undead fixtures. The project docs leave the full spell progression and final tuning open. These ranged offensive fixtures use instant traces and visible streaks. The forms use timed bonuses and Niagara auras. Summons use static prototype meshes.

To try combat mana recovery, use `Arcane spawn`, damage the live enemy, then pause casting. Mana starts returning two seconds after the last spend and continues during the eight-second combat window. Taking hostile damage or dealing more damage extends the window. Stationary and moving practice dummies are for targeting and do not start combat.

## Asset pipeline

The Blender source and FBXs live under [Assets/ArcanePrototype](../Assets/ArcanePrototype/). Use Blender 5.3.1 in background mode with `--python Scripts/GenerateArcanePrototype.py` to regenerate them. Run Unreal's Python commandlet with `Scripts/CreateArcaneTestingGrounds.py` to import the assets and create the map. The importer verifies the floor is about four metres wide, adds simple collision to the relevant modules, and preserves a saved arena. Imported modules live under `/Game/WarlockStory/Dev/ArcaneKit`.

Run `Scripts/TextureArcanePrototype.py` in Blender with the existing source scene open to regenerate the packed stone and iron maps. Red stores surface value, green stores roughness, and blue stores relief for Blender bump shading. `Scripts/ApplyArcaneTextures.py` imports the maps and applies value and roughness to the Unreal kit materials. The stone, trim, and iron use muted variations drawn from the approved gothic direction.

## Effects and next increments

Fixture Gravity shows a blue Niagara pulse at the grab, a rotating pressure-ring effect attached to the held stone, and a directional burst when it is thrown. The loop ends when the stone is released or reset. Both players see the effects in local co-op.

The other fixture casts use these prototype visual treatments. They keep their existing gameplay and access rules.

| Fixture | Niagara impact |
| --- | --- |
| Bolt | Purple-black Void rift shapes |
| Lance | Dark Shadow smoke |
| Spark | Teal Soul wisps |
| Pulse | Green spectral Necromancy mist |
| Burst | Crimson Blood tendrils across the impact area |

The emitter assets and sprite materials are under `/Game/WarlockStory/Dev/Effects/Niagara`. `Scripts/CreateArcaneNiagaraEffects.py` records their authoring and the fixture presentation assignments. Full transformation animation, gameplay-linked distortion, and final accessibility and scalability tuning remain open.

The standalone offscreen sample at 1920 × 1080 on the RTX 5060 averaged **152.1 FPS** over 457 frames, with **6.58 ms mean** and **8.29 ms p95** wall-clock frame times. It measured the quiet courtyard after warmup. Representative co-op effects, summon stress tests, and GPU profiling remain pending. See the [1080p test report](../Saved/Automation/ArcaneStandalone1080/index.html).

The one-host/one-client smoke run confirmed map loading and moving-target updates on both peers. The host test also exercised practice entity switching, resource restoration, enemy spawning and reset. See the [local co-op report](../Saved/Automation/ListenSmoke-20261226-190116-3117/index.html).

## Title access and navigation

Choose **Arcane testing grounds** on the development title screen for the separate practice map. Keep its dynamic navigation volume intact when resaving. Scripts/RefreshArenaNavigation.py clears only the generated default Recast cache. Verify the result with WarlockStory.SummonFixture.Standalone and Scripts/TestListenServer.ps1 -SummonFixture.
