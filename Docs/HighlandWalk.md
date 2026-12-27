# Highland terrain walk

Run [Walk the Highlands](../Walk%20the%20Highlands.cmd) on the development PC. Follow the worn trail through the fire baskets, use the usual movement bindings and Esc for pause. The track crosses four broken arches. Freely explore the slopes within the boundary. The outer ridges are scenery. This map has no story trigger, village selection, rewards or region transfer. Some props, including braziers and ruined walls, are decoration.

## Scope

This standalone visual and traversal test borrows the highlands and fortified passes of Gravenwald. All scenery is provisional. The road, towers and skyline have no assigned geographic coordinates or names. The 320 m square test basin is roughly 0.5 percent of the approved 4 × 5 km Gravenwald envelope by area. The boundary sits 10 m inside each edge. The road spans 224 m along X and curves for approximately 248 m. Horizontal distance, dressing density and sightlines can now be assessed at player height.

## Generation

[HighlandProfile.py](../Scripts/HighlandProfile.py) evaluates the longitudinal slope, bending route, shoulders and enclosing ridges in metres. Terrain uses one-metre sampling. The fixed seed controls variation. [BuildHighlandTerrain.py](../Scripts/BuildHighlandTerrain.py) emits one walkable height mesh, a mountain backdrop and a sedge mesh. Unreal uses centimetres and a mirrored Blender Y axis. Check the road equation in the Unreal road material and in HighlandWalkTest.cpp if the profile changes.

[CreateHighlandWalk.py](../Scripts/CreateHighlandWalk.py) builds L_HighlandWalk under /Game/WarlockStory/Dev/Highland. It uses named placements for repeat builds. New FBX files import on first use. After editing existing FBX geometry, reimport the corresponding mesh in Unreal before refreshing the level. Do not rerun the generator over manually edited actors without preserving the edits. Static terrain, rocks and oaks use triangle collision. The skyline and rushes have no collision. The material uses procedural variation in base colour and roughness. Surface detail, occlusion, distant geometry, foliage and collision budgets still need production work.

## Next world milestone

Use the same route as a control for a streamed heightfield slice with adjacent cells. Compare continuity at cell joins, visible terrain and collision readiness during fast travel and sprinting, frame distribution, VRAM and working set. Measure with the same lighting and comparable rock and vegetation coverage. Only then choose landscape resolution, streaming cells, foliage instancing and LOD budgets for a larger blockout. The [existing World Partition probe](WorldGeography.md) and this continuous static mesh answer different questions. Neither approves full region production.

## Streaming experiment

WarlockStory.Terrain.StreamedPass uses four 80 × 320 m level instances derived from the same metre grid as the main walk. The automation drives a sprint out and back with a 25 m loading margin. See [Testing](Testing.md) for reproduction. This isolates terrain collision from prop streaming. It leaves the normal launcher on the original continuous mesh. The strip width and loading margin are experimental.

The original basin remains in memory during automation. Far terrain can disappear because the strips have no distant replacements. A representative World Partition comparison still needs distant meshes, spatially loaded dressing, visual checks at seams, GPU memory sampling and fast travel readiness checks.

## World Partition scenery comparison

L_HighlandWalk_WP is a separate development map produced from the continuous source via the Unreal conversion commandlet. It uses a provisional spatial hash with 32 m cells and a 145 m loading range. The large terrain surface stays intact. Wind oaks at each end provide visible evidence of spatial loading. The route test counts trees with X below −95 m and above 95 m while verifying collision against the original basin. This provides a control for the four-strip experiment. The grid, range and scenery are provisional.

The conversion created external actor files under Content/__ExternalActors__/WarlockStory/Dev/Highland and HLOD configuration assets. Keep them with the map. Distant replacement geometry has not been built. Standalone reported linker warnings about the editor HLOD builder settings. Check in the editor before attempting production HLODs.

## Extended test valley

The standalone L_TarnWalk_WP clone extends the original road eastwards past a mountain lake and ruined spires. The old pass is behind the starting position. The template remains a separate 320 m square. The extension has 576 × 320 m of continuous ground, 32 m scenery cells and a provisional 210 m loading range. TarnProfile keeps the established route function and blends a new valley into the original profile beyond X 112 m. The lake plane is visual only. No village, campaign terrain or named location is assigned. The side slopes and tower approaches still need collision and art review. No cross-region performance conclusion follows from this test.

CreateTarnWalk.py starts from the non-partitioned template. The commandlet refuses to overwrite the existing map. The tarn experiments reuse the original stone material, now with dedicated texture maps and local variation. Use [Explore the Tarn](../Explore%20the%20Tarn.cmd) or the commands in [Testing](Testing.md).

## Cliff and current study

The new launcher points to L_TarnCliffs_WP. Scripts/BuildTarnCliffs.py samples the shoreline, embeds the bottoms of fractured rocks below the terrain and generates four cliff sectors and a rocky island apron. Scripts/CreateTarnCliffs.py uses L_TarnWalk as the template and removes the earlier scattered escarpment props on the far shore of the clone. The original route remains intact. The large surfaces remain development assets. Check repeated columns and the transitions between rock and landscape before expanding.

BuildTarnDetails.py uses time and world position to change slopes across the shared tarn material. Small wave detail fades in the distance. Roughness, specular response and Lumen reflections provide moving highlights. Water stays opaque and non-colliding. No creature, culture or geography is assigned by these tests.


## Tarn Adventure study

Use Tarn Adventure.cmd for the separate combat route. Walk forward along the track. Wheel or arrow keys switch spells. LMB casts and RMB inspects. Q selects and raises a skeleton on open ground, G dismisses. E reads the book at the lectern, refills resources and unlocks 3 for Bone Spear. Leave by the entrance, pass around the lake side of the ruin and return to the track for the last fight. R reloads the trail. Defeat also reloads it. Explore the Tarn.cmd retains the original free walk.


## Tarn Adventure revision, 2026-12-27

The terrain extension inherited actors based on HighlandProfile instead of TarnProfile. Bedrock 38 and 99 sat 26.17 and 26.80 m above their pivot samples. GroundTarn.py retains their existing authored burial offsets. It checks the source and partitioned trail by default. Use -RepairTarn only for recognised old placements. CreateTarnWalk.py now seats inherited props during generation. Existing other walk maps remain unchanged.
