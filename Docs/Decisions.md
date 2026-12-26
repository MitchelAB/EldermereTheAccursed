# Decisions

| Decision | Rationale |
| --- | --- |
| Base the project on installed UE 5.9.0 | Use the available local engine and matching C++ target defaults. |
| Start with one native runtime module and a blank project | Keep the foundation small and build the first-person controller deliberately in Phase 1. |
| Plan for standalone and listen-server authority | Share gameplay rules from the first feature and add session services when requirements are known. |
| Start with DX12, software Lumen, and TSR | Establish an initial Windows rendering baseline for later profiling. |
| Keep project content under `Content/WarlockStory/` | Give game-authored assets a stable Unreal content root. |
| Adopt the owner-approved GDD v1.0 for creative scope | The private 1–4-player model and 13 magic schools replace earlier provisional counts. Conventional melee is outside scope. Exact entities, backgrounds, spells and final art are open. |
| Keep the current C++ module and movement gym | Preserve the verified standalone shell. Treat the stations and balance values as non-canon fixtures for standalone and loopback tests. |
| Replicate current health and mana to the owner | The current HUD needs personal resource state. Other players' status and revival presentation will have separate requirements. |
| Start dodge with an authoritative Character Movement root-motion source | Reuse swept movement and network correction. Q and the movement tuning are prototype defaults. |
| Keep bindings in Enhanced Input user settings | Preserve local preferences independent of character and campaign data. Stable mapping names connect future UI with existing controls. |
| Carry sprint requests in Character Movement saved moves | Predict the requested speed locally and use the same move input on the server and during correction replay. |
| Use engine sphere primitives for the remote-player placeholder | Validate visibility and movement without committing to a character model or adding collision. |
| Start Phase 2 with one data-defined primary spell and a trace fixture | Prove mana, cooldown, targeting, and replication using the existing player systems. Fixture Bolt is non-canon and its debug tracer is replaceable independently of gameplay. |
| Use two numbered ability slots alongside the hand slots | Follow the GDD's separate keybound abilities while reusing authority, shared mana and per-slot cooldowns. The default bindings and fixture spells are provisional. |
| Use direct steering and a data-defined damage-type resistance for the test enemy | Verify detection, attacks, leashing, and damage behavior before investing in encounter navigation and enemy content. |
| Swap equipped spells in a runtime loadout | Keep one copy per slot arrangement when moving an equipped spell. Checking both cooldowns on the authority keeps swaps from resetting cast limits. |
| Use Recast path following for the navigation fixture | Support obstacle routing and a brief configurable search at the last visible position. Keep detection, pursuit, attacks, and return on the authority. |
| Preview accepted casts with local emissive effects | Show cast, travel, and impact stages using the existing cosmetic network event and spell tint. Use a project-authored material for the fixture. |
| Add Fixture Burst to the available loadout | Exercise radial targeting, cover, cooldown and replication while preserving the four original starting spells. |
| Adopt the approved Ancient Entity Framework v1.3 | Preserve the exact three affinity pools and keep binding and permissions on Player State. Store practice selection separately from the permanent campaign entity. |
| Author a separate arcane practice map and Blender kit | Keep reusable geometry, scripts and FBXs together. Test encounter layouts and network mechanics ahead of production content. |

- Approved Eldermere topology and regional identities come from [World Geography and Kingdoms v1.0](../world_geography/README.md). The owner approved the [first blockout envelopes](WorldGeography.md) pending representative streaming validation. Valemere is 5 × 4 km, Gravenwald 4 × 5 km, Aethermoor 4 × 4 km, and Caelrath 6 × 6 km. Exact borders, locations, travel policies, and final architecture remain open.
