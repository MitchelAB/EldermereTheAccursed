# Standalone dungeon blockout

The [first playable chapter](FirstPlayableChapter.md) calls for a dungeon tutorial, corrupted beast, and escape. `L_DungeonBlockout` is a standalone development layout that reuses the existing Campaign Setup controller, entity lessons, beast encounter, and practice escape. The separate map tests movement, clearances, encounter order, and saving with a room layout. Its geometry, labels, enemy appearance, and placement are provisional.

## Start a rehearsal

Run `Scripts/LaunchDungeonBlockout.ps1 -FromOpening` to rehearse the chapter handoff. Select **Begin story** or **Characters**, create or load a character, and select **Enter the dungeon**. For a stable local profile, use [Play Eldermere.cmd](../Play%20Eldermere.cmd). The game saves the selected slot and loads it on arrival, keeping the character's permanent binding, starter kit, and saved progress. The route is an opt-in development shortcut. The approved first encounter and dungeon fall will be authored when their story and background inputs are available.

Run the script without `-FromOpening` to enter the blockout directly and use its Campaign Setup menu. Both routes use a fresh isolated profile by default. Pass the same GUID printed by the launcher as `-Profile <GUID>` to continue a previous rehearsal. The rehearsal action appears only when opening the game with a valid isolated development profile and the opt-in launch mode.

1. Press **E** at **Trial entry** in the lesson room. Follow the HUD. Switch spells with **Tab**, **Left/Right**, **Enter**, **Esc**. Cast with **left mouse**.
2. Resolve the physical lesson at the **Lesson exit** mechanism, then cross the span and interact with the far-side **Trial exit** to save.
3. Go through the south arcade to the **Practice beast encounter** marker. Defeat the beast and interact with the marker again to save the victory.
4. Return through the lesson room to the northwest **Escape passage** gate. Press **E**, turn into the obstacle passage, and cross the ruined exit. Passing the ordered thresholds saves the rehearsal.
5. Press **E** at **Surface access gate** after the escape saves. Climb the stairs to the exterior landing, where the rehearsal ends. The landing is a development endpoint while village routing is pending.

The passage doors read existing practice prerequisites. On reload, use the same profile GUID and reopen an eligible door by interacting. The normal opening, staging map, village routes, and campaign co-op admission retain their existing entry points. The blockout does not stand in for the approved background-specific dungeon fall.

## Entity mechanisms

| Binding | Physical lesson |
| --- | --- |
| Unbound Void | Cast Gravitational Pull on the loose stone. It must be clear of its resting place before the mechanism opens the passage. |
| Withered King | Hold Raise the Dead near the remains to raise a servant. Lead the living servant to the passage and use the mechanism while it is within reach. |
| Crimson Sovereign | Lose health at the drain and hit the target with Blood Lance to recover health through Forbidden Vitality. Activate the mechanism to form the provisional blood span across the trench. |

The lesson is a gameplay blockout. The Crimson span reuses the starter vitality proof and a static blood proxy. The Withered passage uses the existing summon near remains. Completed trial saves let the mechanism be reopened after a restart. Entry spells, balance, school access, permanent binding, and staging-only fixtures retain their own behaviour.

## Defeat and retry

At zero health in the first dungeon, the player respawns at the dungeon entrance, even after reaching a later save point. The retry reloads the current slot and rebuilds the room, so health and mana start full and the previous fight resets. The character's permanent binding and saved lesson or victory flags are restored. Actions performed since the last save can be repeated. This is the standalone first-dungeon rule; broader difficulty penalties remain open.

## Verification

Author the standalone map with the Unreal Python commandlet and `Scripts/CreateDungeonBlockout.py`. The script copies staging as a template into the development folder and applies only blockout changes to the copy. Use `WarlockStory.DungeonBlockout.Doors` for physical collision before and after progression. Run the tutorial route tests against the blockout using distinct isolated profile GUIDs. Use one separate GUID for `WarlockStory.PracticeBeast.Victory`, `WarlockStory.PracticeEscape.Traverse`, and `WarlockStory.PracticeEscape.Reload` in that order.

Run `WarlockStory.Opening.ChapterRehearsal` in standalone from the default map with `-WarlockChapterRehearsal` and a fresh `-WarlockCampaignTestRun=<GUID>`. It verifies the real travel, a nondefault slot, the selected entity, saved practice progress, and starter spells without prompting for a second setup.

Run `WarlockStory.DungeonLessons.Void`, `.Withered`, and `.Crimson` in separate standalone blockout processes. Each requires a real starter action, interacts with the mechanism from the player view, tests the trench before and after bridge collision, crosses to the far-side exit, and reads the saved lesson completion.

Run `WarlockStory.DungeonCheckpoint.BeastDefeat` with a fresh isolated profile on the standalone blockout. The test saves the lesson, starts the actual beast and lets it defeat the player. It verifies arrival at the entrance with full resources, retention of saved progress, rollback of an unsaved test flag, and the ability to start a fresh beast encounter.

`WarlockStory.PracticeEscape.Reload` also focuses and opens the surface gate and uses normal character movement to reach the exterior landing after an escape save reload. The escape milestone still saves inside the passage, before the surface gate.
