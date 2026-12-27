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
| Reputation and recognition | Authority-owned incident pipeline with separate action responsibility, evidence and knowledge, and per-player evaluations by scoped reputation keys. Expose dialogue, behaviour and journal consequences. |
| Persistence | Versioned campaign/character records, atomic writes where feasible, backup/recovery, migration tests; never silently overwrite existing saves |
| World | Region IDs, travel gates, replicated dynamic state, placeholder levels; test regroup requirements |
| UI | UMG, Enhanced Input, local preferences, accessibility controls; separate presentation from authoritative logic |
| Effects/audio | Niagara, materials, animation blueprints, Control Rig, MetaSounds and audio modulation as appropriate; Lumen/Nanite only where profiling supports them |

Use standalone acceptance for the active campaign milestones and preserve the authority boundaries already in shared gameplay code. Use the existing one-client loopback fixtures for relevant network regressions. Expand co-op tests and player count when the owner reprioritises that workstream. Separate local preferences from campaign state. Document applicable network ownership, RPC validation, save schema, data contracts and known limitations. Avoid premature abstractions and unneeded plugins. Blender scripting may be used for placeholder assets; no paid assets without approval. Use original or appropriately licensed assets and record provenance.

## Proposed reputation contracts

Use stable character, kingdom, settlement, faction, and incident IDs with data-authored policy. Capture responsibility and party context on the authority at the gameplay event. A confirmed actor ID, the fact that an incident occurred, evidence, and suspicion may be learned separately. Evaluate reputation and quest conditions from the initiating character. Keep party effects distinct from attribution and private character state. Deliver NPC reactions and relevant journal outcomes to clients without replicating raw scores to the general UI.

Integrate bounded records with the versioned campaign store and preserve records across unloaded regions without requiring the presence of NPC actors. Local dissemination can operate on settlement records. A deferred event queue is a candidate for other regions. Save consent, authoritative time source, processing on re-entry, deduplication, bounds, evidence rules, and remote-player ownership remain to be validated. Reuse existing damage attribution where possible and extend it to delayed and physical effects only as needed. [Package implementation suggestions](../religions_and_factions/CodexIntegration.md)

## Proposed history and lore records

Use stable lore IDs and explicit source classifications for established history, survivor testimony, and religious belief. Author mandatory revelations with main-quest conditions and make optional discoveries independent. Use protected placeholders for facts reserved for story design and keep spoiler-only truth out of records delivered before the relevant revelation. [Black Dawn implementation suggestions](../black_dawn_mythology/CodexIntegration.md)
