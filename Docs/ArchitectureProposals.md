# Technical architecture — proposed, subject to repository inspection
Use existing UE5 version and working architecture unless a documented migration is necessary. Prefer C++ for authoritative systems and Blueprint/data assets for content and presentation. Consider Gameplay Ability System only after assessing existing implementation and complexity; do not introduce a second competing framework.

| Domain | Proposed approach |
|---|---|
| Network | Server-authoritative listen server; standalone uses same gameplay path; validate client requests, replicate relevant state, avoid trusting client damage or inventory |
| Character | Separate campaign identity, persistent character record and runtime pawn; data-driven background/entity definitions with stable IDs |
| Magic | Data-driven spell definitions, hand slots, independent abilities, targeting/casting policies, resource/cooldown validation, interaction tags |
| Combat | Shared authoritative enemy state; prototype player-relative damage and party scaling, test unequal levels before locking formula |
| Corruption | Event-driven consequences and entity-specific presentation; configurable test rules, no separate skill tree |
| Inventory | Ownership, unique item IDs, permanent rune definitions, personal loot and session provenance; atomic validated transfers |
| Narrative | Stable quest/dialogue IDs, conditions and consequences, per-player and campaign state, replicated votes and host tie resolution |
| Persistence | Versioned campaign/character records, atomic writes where feasible, backup/recovery, migration tests; never silently overwrite existing saves |
| World | Region IDs, travel gates, replicated dynamic state, placeholder levels; test regroup requirements |
| UI | UMG, Enhanced Input, local preferences, accessibility controls; separate presentation from authoritative logic |
| Effects/audio | Niagara, materials, animation blueprints, Control Rig, MetaSounds and audio modulation as appropriate; Lumen/Nanite only where profiling supports them |

Keep multiplayer authority in each milestone, not a late retrofit. Test standalone, listen server with one client, then four players. Separate local preferences from campaign state. Document network ownership, RPC validation, save schema, data contracts and known limitations. Avoid premature abstractions and unneeded plugins. Blender scripting may be used for placeholder assets; no paid assets without approval. Use original or appropriately licensed assets and record provenance.
