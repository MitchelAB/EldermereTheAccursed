# Campaign setup

Run [LaunchCampaignSetup.ps1](../Scripts/LaunchCampaignSetup.ps1) from the repository root, or open L_CampaignSetup in standalone. The existing Movement Gym, Arcane Testing Grounds, and Gateway Practice maps keep their original entry points.

1. Select one of three slots.
2. For a new campaign, enter a character name and select one of the three approved ancient entities. The menu shows the selected entity description. Select **Create and bind** to save the campaign and bind the entity permanently.
3. For an existing campaign, select its slot and **Load campaign**. Character name, entity and saved story flags return with the campaign.
4. **Enter staging** closes the menu and equips your entity starter spells and lets you try them on the staging target. Use the Unreal console command **CampaignMenu** to reopen the menu and **Save campaign** to update the active slot. Relaunch campaign setup to choose another campaign.

Campaign setup is a pre-introduction standalone stage. Character appearance, professions, starting village routing, intro content, gameplay checkpoints, wider inventory categories and autosave remain separate increments. The approved background package is pending.

## Starter spell practice

| Bound entity | Left mouse | Right mouse | 2 |
| --- | --- | --- | --- |
| The Unbound Void | Void Projectile | — | Gravity grab and throw |
| The Withered King | Necromantic Bolt | Withered Vitality | Raise Undead |
| The Crimson Sovereign | Blood Projectile | — | Blood Siphon |

Press **Tab** to move available starters between slots. Cast at the target ahead, use **E** on the nearby refill station, and aim at the loose stone to try Gravity. Each kit is granted from the permanently bound entity when you enter staging, including after loading an existing save. Loadout edits are session-local. The starter effects and tuning are provisional, and campaign spell discovery is a separate milestone.

## Corruption practice

In staging, aim at the **Exposure** reliquary or the **Resist** altar and press **E**. The HUD shows your own corruption. The prototype steps are 20 points on a 0–100 scale. Eligible spell damage scales up to 25% at maximum. Generic fixtures do not receive the increase. These values are provisional. You can also use **CorruptionPractice Expose** and **CorruptionPractice Resist** from the Unreal console in Campaign Setup or the Arcane Testing Grounds.

Campaign saves include corruption. Version-1 saves load with zero corruption and upgrade on the next save. Arena practice is temporary. These fixtures do not establish campaign consequences, automatic corruption sources or final thresholds.

## Conduit equipment practice

1. Enter staging and approach the two small conduit displays near the main practice target. Aim at one and use **E** to collect it. Each display supplies one copy per character.
2. Open **CampaignMenu** in the Unreal console. The inventory selector lists owned conduits and shows the equipped rune. Choose a compatible owned conduit and select **Equip conduit**.
3. Return to staging and press **Tab**. The equipped rune is available to slot and cast. The practice Void and Blood conduits require The Unbound Void and The Crimson Sovereign respectively. They are optional items; all three entities retain their starting spells.
4. Use **Unequip conduit** to revoke the rune. If it is cooling down, wait for the cooldown. Use **Save campaign** to persist inventory and the equipped item. The equipped rune becomes available again on load. Spell-slot arrangements remain session-local.

These fixtures use one conduit slot and a provisional capacity of 16 owned conduits. Their fixed rune definitions are data assets. Crafting, item upgrades, randomized rolls, trades, production loot, and final equipment presentation remain separate work.

## Save format and recovery

Normal local files are under the project Saved/Campaigns directory. The three fixed slots use versioned UTF-8 records holding a campaign ID, display name, entity ID, story gate IDs, corruption, conduit instance IDs, and the equipped conduit ID. Version-1 and version-2 records load with an empty conduit inventory. The existing Player State binding API applies the identity on authority. An occupied slot cannot be replaced through creation. Entity and character identity cannot change on an update. The store uses an exclusive writer handle per slot, a staged file, and a previous readable backup. An unreadable or missing primary can fall back to its backup. A newer version is reported as unavailable and is left in place. Test runs use a separate GUID-scoped directory.

## Verification

Run the existing standalone automation tests WarlockStory.Campaign.Create and WarlockStory.Campaign.Load in **separate processes**, with a common fresh GUID passed as **-WarlockCampaignTestRun**. The first process selects the entity and submits the native menu, then saves a test story flag. The second confirms the identity and flag survive restart and checks damaged-save recovery and future-version rejection. See the [testing record](Testing.md).
