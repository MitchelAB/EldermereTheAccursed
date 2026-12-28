## Stage 0 · Baseline

Verified a local Git bundle by restoring it into a bare repository, checking both commit IDs and running a full integrity check. Compared 1,183 local copies by hash, including save and configuration files. Editor built with only EldermereTheAccursed in the module manifest. Game, floor dependencies, map reopen and cook passed. Headless standalone and packaged smoke checks passed. Rendered package loaded the map and exited successfully after a slow first shutdown.

No campaign or network changes.

## Stage 1 · Walk and see

The stone courtyard, passage, steps and ramp use a dynamic navigation mesh. Click the floor to walk, scroll to zoom and press Space to dodge towards the pointer. The character is a temporary UE template rig. The first path test uncovered an issue entering the east court. Walk5 passed after refreshing the map navigation cache. Reverse traversal, viewport picking, dodge gates, wall collision, obstruction counts and near/far roof checks passed.

## Stage 2 · Cast in motion

The range has four standard slots and a locked ultimate. Use Tab to open the grimoire. Click a lower slot and then an available spell to move or swap it. Select a key in the right column and press a new key or mouse button. Duplicate assignments swap. Left click, zoom, dodge, the development controls and menu keys stay reserved.

Cast1 passed the moving instant, charged, sustained and ritual timing fixtures. Also passed target eligibility, out-of-range and wall rejection, cancellation, movement recovery, swap cooldown, input blocking and resource checks. CastRestart read the mouse and keyboard bindings back from disk. These fixtures test timing and target selection, not gameplay effects.

## Stage 3 · Practice range

For the combined Valemere package use the [direct launch command](../README.md#launch). For the standalone range build, start **Scripts/Play.cmd** (native) or **Scripts/Play75.cmd** (75% TSR). Use the staged Windows Development build in this worktree. No editor or Blender window is required. Exit with Alt+F4. Both launchers use the dedicated Saved/SoloRange preferences folder. Each run starts at the practice gate with no campaign progression.

| Practice profile | Default right mouse | 1 | 2 | Passive |
| --- | --- | --- | --- | --- |
| F1 · Unbound Void | Void Bolt | Gravitational Pull | Soul Strike | Void Hunger |
| F2 · Withered King | Raise the Dead | Shadow Lash | Soul Strike | Death's Servant |
| F3 · Crimson Sovereign | Blood Lance | Soul Strike | Empty | Forbidden Vitality |

Click the floor to move. Scroll to zoom. Space dodges toward the cursor. Fire directional spells past the target. Point at a live target for Soul Strike, or a beast or loose stone for Pull. Aim Raise at a clear patch of floor or fallen beast. Two ordinary servants or one stronger resurrection fit the provisional capacity. A defeated training dummy resets and leaves no body.

Use **Tab** to swap an eligible spell into any of four slots. The fourth starts empty. Campaign discovery, slot unlocks and ultimates are outside this range. Escape cancels a cast or closes the grimoire.

**F4** steps corruption by 25 points, visible on the character and in the grimoire. **F5** restores resources and cooldowns. **F6** calls a beast. **F7** dismisses servants. **F8** resets the court. **F9** toggles invulnerability, **F10** overhead bars and **F11** damage numbers. Profile switching resets the encounter. These controls are exclusive to the prototype.

## Measured Windows performance

Packaged Development game, 3440 × 1440, Ryzen 7 5700X and RTX 5060. Both runs used TSR anti-aliasing (method 4) and the same test near the gate, starting with two servants and several beasts. Each recorded 23 spell releases across warm-up and measurement. VSync, dynamic resolution, motion blur, sound and screenshot capture were off. After five seconds of warm-up, the test recorded elapsed wall time between game ticks.

| Render scale | Average FPS | Mean ms | Median ms | 95th ms | 99th ms | Worst ms | Over 16.67 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Native 100% | 81.86 | 12.22 | 12.25 | 14.50 | 15.64 | 17.94 | 5 of 1,638 |
| TSR 75% | 113.88 | 8.78 | 8.78 | 10.84 | 11.53 | 17.51 | 1 of 2,278 |

Both averages clear 60 FPS here. Native is the recommended first test for image quality. Reducing resolution saved 3.44 ms per frame on average, suggesting a substantial rendering cost. These are two short offscreen trials, not measurements of display latency, a frame-rate guarantee or a full-world estimate. First-load shader pipeline stalls are outside the sample. The original WindowsNative and WindowsTSR logs stay local.

## Verification and limits

WindowsBonds, WindowsTraverse and WindowsCast passed in the staged executable. WindowsRestart reported the expected mouse and keyboard assignments after restarting. The checks use simulated actions, ray projection and real world movement, collisions and effects. Physical mouse feel, key handling in a focused desktop window and subjective animation quality still need a human playtest.

The full-body mannequin, gesture, greybox architecture, test props, temporary servant gait and effect timing remain prototype quality. Loose stones use approximate spherical collision. Combatants can still crowd a doorway. The short-range Shadow Lash uses a temporary stretched effect. Overhead bars and damage numbers can be toggled. There are no advanced spell unlocks, inventory, campaign saves, authored progression or multiplayer in this build.

**Open decisions** include final visual quality, costs, power, corruption thresholds, summon capacity, corpse eligibility and binding defaults. None is required to play this build. Development stops here at Stage 3.

## Escape and combat animation update

Escape pauses or resumes normal play. If a cast or panel is active, Escape cancels or backs out first. Use the mouse or arrow keys and Enter to select Resume, Options, Reset practice court or Quit to desktop. Options switches between 75% and 100% TSR, toggles health bars and damage numbers, and links to key bindings. The control and animation regression passed in the packaged build. The earlier performance figures predate these changes.
