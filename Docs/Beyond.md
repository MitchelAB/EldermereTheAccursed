# Beyond the Crypt • v0.3 solo review

[Two standalone tester builds](PrivatePlaytests03.md) are frozen separately. This newer game uses the same UE 5.9 project. All site names, lines, rewards, tuning and geography below are provisional. The two introductions and crypt are still the only routes.

## Start playing

Run **Scripts/Play Beyond the Crypt.cmd** on the development PC. This starts a separate profile on first launch and resumes that profile next time. For another clean profile pass `-Fresh`. To continue a v0.2.3 campaign, close the older game and run **Scripts/Continue from 0.2.3.cmd** once. It copies and verifies the records from the newest local Player directory into a fresh v0.3 profile before selecting it. Use the normal Beyond launcher thereafter. Choose the slot and load the desired record. A pre-Crossing record has no purchased items, event wins, spent points or post-crypt quest flags. Earlier characters keep their bond, robe, loadout and existing map exploration. Do not copy a v0.3 save back into an old release.

Click or hold to walk. Use E when prompted. Dialogue supports the mouse, number keys, arrows and Enter. Escape leaves a conversation. Use F to read the journal. Follow the on-screen trail, open the map with the current map binding and explore beyond the road. There is no fast travel. F10 saves in safety. The normal launcher uses the existing ultrawide 75% TSR setup and 120 FPS limit. Use -Native for full scale.

## Where to go

Speak to the original resident to finish the introduction, then speak to Elin again. Postpone freely or take **The Missing Cart**. The well marks the market. Kit sells supplies, Garran values equipment, Nell offers rest, Sera provides shelter and Wyn knows the road. Read the board for local leads. No purchase is necessary. The village uses familiar animated body and clothing variants with idle and facing changes. Bespoke performances and full schedules are outside this pass.

| Route from the market | What to look for | Interaction |
|---|---|---|
| North along the main road | Fallen fence at 47 m, spilled rye at 71 m, wreck at 89 m | Inspect all three, defend yourself and return the harness to Elin |
| Near the old watch | Kegs, 58 m north | One-time cache, 15 XP and 5 gold |
| West along the crossroad | Relief 125 m west | One-time discovery, 15 XP |
| East | Camp at 85 m | Optional pair of beasts |
| South | Shrine at 97 m | Optional stronger guardian |
| North beyond the cart | Tracks at 121 m | Optional hunting pair |

Distances are approximate axis offsets from the local origin. Follow the winding roads. The [layout](CrossingLayout.svg) is for reviewers and does not reveal the player's map. The 1 km square remains contiguous. The denser detail follows terrain tiles and the existing roads, bridge banks, wooded slopes, ruins and farms. The settlement and adventure occupy a small part of the region.

Only one optional opportunity can be offered at a time. A per-character seeded roll at authored sites depends on visit order. Walking past is safe. Inspect and confirm to start. Enemies appear away from the player. Leaving the area cancels the attempt. A reload restores the saved opportunity, never half a creature fight. The three sites reuse two combat patterns. There is no procedural quest generation. A victory awards 18 XP and 5 gold, changes the eligible site and starts a shared 720 seconds of play before the next offer. No offline clock. Reverting to an earlier save restores its whole state.

## Progression

The cart clearing gives 25 XP. Turn-in gives 100 XP, 24 gold and an amber ring exactly once. The expected direct route reaches 330 XP, level 4. Use **I → R** for the ring, **I → T** for the second spell and **Tab** to inspect or assign spells. Confirm a permanent choice twice. One point is earned per 100 XP interval and one spent on the single second spell. The Unbound Void can learn Void Pulse or Soul Strike. The Crimson Sovereign can learn Blood Lance or Soul Strike. Conduit access to Soul Strike remains independent of permanent knowledge. The robe remains cosmetic. The ring adds 12% power while worn. Garran buys it only while stowed. Health and mana consumables each cost 4 gold, sell for 2, have eight units in stock and a carry limit of twelve. No merchant sells equipment.

See Config/DefaultGame.ini and Crossing.h for tuning and placement. Preserve the tested economy when interpreting existing version 1 road records. Changing ledger constants later requires versioned migration. No faction simulation, other professions, capital, co-op campaign, broader crafting, new catalogue or ultimate unlocks. Gravitational Pull and Sanguine Bind are deferred within the limited choice scope. Human usability, audio and visual sign-off are pending.
