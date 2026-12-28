# Known issues

- The installed MSVC 14.52 toolset is newer than UnrealBuildTool's preferred versions. Epic recommends adding the 14.50 LTSC C++ component to Visual Studio 2026 18.10 or later.
- The engine's bundled Fab plugin emitted a warning about an undeclared ToolsetRegistry dependency during the build.
- Sprint has saved-move prediction and is checked on loopback. Validation under simulated or real network latency remains pending.
- The standalone first dungeon respawns the player at its entrance. Other development maps retain their original zero-health behaviour. Production difficulty penalties and other-map recovery remain open.
- The loopback Movement Gym and the synthetic co-op admission fixture use development maps. Private session discovery, save-backed admission, and final campaign compatibility remain pending.
- Input rebinding has a Blueprint API and local profile storage. A dedicated controls screen, hold/toggle options and raw mouse-look binding controls are pending. Sound and graphics panels exist.
- Dodge uses server-authoritative movement and has no local prediction, animation, or invulnerability. Its numbers are provisional.
- The remote body is a collision-free primitive placeholder. Local casting hand studies exist. A finished animated full body and production arms remain pending.
- The test enemy needs navigation coverage on any new map. Final enemy animation, health regeneration, advanced spell targeting, and production spell effects remain pending.
- The Withered King's arena minion uses a static Blender model and a retaliation rule for test enemies. Authored animation, production enemy threat handling, and campaign summon mechanics remain pending.
- Fixture Gravity holds and throws one arena stone. The six schools have prototype Niagara visuals. General-purpose Gravity manipulation, campaign ultimate progression and final VFX accessibility and scalability tuning remain pending.
- Entity access rules run in equip and cast paths. The staging creator and campaign saves support permanent binding. Production character creation, broader learning and equipment grants, story corruption consequences, and authored entity introductions remain pending.
- The campaign saves one starter selection. Full multi-slot loadouts, progression unlocks, packaging and high-latency checks remain pending.

- The arena spellbook uses provisional targeting and balance. The two forms use Niagara overlays without full body transformations. The rehearsal ranged strikes still use traces and cosmetic projectiles. The arena-only Void Bolt and Blood Lance use travelling collision projectiles. The summons still use static meshes.
- The four practice FBXs imported with a smoothing-group warning. The models remain editable in Blender and the Unreal import completed.

- The isolated World Partition probe covers intra-map cell activation and unload. Representative regional terrain, co-op travel, persistence, and the three gateway animations are pending. Cross-region party policy remains open.

- Conduit inventory is a staging foundation. The menu uses a simple owned-item selector, with one conduit slot and a provisional 16-item capacity. Physical hand presentation, inventory grid/icons, trade and loot provenance, and final rune and equipment progression are open. Moving a spell in the loadout is still session-local even when its source conduit is saved.

- The village route records escape and eligibility locally. Live private sessions and save-backed admission remain pending. The existing admission fixture uses synthetic profiles.
- The [Religions and Factions requirements](ReligionsAndFactions.md) are integrated in the project docs. NPC recognition, hidden reputation, incident persistence and faction reactions still need runtime implementation.
- Campaign Setup previews the current prototype body and abstract entity portraits. The character render still has a dim silhouette in the standalone capture. Appearance customization, final character art and production opening audio remain pending.
- The [Stage 6 magic package](MagicSystem.md) has six introductory campaign spells. Full progression, corruption variants, persistent spellbook discoveries, conventional NPC combat and fusion gameplay require separate acceptance.

## 2026-12-27 · Introductory campaign correction

The static portrait replaces the temporary rotating mannequin. No rigged character preview, authored hand animation, or final creature art yet. The dungeon remains a development environment with provisional signage, modular repeats, station proxies and simplified lighting. The opening is a real-time set study. Review normal gameplay framing before expanding its art direction.

Starter tuning, tagged remains and spectral susceptibility are provisional. Full per-entity effects, corruption risks, advanced progression, spellbook acquisition, NPC magic and fusions are incomplete. Gravity costs vary with mass while the menu shows the base value. No new network or performance sign-off.

## Single-player demo · 2026-12-27

The preview requires the local Unreal 5.9 editor build. An existing no-class spawn warning is logged on the pawnless opening map. The cinematic uses a small repeated modular set. The fire and atmospheric layers use projected sprites, and the summon uses a static mesh with minor intersections. The portrait, hands, enemies, audio and animation are incomplete. Earlier arena abilities are separate experiments. Campaign progression beyond the surface, village routing and later spells are outside this demo. See [MagicSystem.md](MagicSystem.md) for unimplemented design requirements.

## Tarn study

The water is an opaque, non-colliding visual plane. The island and far slopes are scenery tests, with no navigation, swimming or authored destination. The new fracture and weathering textures share the test kit's original UVs. Large scaled rocks, cliff outlines and repeated silhouettes still need art review. The outdoor skeleton follows with rigid articulated parts and terrain probes. It has no navigation mesh or combat decisions. Check shoulder joins, foot sliding and cloth clipping. The outdoor dummy and stones exercise only the new spell studies. The other school previews still need individual casting behaviour. Older benchmark views intentionally retain the original side studies.
Review TarnLake.png for smooth distant cliff walls and outcrops that appear poorly anchored. Check mesh contact along steep slopes and improve the island footing before extending this dressing approach.

TarnCliffs adds embedded rock masses and an island apron. Some repeated columns still read as geometric from the road. Reflections depend on Lumen settings and viewing angle. The updated skeleton uses rigid pieces with procedural motion. Cloth deformation, natural elbow bends, attack animations, full combat reactions and network animation validation remain open.


## Tarn Adventure playtest, 2026-12-27

Standalone prototype only. The beast still uses a rigid proxy and direct steering can snag on architecture. The firs are decorative with angular sprays. Bone Spear uses a placeholder shaft. Projectile visuals are approximate and the HUD shows the selected wheel spell when firing the separate spear. Physical keys, death/restart, sustained performance, sound and multiplayer were not independently validated. The standalone log warns about editor HLOD builder imports. Distant HLODs have not been validated.


## Tarn beast playtest, 2026-12-27

All three trail enemies share the same silhouette and attack. Playback switches clips directly. Steep ground, close camera clipping, interrupted attacks and the provisional timings need human review. The previous rigid beast remains available as fallback and in separate fixtures.

## Awakening rehearsal

The dusk watch is a short non-canon substitute for the village route. The hooded stand-in moves along a scripted path without a bespoke combat animation. A save before the fall restarts this short scene. An existing character with tutorial progress goes straight to the dungeon. Use an empty slot for the complete introduction.

## Tarn outdoor mix

The lake blend follows an approximate basin and can include elevated ground. Ambient balance and loop seams still need listening review. Fir collision approximates the lower trunk only. Existing oaks are unchanged.

## Tarn bank coverage

The first stair study covered the centre line. The later shore study also tested east and west routes. The water plane has no swimming gameplay and the two demo maps now use a temporary dry-ground return for deep falls. The return stairs are dark in shadow. The standalone trail log also reports HLOD builder settings class warnings during startup. No HLOD rebuild or packaged verification was performed.


## Village preview

The village variants share a short path and work interaction. The temporary masked companion and robber use rigid transforms without walking, facial or death animation. Player appearance is represented in first person. The lighting, supernatural burst, raised foundations, wetland crossing and fall need further staging. Map edges are visible from the air. Village building locations, dimensions, dialogue and choreography remain provisional. The standalone character background framework v1.4 was unavailable locally. The approved routing handover supplies the seven profession assignments.

The dungeon currently reuses L_DungeonBlockout for all three routes. The target, interactables, boss proxies, bright flat test surfaces and some floating labels still expose the practice layout. No route-specific environment or finished creature animation is implied. The escape marker indicates eligibility only. Private hosting, packaging, network checks, sound review and a full three-boss playthrough remain outstanding. The dressing commandlet logged a missing RecastNavMesh warning. The guided escort uses authored points. The standalone test did not rely on crowd navigation.


## Village visual pass and verification

The detailed scenes missed 60 FPS in all four samples. Reducing foliage did not demonstrate recovery. Capture CPU and GPU frame times and isolate masked foliage, lighting and overdraw before more changes.


## Character and enemy studies

The village cast uses hooded faces with no facial performance. The rigid sections can overlap at the shoulders and hips. Planted foot height assumes the flat rehearsal lane. Threat gestures and falls are provisional. The stag reads more clearly with the new light, but the antlers leave the frame at melee distance. It still slides without independent leg or neck animation. Its visual antlers and muzzle extend beyond the existing hit capsule. Ram and spider meshes remain earlier proxies. Direct movement works in the open chamber and cannot navigate around complex blockers. The target's visible discs and ropes retain the existing gameplay hit volume. Production environments will need navigation, animation and collision review.


## Chapter visual follow-up

Supersedes the previous note about rigid stag motion. Only the stag has a skeletal rig among these three studies. Ram and spider remain rigid. Ground contact assumes a level surface. The creature meshes retain the original capsule, so horns and spider legs can still intersect surroundings or the camera. The old floating HP text can overlap antlers. Hooded faces have no eye motion, facial animation or dialogue. The first-person screenshot shows the fonts at the edges of the frame. A full interaction pass for both stations remains outstanding. The 51.4 FPS standalone robbery sample is below the 60 FPS goal. No packaged or multiplayer checks for this local pass.


## Current creature and character limitations

Supersedes earlier rigid ram and spider reports. The three creatures now have independently posed legs, but the capsule remains smaller than the longest visible features. The new poses are flat-ground studies and can slide during turns or transitions. Spider claws have up to 3 mm of authored sole variation. The armatures and Blender reference loops use the same joint layout and related procedural curves as runtime. The Blender clips are not gameplay recordings. The traveller heads have blinking and a guide glance, with no facial capture, lip-sync or dialogue acting. The paired lids and face materials need a close moving-camera review. Standalone acceptance only for this pass.


### Chapter spacing review

The standing approach tests do not cover walking into the enemy, crouch, slopes or a moving target crossing the attack line. The spider's face sits low in the frame. Horn highlights on the ram wash out under the current light. Face detail switching and eyelid clearance still need close inspection in motion. The standalone editor automation runs are functional checks, with no representative FPS benchmark or multiplayer coverage in this pass.


### Creature surface and footing limits

Uneven support is verified on a single static step at rest for each creature. Foot rotation to slopes, moving platforms, extreme stair heights and sustained running on irregular ground remain unverified. The close spider view still crops the fangs when aiming at capsule centre. Its first approach screenshot showed a grey surface before the chitin appeared at contact. Check cold-start material readiness. Horn ridges are visible but still catch bright highlights. The Blender sleeve checks exclude arbitrary player-driven gaze angles.


### First Passage preview

The castle and distant scenery are visual proxies. The bounded outdoor area is a small test of the transition into daylight. Regional travel, production collision and final destination placement remain open. The two gallery guards use provisional visuals and AI. The fall is a scripted local effect. Check wet decking and dry road variants separately. Chapter screenshot automation skips the fight for framing and can show an outstanding lesson prompt outdoors.


### Village cast

MH_VillagerWool failed the editor assembly readiness check because it has no face rig. Full assembly also requires high-resolution texture sources. The escort and attacker use separate neutral meshes with procedural gaze, lid, jaw and brow motion. Grooms, dialogue expressions, eyelid contact from oblique angles and interaction with the cape during the knife swing still need refinement. Neither has a complete facial rig.


### Rendered verification

Two 1080p checks and a 720p check could not sustain the 10 FPS automation startup threshold during heavy GPU use. The 540p functional check and separate pose captures succeeded. Repeat at native resolution when the GPU is free. No project quality defaults were changed.


### Gallery review

Review guard arm reach, planted feet during turns, folded pose clearance, enemy versus summoned skeleton recognition and brightness through the gallery on a rendered run. The articulated Ossuary mesh is a provisional reuse. The chapter controller creates these guards for standalone play. Network presentation and performance of this scene remain unverified.


### Continuous walk review

The second guard's silhouette is difficult to read against the unlit side of the gallery. The servant follows a bounded trail on the passage map and may need additional recovery for long separations. The test covers the Withered King farmer from dungeon spawn. It excludes the preceding village, manual input mapping, co-op, and reloading the outdoor spawn.


### 3440 × 1440 review

The left HUD occupies a small area at the display edge. The stag shot exposes a stretched-looking floor patch at the right side. Review UI scaling and floor mapping before wider acceptance. Menus, cinematics, physical display presentation and extended exterior performance were outside the passage test.


### First Passage changes awaiting playtest

Recheck the new HUD and spellbook at 1280 x 720 and 3440 x 1440 with long rebound key names. Check the second guard against the adjusted light and the floor UVs near the stag. Verify the font interaction and projectile path on the Blood route, stone clearance on the Void route, the servant on the King route and reloading the saved meadow. The underlying map asset still has the earlier light position until rebuilt. The runtime correction targets that original placement. No new rendered, frame-time or network results in this pass.


### Village dungeon studies

The three First Passage environments reuse the same floor plan and progression. Their differences are visual and do not include separate puzzles or new traversal physics. Flooding is cosmetic. Recheck the limits of the boarded path, dark corners, truss contacts and the stretched detail near the beast altar on the physical display. The rehearsal does not establish final art, attack tuning, network behaviour or production performance. The Blender proof uses a simplified shell and lighting. Use the Unreal captures for actual presentation.
