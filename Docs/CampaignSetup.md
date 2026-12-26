# Campaign setup

Run [LaunchCampaignSetup.ps1](../Scripts/LaunchCampaignSetup.ps1) from the repository root, or open L_CampaignSetup in standalone. The existing Movement Gym, Arcane Testing Grounds, and Gateway Practice maps keep their original entry points.

1. Select one of three slots.
2. For a new campaign, enter a character name and select one of the three approved ancient entities. The menu shows the selected entity description. Select **Create and bind** to save the campaign and bind the entity permanently.
3. For an existing campaign, select its slot and **Load campaign**. Character name, entity and saved story flags return with the campaign.
4. **Enter staging** closes the menu and equips your entity starter spells and lets you try them on the staging target. Use the Unreal console command **CampaignMenu** to reopen the menu and **Save campaign** to update the active slot. Relaunch campaign setup to choose another campaign.

Campaign setup is a pre-introduction standalone stage. Character appearance, professions, starting village routing, intro content, gameplay checkpoints, inventory and autosave remain separate increments. The approved background package is pending.

## Starter spell practice

| Bound entity | Left mouse | Right mouse | 2 |
| --- | --- | --- | --- |
| The Unbound Void | Void Projectile | — | Gravity grab and throw |
| The Withered King | Necromantic Bolt | Withered Vitality | Raise Undead |
| The Crimson Sovereign | Blood Projectile | — | Blood Siphon |

Press **Tab** to move available starters between slots. Cast at the target ahead, use **E** on the nearby refill station, and aim at the loose stone to try Gravity. Each kit is granted from the permanently bound entity when you enter staging, including after loading an existing save. Loadout edits are session-local. The starter effects and tuning are provisional, and campaign spell discovery is a separate milestone.

## Save format and recovery

Normal local files are under the project Saved/Campaigns directory. The three fixed slots use versioned UTF-8 records holding a campaign ID, display name, entity ID and story gate IDs. The existing Player State binding API applies the identity on authority. An occupied slot cannot be replaced through creation. Entity and character identity cannot change on an update. The store uses an exclusive writer handle per slot, a staged file, and a previous readable backup. An unreadable or missing primary can fall back to its backup. A newer version is reported as unavailable and is left in place. Test runs use a separate GUID-scoped directory.

## Verification

Run the existing standalone automation tests WarlockStory.Campaign.Create and WarlockStory.Campaign.Load in **separate processes**, with a common fresh GUID passed as **-WarlockCampaignTestRun**. The first process selects the entity and submits the native menu, then saves a test story flag. The second confirms the identity and flag survive restart and checks damaged-save recovery and future-version rejection. See the [testing record](Testing.md).
