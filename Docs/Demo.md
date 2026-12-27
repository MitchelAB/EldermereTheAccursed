# Eldermere: The Accursed · Single-player preview

[Open the illustrated guide](../Demo%20Guide.html) for spell captures and title music.

Double-click **Play Eldermere.cmd** in the project root. This local build uses Unreal 5.9 in standalone game mode at 1920 × 1080. It opens a dedicated three-slot profile that stays the same on each launch. Existing campaign saves and older rehearsal profiles stay separate.

## Sound

Open **Options** on the title screen or press **F10** while playing. Solo gameplay pauses while the panel is open. Adjust master volume, music and ambience, and effects independently. The initial values are 30%, 35% and 50%. Select **Test effect** to hear the Soul cue, or **Defaults** to restore these levels. **Back** or **Esc** saves and returns. The standalone HTML guide uses its own browser audio controls.

## Start here

Select **Begin story** or press **Enter** for the Black Dawn. **Esc** skips the cinematic. **Characters** takes you directly to the same character menu. **Arcane testing grounds** opens a separate development arena with earlier test spells and enemies. Its controls and loadouts are independent of the campaign.

1. Pick an empty slot, name your character, choose an entity, then **Create and bind**. The binding is permanent. Use one slot per entity to see all three paths.
2. Choose an active spell and press **Assign spell**. For a fresh character choose **Begin awakening**. Walk forward to the central brazier and press **E** nearby. The encounter, first manifestation and fall happen automatically. This temporary watch scene stands in for the background-specific village sequence. After reaching the dungeon choose **Enter the dungeon** on reload. **Practice room** opens the earlier equipment and corruption test room.
3. In the dungeon move with **WASD**, sprint with **Shift**, jump with **Space**, crouch with **Ctrl** and dodge with **Q**. Aim at interactable objects and press **E**. Turn left from the starting view. Walk past the refill plinth to the trial entry marker by the wall and press **E**.
4. **Left mouse** casts your active two-handed spell. To switch, press **Tab**, **Left** or **Right**, **Enter**, then **Esc**. Wait for the current cooldown before changing spells.
5. Complete your entity lesson, interact with the gate, cross the span and use the trial exit to save. Follow the [dungeon route](DungeonBlockout.md) through the beast, escape and surface stairs. Death returns you to the entrance with saved progress.
6. To try a different binding, close with **Alt+F4**, relaunch and use another slot. To resume, select an occupied slot and **Load campaign**.

## Spell trials

| Character | Try first | Complete the lesson |
| --- | --- | --- |
| The Unbound Void | Fire Void Bolt at the straw target. | Pull the loose stone away from its starting point with Gravitational Pull. |
| The Withered King | Aim Shadow Lash at the target. | Aim toward the remains and hold Raise the Dead until the servant appears. Lead it to the gate. Cast again to dismiss it after the trial. |
| The Crimson Sovereign | Turn right from the starting view and find the red drain plinth and press E to lose health. | Land Blood Lance on the target to recover health through Forbidden Vitality. |

All three have Soul Strike. Try it on the same target to compare the entity tints. Numerical balance and visual treatments are provisional. The surface landing ends this preview. The route skips the pending village and story encounter. [See the implementation limits](MagicSystem.md).

## Local art previews

- [Walk the Highlands](../Walk%20the%20Highlands.cmd) opens a separate non-canon mountain pass. Follow the road through the arches to explore.
- [Preview Magic Schools](../Preview%20Magic%20Schools.cmd) opens the art study. Left and right cycle the 19 effects. The conventional samples are cosmetic.
- [Magic gallery](../Saved/Artifacts/MagicStudies.html) contains the isolated samples and the eight entity-specific dungeon captures from the local test run.

## Highland World Partition comparison

[Explore the Partitioned Highlands](../Explore%20the%20Partitioned%20Highlands.cmd) opens the experimental version. Use the same route as Walk the Highlands. Sprint through the arches and turn back after the last arch. Watch for distant objects appearing abruptly, shadows shifting, pauses and missing ground. The original map remains the visual control. This is an isolated test, with no campaign progression or village assignment.

## Outdoor magic review

[Walk and Cast](../Walk%20and%20Cast.cmd) launches L_HighlandWalk_WP in standalone with -HighlandMagic. Move and sprint normally. Use the wheel or left and right arrows to change schools. Left-click to project a sample towards the crosshair. Hold right-click for a steady view. Esc opens the pause menu.

This is an isolated art viewer. The first six schools have contact effects. The other seven are conventional visual studies. The shared flight is a viewing aid and does not describe how the spells work in combat. Casting gives no grants, damage, XP or changes to campaign saves. The original highland launchers do not enable this mode.

## Lake route

[Explore the Tarn](../Explore%20the%20Tarn.cmd) opens the extended study with the same controls as Walk and Cast. Follow the paired slate markers. Look right at the low point on the road to see the island. Turn back at spawn for the older pass.

From Void, press the right arrow four times to select Raise the Dead. Left-click over open ground to call a skeleton. Switch schools to keep it alongside you. Press G to dismiss. Right-click previews the ground seal. This cosmetic companion uses a static mesh and short ground traces. Campaign combat servants use their own AI. The lake is scenery without swimming or water physics.

## Cliff and current study

[Explore the Tarn](../Explore%20the%20Tarn.cmd) now starts L_TarnCliffs_WP. The previous L_TarnWalk_WP stays available as a terrain control. The replacement builds on the same road and island. Open ground near spawn is best for the new training controls.

| Key | Outdoor test action |
| --- | --- |
| T | Reset a straw dummy and two physics stones in front of you |
| 1 | Send a short-range Void Pulse out from the player |
| 2 | Push the practice stones in the direction you are looking with Force Repulsion |
| G | Dismiss the raised servant |

The two numbered actions are isolated mechanics tests. They do not grant spells, consume mana or change the save. The viewer skeleton now uses jointed movement with ground probes. Its cloth is still rigid. The water reflects the scene with a shifting surface normal and has no simulated current forces.

## Tarn Adventure prototype

Use [Tarn Adventure.cmd](../Tarn%20Adventure.cmd) for a new local, unbound standalone run. Follow the track through the firs towards the fires. Learn Bone Spear with E at the open book inside. Turn around, leave by the doorway and follow the shore side of the ruin to the far track. The HUD shows nearby enemy health and trail progress. Try Q with a clear patch of ground in view, then circle the beast to watch your servant fight. See [Highland Walk](HighlandWalk.md) for the other controls. This run has no campaign save.


## Tarn Adventure revision, 2026-12-27

The latest trail uses Q for an exposed skeleton, 1 for Void Pulse and 2 for Force Repulsion. The local hand presentation leaves aim and collision unchanged. These abilities and temporary costs are restricted to the unbound study. Creature animation clips are still separate from the live beast.


## Corruption on first-person hands

In Tarn Adventure press F6 to cycle the cosmetic entity appearance and F7 to step from zero to full preview in quarters. Hold RMB to see the markings flare. This unbound preview resets on reload. In the standalone dungeon the appearance uses the character's bound entity and current corruption instead. These effects are on the gloves only.


## Trail combat feedback

The red arc indicates the direction of incoming damage. White hit flashes turn gold on lethal hits, including servant kills. Spell rejections can indicate cooldown, mana, blocked summoning ground or the missing book. F10 opens options for effects volume.
