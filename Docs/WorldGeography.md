# Eldermere world geography

The [approved World Geography and Kingdoms v1.0 package](../world_geography/README.md) supplements GDD v1.0, Ancient Entity Framework v1.3, and Character Background Framework v1.4. Its four-region topology takes precedence over older geography assumptions. See the [topology sketch](../world_geography/MapReference.svg) and [kingdom specifications](../world_geography/Kingdoms.md).

The [Religions and Factions package](ReligionsAndFactions.md) adds headquarters in Dawnwatch, Grimwatch and Silverhold. Local religious influence can cross kingdom borders. Preserve Gravenwald's active hunting of the Accursed and Caelrath's lack of a recognised government when applying faction rules.

Everlight is the origin of the Black Dawn exactly 15 years before the campaign. Rescues, refugee assistance and investigations preceded the border restrictions. Caelrath remains a late-game region. [Black Dawn continuity](BlackDawn.md)

| Region ID | Approved region | Approved anchor settlements and setting |
| --- | --- | --- |
| `Valemere` | Western commercial kingdom | Dawnwatch at a commercial crossroads. Briarhaven, Stonebrook, and Mistwood in distinct natural subregions around Dawnwatch. Four additional towns. Rivers and trade roads connect gothic cities and rural settlements. Trade disruption, political unrest, and supernatural mysteries lead to royal authorization for the next kingdom. |
| `Gravenwald` | Northern military kingdom | Grimwatch on a mountainside over a strategic valley, plus three towns. Fortified passes, highlands and ravines. Military and civilian tensions, dangerous borders and active Accursed persecution. Story choices and faction relationships govern multiple onward routes. |
| `Aethermoor` | Eastern coastal magical kingdom | Silverhold on a coastal plateau and two towns. Magical forests, anomalies, import dependence, and conflict between monarchy, convent, and religious factions. Forbidden research and religious conflict lead toward Caelrath. Conventional and Accursed school restrictions apply. |
| `Caelrath` | Largest region, centrally located and entirely landlocked | Ruined Everlight at the ancient river intersection, five additional ruined towns, and unspecified abandoned villages. The kingdom fell in the Black Dawn. Guarded borders, overgrown wilderness, and hostile factions establish late-game exploration, entity mysteries and ending-dependent changes. |

The three survivors are in uneasy peace and must be reachable without entering Caelrath. The west has forest borders and guarded roads, the north mountain passes and fortifications, and the east enchanted forests, rivers, and anomalies. Valemere and Aethermoor meet along Caelrath's southern boundary. Rivers connect to the east coast. The package specifies 15 inhabited settlements and six major ruins. Each region has a persistent climate with atmospheric weather and dynamic day and night. The map is an illustrated medieval parchment with exploration-based reveal and optional markers.

Each region is internally seamless and may unload when inactive. Access remains story-gated. Gateways resemble inert ancient stone to ordinary inhabitants, awaken for an Accursed through their bound entity, and use a distinct teleport animation for each of the three entities. Prototype visual motifs are a spatial rift, spectral mist, and crimson constructs. Existing shrine fast travel also remains part of exploration.

## Owner-approved blockout envelopes

The owner approved these fixed **playable envelopes**, east–west by north–south, for the first production blockout, pending representative streaming validation. Their rectangles describe content budgets, with irregular borders, mountains, and coastline reducing the traversable surface. Grid origins, settlement positions, and the 3D shape of regional borders remain open.

| Region | Approved blockout envelope | Envelope area | Blockout focus |
| --- | --- | ---: | --- |
| Valemere | 5 × 4 km | 20 km² | Connect the three starting subregions, the commercial crossroads, and trade routes. |
| Gravenwald | 4 × 5 km | 20 km² | Allow switchback routes and fortified passes across north–south elevation changes. |
| Aethermoor | 4 × 4 km | 16 km² | Concentrate coastal, plateau, and magical forest routes. |
| Caelrath | 6 × 6 km | 36 km² | Provide the largest interior for ruins, river crossings, and late-game approaches. |

Full terrain production awaits representative streaming validation. See [open decisions](../world_geography/OpenDecisions.md) for unresolved names, exact settlement locations, border crossings, story details, gateway rules, and cross-region co-op policy.

## Implementation and acceptance

- Use stable IDs for regions, settlements, crossings, gateway destinations, and story gates. Keep display names, world transforms, package references, and unlock flags in authored data. Save discovery and travel eligibility per campaign/player as specified by each system. Preserve entity and background identity across transitions.
- Use [the seven approved profession assignments](VillageRouting.md) for the three Valemere opening settlements. Verify all 21 profession/entity combinations once authored character creation, the seven profession routes and save/load are available. The dungeon escape remains the immediate co-op unlock.
- Validate gateways for all three bound entities and an unbound/ordinary actor. Check inert appearance, authorized unlock state, rejection of invalid use, unique arrival/departure animations, interrupted transitions, collision readiness, and persistence after revisiting.
- Validate uninterrupted internal traversal, gated region entry and return, save/reload near region boundaries, and private host/client behavior. Exercise each cross-region co-op option as an experiment until a policy is approved.
- Measure frame time distribution, frame spikes, RAM use, VRAM use, time from gateway action to playable destination, and source unload on the specified Ryzen 7 5700X, RTX 5060 and 32 GB machine. Capture at 1920 × 1080 with representative terrain, foliage, settlements, NPCs, combat, and world effects, first standalone then 1 host plus 1 client and a four-player stress pass. Report p50, p95, p99, peaks, and repeated gateway timings. At 60 FPS the mean frame budget is about 16.67 ms.

## Initial measured result

The rendered 1920 × 1080 standalone probe passed on the target Ryzen 7 5700X and RTX 5060. With two sparse modular clusters 2.5 km apart, the destination activated in **167.4 ms**, with collision present before relocation. The old cells disappeared **7.7 ms** after the player moved. Across 492 quiet frames the mean was **6.11 ms** and p95 was **7.55 ms**. Process working set at completion was **2,768.8 MiB**. The sample excludes the transition frames from its quiet-frame statistics and provides no representative terrain, VRAM, inter-map handoff, or co-op benchmark. [Automation report](../Saved/Automation/RegionStreaming1080/index.html)

## Local outdoor study · 2026-12-27

[Highland Walk](HighlandWalk.md) tests the scale of a Gravenwald-inspired pass in an isolated 320 × 320 m basin. This is a static traversal baseline with procedural terrain and dressing, separate from the regional streaming probe. It does not assign a settlement, canonical road or gateway, unlock a region, or alter the approved 4 × 5 km northern envelope.
