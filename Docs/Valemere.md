## Valemere · packaged exploration guide

**Launch** from the Scripts folder. Double-click `Explore Valemere.cmd` for native rendering or `Explore Valemere 75.cmd` for 75% TSR. Both open a borderless game at the desktop resolution, targeting 3440 × 1440. See the [review guide](../README.md) to open the combat range from this package. `Play.cmd` needs its own range build. Quit with Escape and Quit to desktop, then confirm.

Original developmental scene. Follow the winding path between the five timber buildings, head up the road through the ruined arch and climb to the closed crypt entrance. Explore the woodland spur behind the hall and return to the clearing for spells. This location does not establish a campaign village. The buildings and crypt are exterior studies.

Walk by left-clicking exposed ground. Scroll for zoom, Space for dodge, Tab for spells and Escape for pause. F1–F3 switch practice profiles. The study begins without enemies. Press F6 in the clearing to call a beast or F8 to return to the starting path. A separate practice profile keeps original saves untouched.

### What to look for

* At the crossroads, zoom in on the shingled roofs and amber windows, then pull back to check whether the road still reads against the grass.
* Take the narrower path between the houses into the woods. Watch the character as foreground branches and rooflines fade.
* Follow the lamp posts uphill through the broken arch to the crypt. The entrance marks the end of the walk. Return down the same slope to the clearing.

The walkable area sits inside an approximately 81 × 57 m boundary. A half-metre terrain grid extends over 152 × 130 m including the distant slopes. Irregular cobbles sit above continuous ground collision. The first pass had a blocked woodland path. The second opened it and lined up the ruined arch. The third moved trees clear of roofs, replaced flat moss caps with fractured outcrops, raised the distant slopes and kept the crypt visible from the front.

The latest pass adds loft windows, hanging vines, firewood racks, roof caps, ironwork and new entrance paving. Leaf drifts follow the slope of the road. Moisture changes the transition between mud, grass and worn stone. The reference image stays outside the game. The comparison below uses two real Unreal captures from the same stop.

### Windows build and route

The UE 5.9 Windows Development editor and game compiled. The two-map cook and package passed. All three packaged walks reached 21 stops from the crossroads through the woods and ruins to the crypt and back, with around 7 m of vertical travel between low and high points. The screenshot pass exercised both zoom limits (8 m and 21.5 m). The gallery contains 16 actual 3440 × 1440 Unreal views, including the lead image.

### Measured performance

Windows 11 · Ryzen 7 5700X · RTX 5060 · D3D12 · 3440 × 1440 output · TSR · scalability level 3. All timing columns are milliseconds. Both averages exceeded 60 FPS. At native resolution 36 frames (1.56%) exceeded the 16.67 ms budget. The 75% run stayed inside it.

| Rendering | Average FPS | Mean | Median | P95 | P99 | Worst | Frames over 16.67 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Native · 3440 × 1440 | 71.39 | 14.01 | 14.08 | 16.07 | 16.90 | 27.13 | 36 of 2,303 |
| 75% · 2580 × 1080 | 96.91 | 10.32 | 10.33 | 12.52 | 13.39 | 16.42 | 0 of 3,114 |

The native run took 32.26 measured seconds and the reduced scale run took 32.13. These offscreen game-frame intervals exclude startup and the first two stops. Screenshot capture, audio, dynamic resolution, VSync and motion blur were disabled. Internal dimensions are calculated from the logged scale. The interactive launchers cap at 120 FPS. Window presentation, combat load and worst-case regional performance are outside this measurement.

The previous pass averaged 86.98 FPS at native and 122.98 at 75%. These separate runs do not isolate the cause of the slowdown. The frame-time increase spans the route, including the woods. An optional shader experiment reduces repeated distance calculations and avoids evaluating some material noise on unrelated surfaces. Both variants compiled in the offline Windows shader compiler. The experiment is outside this package and requires a quiet-machine Unreal comparison before adoption.

### Review notes

* The mannequin has low contrast on some paving. The angular rock cuts, repeated cottages, fine vegetation and simplified contact shadows are temporary. Whole trees and buildings can fade earlier than necessary because the camera uses bounding boxes. Glowing window outlines can remain visible through the dithered wall at near zoom. The steps at the crypt and cottage porches are visual detail over simplified collision.
* The trail is a compact test loop with a closed crypt and exterior buildings. Perimeter barriers limit free exploration. The tested path does not cover every possible ground click. Only the separate range starts with enemies and movable practice stones.
* Review the settlement at both zoom limits, the woodland path, warm windows and crypt approach before expanding this style. The six practice spells remain available. The current resource and introductory designs on main are separate from this test kit. Campaign, multiplayer, automatic dungeon creation and Stage 7 remain outside this work.

### Controls and regression

The same Windows package passed the courtyard's pause, attack, traversal, casting and three-bond checks. Escape backs out of a panel or interrupts a cast first, then pauses normal gameplay. Use Options to change render scale or hide health bars and damage text. The pause test recorded no simulation advance over 0.45 seconds. The casting hand travelled 89.4 cm and recovered. The beast's strike reached contact at 0.41 seconds and continued into recovery at 0.87 seconds. These timing and pose checks do not establish final animation quality.

### Roadside study

The fresh two-map build includes the following details. Look for the loaded cart near the casks, the timber waypost where the paths split and the broken wheel beside the ruin. Inspect the exposed banks on the climb and the roots and ferns along the woodland spur. The site plan in the local report uses the measured route. The new props are scenery. The headless walk confirms route access only. New rendered views and performance measurements are pending.

### Crypt and cottage workyards

Look under the eaves of the byre west of the handcart for the rain tub. Follow the wall of the byre beyond the hall to find the chopping block and woodpile. These are static scenery. Walk up past the arch and try the nine steps to the closed crypt door. Check the character's feet on the slope and the camera fade at both zoom limits. The original walk turns around below the steps. The optional detail walk climbs and descends them.

### Village well and southern cottage

From the starting track, turn southwest toward the shingled cottage. The woven hurdle now borders the path to the closed door. Return through the crossroads and circle the roofed well beside the crooked lantern. The windlass and lantern are scenery. The optional 29-stop walk checks this loop before travelling to the crypt and back.
