# Campaign setup

The normal standalone launch opens the title menu. **Begin story** plays the real-time Black Dawn cinematic and automatically opens character creation. Select **Characters** to go there directly, or press **Esc** during the cinematic. See the [demo guide](Demo.md). Developers can still launch `L_CampaignSetup` directly to work on the staging fixtures.

Run [LaunchCampaignSetup.ps1](../Scripts/LaunchCampaignSetup.ps1) from the repository root, or open L_CampaignSetup in standalone. The existing Movement Gym, Arcane Testing Grounds, and Gateway Practice maps keep their original entry points.

1. Select one of three slots.
2. For a new campaign, enter a character name and select one of the three approved ancient entities. The right panel shows its original provisional portrait, approved schools and description. The middle panel shows a static Blender portrait study shared by all origins. Character customization and a rigged turnaround remain open. Select **Create and bind** to save the campaign and bind the entity permanently.
3. For an existing campaign, select its slot and **Load campaign**. Character name, entity and saved story flags return with the campaign.
4. After binding or loading, use **Active spell** to select one allowed spell, then click **Assign spell**. **Practice room** keeps the current arrangement and lets you try it on the staging target. Use **CampaignMenu** in the Unreal console to reopen setup and **Save campaign** to update the active slot. Relaunch campaign setup to choose another campaign.

Campaign setup is a pre-introduction standalone stage. Character appearance, professions, starting village routing, intro content, gameplay checkpoints, wider inventory categories and autosave remain separate increments. The approved background package is pending.

## Starter spell practice

| Bound entity | Initial selection | Other choices |
| --- | --- | --- |
| The Unbound Void | Void Bolt | Gravitational Pull, Soul Strike |
| The Withered King | Shadow Lash | Raise the Dead, Soul Strike |
| The Crimson Sovereign | Blood Lance | Soul Strike |

Use **Tab**, **Left/Right**, **Enter**, then **Esc** to change the active two-handed spell. Cast with **left mouse**. Hold to charge Raise the Dead, release early to cancel, and cast it again to dismiss the servant. Use **E** at the refill station. Save or enter the rehearsal to persist a selected starter. Older saves without a valid choice use the entity default. The initial selection order and tuning are provisional. [Stage 6 integration](MagicSystem.md)

## Corruption practice

In staging, aim at the **Exposure** reliquary or the **Resist** altar and press **E**. The HUD shows your own corruption. The prototype steps are 20 points on a 0–100 scale. Eligible spell damage scales up to 25% at maximum. Generic fixtures do not receive the increase. These values are provisional. You can also use **CorruptionPractice Expose** and **CorruptionPractice Resist** from the Unreal console in Campaign Setup or the Arcane Testing Grounds.

Campaign saves include corruption. Version-1 saves load with zero corruption and upgrade on the next save. Arena practice is temporary. These fixtures do not establish campaign consequences, automatic corruption sources or final thresholds.

## Conduit equipment practice

1. Enter staging and approach the two small conduit displays near the main practice target. Aim at one and use **E** to collect it. Each display supplies one copy per character.
2. Open **CampaignMenu** in the Unreal console. The inventory selector lists owned conduits and shows the equipped rune. Choose a compatible owned conduit and select **Equip**.
3. Return to staging and press **Tab**. The equipped rune is available to slot and cast. The practice Void and Blood conduits require The Unbound Void and The Crimson Sovereign respectively. They are optional items; all three entities retain their starting spells.
4. Use **Unequip** to revoke the rune. If it is cooling down, wait for the cooldown. Use **Save campaign** to persist inventory and the equipped item. The equipped rune becomes available again on load. The starter spell is saved by catalogue ID. Equipment runes are temporary and excluded from the dungeon.

These fixtures use one conduit slot and a provisional capacity of 16 owned conduits. Their fixed rune definitions are data assets. Crafting, item upgrades, randomized rolls, trades, production loot, and final equipment presentation remain separate work.

## Tutorial trial

Enter staging, move to the **Trial entry** marker and press **E**. Follow the temporary objective at the top left:

| Entity | Practice proof |
| --- | --- |
| The Unbound Void | Aim at the marked Gravity stone, press **2** to grab it, then press **2** again to throw it. |
| The Withered King | Aim at the marked remains and press **2** to raise an undead servant nearby. |
| The Crimson Sovereign | Use **E** on the separate **Drain** station to lose some health. Aim at the standing staging target and press **2** so Blood Siphon restores health. |

Use the default loadout or the current binding shown beside the spell name. Once the objective changes, approach the stone **Trial exit** and press **E** to complete the practice trial and save. The campaign menu can save intermediate progress. Opening the same slot again restores the trial checkpoints.

The trial takes place on the existing neutral floor. Its checkpoints are rehearsal milestones separate from the chapter, village assignment, boss, and co-op unlock.

## Practice beast encounter

After saving at the trial exit, walk to the **Practice beast encounter** marker on the opposite side of staging and press **E**. The marker restores health and mana on starting the encounter. Step around the marker for a clear line of sight, then use the bound entity's starter spells and dodge. After defeating the beast, press **E** at the same marker to save the victory. If you run out of health, return to the marker to reset the fight. An unfinished fight resets when you reopen the game. This is a standalone rehearsal for the chapter boss.

## Practice escape

After saving the beast victory, find the **Practice passage** sign on the north side of staging. Enter from the signed end, go around both stone obstructions, and walk through the ruined portal. Crossing the exit after the middle threshold saves the rehearsal automatically. The HUD confirms when it is saved. If the save fails, step out of the portal and cross again. This standalone checkpoint belongs to the practice course.

## Save format and recovery

Normal local files are under the project Saved/Campaigns directory. The three fixed slots use versioned UTF-8 records holding a campaign ID, display name, entity ID, story gate IDs, corruption, conduit instance IDs, and the equipped conduit ID. Version-1 and version-2 records load with an empty conduit inventory. The existing Player State binding API applies the identity on authority. An occupied slot cannot be replaced through creation. Entity and character identity cannot change on an update. The store uses an exclusive writer handle per slot, a staged file, and a previous readable backup. An unreadable or missing primary can fall back to its backup. A newer version is reported as unavailable and is left in place. Test runs use a separate GUID-scoped directory.

## Verification

Run the existing standalone automation tests WarlockStory.Campaign.Create and WarlockStory.Campaign.Load in **separate processes**, with a common fresh GUID passed as **-WarlockCampaignTestRun**. The first process selects the entity and submits the native menu, then saves a test story flag. The second confirms the identity and flag survive restart and checks damaged-save recovery and future-version rejection. See the [testing record](Testing.md).
