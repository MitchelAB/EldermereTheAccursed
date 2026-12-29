# Prototype asset register

## Crossing • original local sources

- Scripts/CrossingKit.py generated Assets/Crossing/Crossing.blend, Kit.json and nine FBX meshes using headless Blender 5.3.1. Wain, Bills, Produce, Firewood, Root, Rush, Shelf, Snag and Shrine. Scripts/CrossingImport.py imported nine SM_* assets to Content/Marches, using existing M_Pigment and checking bounds. Decorative dressing uses the existing terrain collision. Scripts/ValeBeyond.py regenerates M_Moor and M_Flow. The internal reference is excluded.
- Scripts/CrossingIcons.py generates 18 original raster emblems with a fixed seed using Python, Pillow and NumPy. Content/Vellum keys are Pulse, Lance, Hunger, Vitality, Hood, Ring, XP, Talent, Errand, Skirmish, Crossing, Shop, Relic, Steps, Corruption, Hearth, Hammer and Clue. Existing Vellum textures still supply the shared framing, consumables, currency, starter spells and rune. All generated locally, no external icon pack.
- Crossing.cpp generates filtered wind and river wash at runtime. The characters and beasts reuse existing rig, animations and costumes with their prior provenance. No new paid or third-party art.

### Demo v0.2.3

Original runtime meshes in Mantle.cpp and ArchBreak.cpp reuse the project costume, stone and terrain materials. SM_Fold and SM_Cartway have CPU access enabled for the local break. The historical narration is unchanged. New liquid and contact audio uses procedural game code. Scripts/Reel023.py uses Blender to assemble local review footage. See [credits and limitations](Playtest023.md).

## v0.2.2 · Valemere crossings and the Crimson Sovereign

- Original [MarchKit.py](../Scripts/MarchKit.py) kit, authored with the project's metre-scale Valemere mesh functions. Editable [MarchKit.blend](../Assets/Marches/MarchKit.blend) and FBX exports in the same directory. The Span pivot is the centre of the walking surface, the Watch pivot is ground level. UV0 carries the project swatches and UV1 carries brush coordinates. Blender 5.3.1 exports and [MarchImport.py](../Scripts/MarchImport.py) imports produced SM_Span and SM_Watch in /Game/Marches. Simple gameplay hulls are separate from the visible timber, stone and iron.
- Original M_Moor and M_Flow from [ValeBeyond.py](../Scripts/ValeBeyond.py) reuse the study's position-based paint with extended road curves and an opaque rippled water surface. The shader editing command requires AllowCommandletRendering. Original buildings, ruin, conifers, bare trees, brambles and verge meshes come from /Game/Valemere. No reference pixels are included.
- [DrainIcon.py](../Scripts/DrainIcon.py) generates Content/Vellum/Drain.png. [BloodFlow](BloodFlow.md) describes the original runtime strands and character pose. The procedural heartbeat and breath mix in JourneyDrain.cpp is synthesised locally. The seal uses existing project and engine geometry. No external art, speech or paid tools were acquired.

## v0.2.1 · Navigation and motion

The seven audio files under Assets/TitleAtmosphere and Content/WarlockStory/Campaign/Opening are unchanged copies from archive/first-person at baed84a8920b0d2df394eca23cc3c3681b7e2a3f. All Git blob hashes matched before packaging. The archive registry credits the owner's ChatGPT Sound selection A, Hearth / The Old Storyteller. BlackDawn-Hearth.wav is the original 21-second edit. A_DawnVoice0, A_DawnVoice1 and A_DawnVoice2 are the seven-second stereo 48 kHz PCM sources and corresponding Unreal Sound Waves. Only the Unreal assets are cooked. Microsoft George reference files were excluded. No voice was newly generated.

[Motion02](Motion02.md) records the new original skeletal tracks. Compass, pin, trail, horizontal gauge fills and rune are original code-drawn shapes. The journal and minimap reuse the original quill, hide, rim and typography below. The earlier orb images are retained for provenance and unused by the active HUD.

## v0.2 UI · 28 December 2026

- **Original project artwork** by Codex. [Vellum.py](../Scripts/Vellum.py) draws the 20 PNGs in [Content/Vellum](../Content/Vellum) from mathematical forms, layered noise, brush strokes and simulated stamped metal. These include the life, mana and empty orbs, brass rings, corner pieces, hide, seal, rules, sockets, two spell icons, supplies, equipment, dodge, inventory, lock, coin, quill and stag. No screenshot tracing, copied game layout or imported icon set. Editable procedural source is included. Regeneration used Python 3.13, NumPy 2.3.4 and Pillow 13.0.0. Authoring dependencies stay out of the shipped game.
- **Cinzel** by the Cinzel Project Authors, copyright 2020. Unmodified [Google Fonts distribution](https://github.com/google/fonts/tree/main/ofl/cinzel) variable font Cinzel[wght].ttf stored as Cinzel.ttf under the [SIL Open Font License 1.1](../Content/Vellum/OFL.txt). Font and copyright notice stage together in Unreal's filesystem. SHA-256 `F4D83D34D1F6C741193E4ACF4B3DFF9531E5A67B6AA65228D00A7DB72A4E0F34`.
- **Body text** uses the existing UE 5.9 Slate default font through CoreStyle under the local engine terms. No engine font files copied into source control. No additional external art, paid dependencies or telemetry.

## v0.2 opening · 28 December 2026

| Authorship and rights | Editable source | Runtime use |
|---|---|---|
| Original Codex project artwork, no external packs | [Briarhaven.blend](../Assets/Crypt02/Briarhaven.blend), [builder](../Scripts/CryptKit.py), FBX and Kit.json beside source | 19 pieces under /Game/Crypt02. Chamfered paving, coursed walls, broken supports, piers, arch, seal, grille, pall, niches, memorials, rubble, inset rings, roots, lanterns and steps. [Hand-authored plan](../Scripts/CryptMap.py) places them in L_BriarhavenCrypt. |
| Original Codex project artwork | [Wayside.blend](../Assets/Road02/Wayside.blend), [builder](../Scripts/Road02.py), FBX and Kit.json beside source | Six /Game/Road02 pieces for grain, market, collapse and the rock cutaway. Both kits use the existing project Valemere mesh helpers and M_Pigment surface shader. No external photo textures. |
| Original Codex project costumes, bespoke creature anatomy and animation | [People records](People02.md) and [stag and Tarn records](Stag02.md) | 60 articulated costume sections in four roles, shared wear shader, two creature meshes and dedicated stag clips. Epic's locally installed template supplies the hidden human animation driver. The body remains visible only in legacy practice. |

For re-authoring run Blender 5.3 in background with `--python-exit-code 1 -P Scripts/CryptKit.py` then `Scripts/Road02.py` in a separate invocation. Use UE Python on Scripts/Road02Import.py before Scripts/CryptMap.py, with PythonScriptPlugin and EditorScriptingUtilities enabled. This rebuilds the generated map and replaces its tagged actors. Copy manual edits to the source plan first. No regeneration needed for play.

The original Valemere landscape, building set, foliage, Tarn motion, Niagara and Cinder material continue under their existing project provenance. The new bolt uses that material with attached tapered trails. Engine primitive geometry is limited to effects and hidden collision in the crypt. No purchased or newly downloaded third-party art. Internal style reference inspected locally only and excluded from source delivery and cook.

## Earlier development records

Initial proof from archive baed84a. Project-authored Assets/ArcanePrototype/ArcanePrototype.blend, FBX/SM_ArcaneFloor.fbx and original stone surface, with Scripts/GenerateArcanePrototype.py and TextureArcanePrototype.py as historical source. Keep the original /Game/WarlockStory/Dev/ArcaneKit path for mesh and material dependencies. Authoring scripts are reference copies, not part of the build. Do not run legacy generators against the original project. No campaign actors in the new map.

Traversal kit from baed84a includes project ArcaneKit paving, wall, ruined wall, altar, ogive, pillar, other modular FBX examples and their stone and iron surfaces. Scripts/DressGrounds.py creates the new trial dressing and masked copies Fade_M_Arcane* with a Sight parameter driving the engine's temporal dither. Weathered gothic blockout only. Scripts/RefreshNavigation.py discards generated Recast cache in this new trial map only.

The visible temporary player uses SKM_Manny_Simple and unarmed animations from the owner's local UE 5.9 TemplateResources/High/Characters installation. Scripts/PrepareRig.ps1 copies and verifies 26 template dependencies under Content/Characters, ignored from Git. Keep under Epic terms. Run this script before a fresh build or cook. No purchased assets. The mannequin is a motion and scale reference, pending bespoke character art.

## Three bonds

Selected from the owner's baed84a archive, keeping dependency paths intact. Assets/TarnBeastMotion and Assets/BeastRevision provide the Blender source, FBX, generators and pose studies for the four animated beast sequences. Assets/GraveServant/Ossuary provides the articulated servant and build script. The range animates these original pieces in C++ with provisional gait, windup and knee placement. Includes GraveBone, GraveShadow and WornGraveBone material dependencies.

The six schools use selected NS_Vigil and M_Vigil Niagara packages under Dev/Effects/Niagara. The corresponding shader studies and authoring references are in Scripts/AccursedVigil.py, AuthorVoidStudy.py and BuildFlightEffects.py. These archived scripts are reference material and should not be executed against production content. No campaign blueprints or map dependencies. The ArcaneKit target and debris use simple interaction proxies. No new third-party art.

## Valemere study · original development kit

Generated locally with Blender 5.3.1 from Scripts/Valemere.py. Editable library in Assets/Valemere/Valemere.blend, metre-scale FBX files and deterministic Layout.json beside it. All 16 meshes were imported into Content/Valemere as SM_* with M_Pigment or M_Track. No reference pixels, purchased assets, external textures or new licences. Internal reference rights remain unverified. See ArtDirection.md. The inherited mannequin and combat assets retain their existing provenance.

| Mesh | Source triangles | Placed | Dimensions in metres (X × Y × Z) |
|---|---:|---:|---|
| Fold | 158080 | 1 | 152.00 × 130.00 × 38.15 |
| Cartway | 84746 | 1 | 72.66 × 36.87 × 12.86 |
| Hall | 13973 | 2 | 8.21 × 6.65 × 8.86 |
| Byre | 11970 | 3 | 6.63 × 5.58 × 7.51 |
| Crypt | 6686 | 1 | 3.29 × 10.55 × 6.31 |
| Ruin | 5062 | 1 | 2.68 × 10.53 × 4.50 |
| Thorn0 | 3315 | 22 | 8.42 × 8.22 × 6.09 |
| Thorn1 | 3315 | 14 | 7.60 × 9.91 × 6.82 |
| Fir | 5785 | 258 | 4.96 × 4.82 × 8.89 |
| Bramble | 442 | 250 | 1.29 × 1.20 × 1.43 |
| Sedge | 56 | 1390 | 1.15 × 1.06 × 0.48 |
| Crag | 1144 | 44 | 3.18 × 2.76 × 2.52 |
| Hurdle | 72 | 9 | 3.14 × 0.20 × 1.72 |
| Beacon | 326 | 7 | 1.13 × 0.42 × 3.41 |
| Well | 890 | 1 | 2.20 × 2.75 × 3.35 |
| Casks | 510 | 4 | 0.74 × 2.16 × 1.16 |

### Valemere roadside study · 28 December 2026

Original project geometry. No new third-party dependencies. All six static meshes use the existing M_Pigment material in `Content/Valemere/Roadside` with the shared Valemere palette. Counts below are exported triangles.

| Mesh | Triangles | Source under Assets/Valemere | Use |
| --- | ---: | --- | --- |
| SM_Handcart | 4,054 | Roadside/Roadside.blend | Cart beside casks |
| SM_Waypost | 389 | Roadside/Roadside.blend | Unlettered timber at junction |
| SM_BrokenWheel | 1,002 | Roadside/Roadside.blend | Wheel by ruined wall |
| SM_LaneVerges | 5,112 | Banks/Banks.blend | Approach banks |
| SM_CryptVerges | 5,056 | Banks/Banks.blend | Upper trail banks |
| SM_WoodlandRoots | 10,892 | Banks/Banks.blend | Woodland spur |

Each source directory also holds the matching FBX files. Roadside/Kit.json and Ground.json describe reusable props and ground contacts. Banks/Banks.json records the terrain-specific groups. Use ValeRoadside.py and ValeBanks.py to rebuild the sources. SVG plates in the report show projected mesh faces without in-game lighting.

### Valemere workyards and fitted crypt · 28 December 2026

Original hand-authored procedural geometry in Assets/Valemere. Workyard/Workyard.blend and Threshold/Threshold.blend are editable. Each folder includes a Kit.json and matching FBXs. The UE imports are in the corresponding subdirectories of Content/Valemere and use the existing M_Pigment. No new external material, rights or licences.

| Mesh | Triangles | Generator | Purpose |
| --- | ---: | --- | --- |
| SM_Woodpile | 2,484 | ValeWorkyard.py | Split logs with bark and end grain on skids |
| SM_ChoppingBlock | 790 | ValeWorkyard.py | Stump, embedded axe and chips |
| SM_RainTub | 2,171 | ValeWorkyard.py | Staves, hoops, water and dipper |
| SM_HillsideCrypt | 13,215 | ValeThreshold.py | Valemere.blend crypt with new stair courses and foundations |

The map uses the fitted crypt in place of one 6,686-triangle SM_Crypt. The original source and mesh remain intact. Net increase of 11,974 exported triangles before culling, excluding hidden collision. No new lights.

### Well court and southern footpath · 28 December 2026

Original procedural Blender meshes. No new external assets or licences. Under Assets/Valemere each folder holds the named editable library, matching FBXs and Kit.json. UE imports use the equivalent folder under Content/Valemere with the existing M_Pigment material.

| Mesh | Triangles | Library | Generator |
| --- | ---: | --- | --- |
| SM_WindlassWell | 8,414 | Wellhouse/Wellhouse.blend | ValeWell.py |
| SM_CrookedLantern | 1,935 | Wellhouse/Wellhouse.blend | ValeWell.py |
| SM_WovenHurdle | 5,456 | Wattle/Wattle.blend | ValeWattle.py |
| SM_WellFlags | 4,535 | Green/Green.blend | ValeGreenStones.py |
| SM_ByreWalk | 2,353 | Green/Green.blend | ValeGreenStones.py |

One original Well, one Beacon and one Hurdle were exchanged in the study only. Their source meshes remain intact. Net increase of 21,405 exported triangles before culling. The terrain-specific paving groups use world coordinates and have collision and shadow casting disabled. No additional lights.
