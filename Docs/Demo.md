# Eldermere: The Accursed · Single-player preview

[Open the illustrated guide](../Demo%20Guide.html) for spell captures and title music.

## Choose a save profile

- [Play Village Preview.cmd](../Play%20Village%20Preview.cmd) starts the current chapter with three empty slots on each launch. Returning to the title keeps the current slots. Previous profiles remain under Saved/Automation/CampaignProfiles.
- [LaunchChapter.ps1](../Scripts/LaunchChapter.ps1) reuses the three rehearsal slots under Saved/ChapterRehearsal across launches.
- [Play Eldermere.cmd](../Play%20Eldermere.cmd) starts fresh on the older watch route. Use the brazier in that fixture. It skips the villages and uses the earlier [dungeon blockout](DungeonBlockout.md).

## Display and sound

Press **Esc** during gameplay and choose **Display & graphics**. Set window mode, resolution, frame limit and render scale. On a 3440 × 1440 panel try **Balanced** for Epic quality at 75% internal scale. **Apply** starts a 15-second preview. Choose **Keep changes** to save, **Revert** to undo, or let the timer expire to restore the previous settings. The campaign launchers leave the display mode and resolution to Unreal.

Open **Options** on the title screen or press **F10** while playing. Solo gameplay pauses while the panel is open. Adjust master volume, music and ambience, and effects independently. The initial values are 30%, 35% and 50%. Select **Test effect** to hear the Soul cue, or **Defaults** to restore these levels. **Back** or **Esc** saves and returns. The standalone HTML guide uses its own browser audio controls.

## Start here

1. Choose **Begin story**, an empty slot and a name. Cycle the profession arrows to see the village. Choose an entity portrait and **Bind character**. The bond is permanent. Each profession supports all three entities.
2. Choose a starter, **Assign spell**, then **Start campaign**. The Black Dawn plays for a newly created village character. **Esc** skips the film.
3. Press **E** at the worktable on the left, then interact with the villager and follow them along the trail. The encounter, flight and collapse play automatically. Controlled spells begin in the dungeon.
4. Move with **WASD**, sprint with **Shift**, jump with **Space**, crouch with **Ctrl** and dodge with **Q**. Use the key shown at the crosshair to interact.
5. **Left mouse** casts the active two-handed spell. In First Passage, open **Tab**, browse with the arrow keys and press **Enter** to equip and close. **Esc** cancels. Wait for the current cooldown before switching. These are default keys.
6. Complete your lesson below. Activate the seal, cross the bridge and save at the far altar. Equip an attack spell before entering the west gate. Follow the lanterns past two guards to the beast altar. Touch it to begin the fight and again after victory to save.
7. Retrace the gallery to the entrance hall, open the north gate and turn right. Follow the passage to the surface gate and climb the stairs into the prototype meadow. Death in the dungeon returns you to its entrance with saved progress.
8. To switch characters, choose **Esc** and **Return to main menu**. Use **Begin story** and **Load campaign** in an occupied slot. Use the persistent launcher above to keep those slots between sessions.

## Spell trials

| Character | At the seal | In the gallery |
| --- | --- | --- |
| The Unbound Void | Aim at the loose stone and use Gravitational Pull to move it away from its resting place. | Switch to Void Bolt or Soul Strike. |
| The Withered King | Aim at the remains and hold Raise the Dead until the servant rises. Lead it to the seal. | Keep your servant nearby and switch to Shadow Lash or Soul Strike. |
| The Crimson Sovereign | Use the red font to lose health, then hit the effigy with Blood Lance to regain vitality. | Use Blood Lance or Soul Strike. |

## Find each dungeon

| Profession | Village | Dungeon landmarks | Beast |
| --- | --- | --- | --- |
| Farmer, Woodcutter, Carpenter | Briarhaven | Vault ribs, sealed tombs and iron grilles | Stag |
| Blacksmith, Miner | Stonebrook | Raised portcullises, firing slits and timber galleries | Ram |
| Herbalist, Fisherman | Mistwood | Shuttered gables, planked walkways and shallow water | Spider |

The rooms have different architecture on the same provisional floor plan. Water is cosmetic and the dry path indicates the route. Each profession can use any of the three bonds. Spell tuning and presentation are provisional. [Magic implementation](MagicSystem.md)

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

## Walk to the water

In Explore the Tarn, follow the road downhill toward the island. In Tarn Adventure, keep going past the book ruin and deal with the nearby beast first. Look on the lake side of the track for a pair of pointed stone posts. Walk between them and follow both flights down to the viewing platform. Return the same way. Stay on the steps as the surrounding banks can still lead under the water.


## Starting village preview

The [village route table](VillageRouting.md) covers all seven professions. The separate rendered Black Dawn review video in Saved/Artifacts is silent.

Developers can add -VillageDebug and one of -IntroStart=Escort, -IntroStart=Scene, -IntroStart=Flee or -IntroStart=Fall to a disposable rehearsal run. Reuse an existing pre-manifestation setup save in that isolated profile. These flags skip parts of the encounter and can advance that save.


For a fresh developer-only jump without entering setup, use the following from the project root.

```powershell
.\Scripts\LaunchVillageStage.ps1 -Profession Miner -Bond UnboundVoid -Stage Scene
```

Work, Escort, Scene, Flee and Fall use a new isolated synthetic record per launch. Use -PreviewOnly to inspect parameters without writing or launching. The synthetic version 3 record is specific to this rehearsal. Never use this script to edit campaign saves.
