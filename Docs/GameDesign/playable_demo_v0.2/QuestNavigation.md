# v0.2 — minimap and introductory quest navigation

## Latest v0.2.3 owner feedback

Owner requests [v0.2.3 cinematic, audio, world map and Accursed robes refinements](PresentationAndWorldMap023.md): believable collapse/fall, revised first encounter storyboard, organic Sanguine Drain rush, full-screen world map with persistent discovery fog, guaranteed large-hood robes after first boss for both bonds. Implement now, preserve current gameplay and exploration. Full world map supersedes earlier deferred-map scope; robes supplement existing boss reward, not a new progression gate. Wider v0.3 gate remains.

Owner playtest feedback: "need a minimap too, also the intro quest is a little janky we need some actual quest points so you understand what needs to be done". Implement now as part of the active v0.2 correction pass, not v0.3 expansion. The new minimap requirement supersedes prior no-permanent-minimap guidance (including archived REQ-11 and provisional v0.3 guidance). Preserve compatible HUD configurability, camera, gameplay, existing story and authoritative progression.

## Minimap
Default proposal: compact circular north-up map, upper-right, player-centred with facing arrow and region/area label. Show nearby navigable terrain, paths, explored rooms and connections, relevant quest NPCs/objects/destinations, known entrances/exits. Conceal undiscovered dungeon geometry and optional secrets; reveal explored areas through actual player traversal, persist consistently with campaign snapshot, do not reveal enemies through walls or all future quest locations. Offscreen active objective indicator should indicate a reachable next waypoint rather than a straight line through sealed doors. Use authored map geometry/metadata or efficient cached representation; avoid a second expensive realtime scene render by default. Correct world-to-map transform, scale, orientation and floor selection; handle verticality and map travel. Maintain legibility at both zoom limits and 3440x1440 plus scalable layouts. Gothic original presentation, distinct icons/shapes/text not colour alone, configurable visibility, readable contrast; no map interaction leaking into movement/casts. The full-screen world map is now explicitly authorised by v0.2.3; share discovery state with minimap. No unrelated exploration systems required. Default choices are reversible implementation guidance.

## Intro quest flow
Use existing Opening02 story and DemoJourney progression; make the objective tracker, world-space markers, contextual prompts, completion feedback and compact journal/readback derive from validated campaign milestones. Do not create a competing quest state machine or change story gates. Each objective has a stable ID, title, concise action, target or reachable waypoint, prerequisite and actual completion condition. Update automatically after confirmed transition; preserve active objective on reload, death retry, cinematic interruption, travel and manual snapshot restoration. Hide completed markers, do not award duplicate XP/loot or unlock spells early. Distinguish optional exploration from required progression; keep optional rooms discoverable without revealing hidden loot. Allow tutorial hint dismissal without hiding essential objective by accident; separate configurable tracker visibility. World markers should be restrained and legible, indicate interaction key in range and point to actual interactable target. Suppress intrusive markers during cinematic locks and resume after control returns. No debug labels, unexplained E triggers or invisible required destinations. A player should be able to complete the route without documentation.

| Working quest title | Active objective / actual target |
|---|---|
| A Sack of Rye | Collect grain at byre |
| A Sack of Rye | Speak to neighbour at well |
| A Sack of Rye | Walk together along mill path; mark reachable escort destination, show wait cue if companion behind |
| An Unexpected Threat | Scripted ambush; narrative status only, no fake playable combat or deliberate casting |
| Into the Unknown | Flee to old stone arch; playable flight then scripted fall |
| A Voice in the Dark | Follow whisper out of breach to whisper chamber |
| A Voice in the Dark | Interact with whisper to learn Void Bolt |
| Escape the Crypt | Defeat first creature with starter |
| Escape the Crypt | Reach ritual hall and strike violet seal with Void Bolt |
| Escape the Crypt | Clear funeral gallery guardians |
| Escape the Crypt | Reach Vigil, interact to begin single-phase corrupted stag fight and defeat it |
| Escape the Crypt | Claim guaranteed conduit once; preserve unclaimed entitlement on reload |
| Escape the Crypt | Follow accessible exit passage to surface; no new requirement to claim reward if existing escape contract permits leaving it unclaimed |
| A Light in the Distance | Follow road from crypt to provisional settlement |
| A Light in the Distance | Speak to resident; complete introduction |

Titles and exact wording provisional, retain authored dialogue, protected lore and existing mechanics. No new boss, spell, faction or post-settlement quest. Existing optional ossuary/vault remain optional. Quest objective progress must reflect real events, not simply proximity if a fight, interaction or seal impact is required.

## Acceptance
Fresh packaged manual playthrough from character creation to resident with no guide: demonstrate visible current goal, correct marker and completion feedback at every playable step, correct interaction/cast instructions, no orphan markers or misleading waypoint behind locked gate. Test alternate path, escort delay, missed seal shot, optional rooms, boss death/retry, unclaimed reward reload, manual save and quit/reload, map travel and completed route. Test minimap rotation/position/scale, fog/exploration persistence, vertical exit, hidden secrets, HUD hide/settings, UI mouse capture and held movement. Verify automated route/recovery/practice regressions, actual rendered captures at gameplay resolution and performance impact. Preserve prior builds and profiles. Document tests and limitations; owner review remains required. No broader v0.3 implementation approval.
