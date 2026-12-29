# Isolated ARPG prototype

## Beyond the Crypt

The existing journey owns a versioned road record. Crossing.cpp handles loaded-area presentation, offers, fights and cleanup. CrossingTrade.cpp validates interactions and commits ledger changes via the existing save writer. JourneySave.cpp reconciles reward, discovery, purchase, sale and knowledge fields and supplies an empty road record for legacy payloads. Vellum reads those values and sends actions through the controller. There is no second quest authority or multiplayer dependency. World dressing follows the existing tile lifetime. See [gameplay](Beyond.md) and [review](Review03.md).

The Windows Development target loads L_ArcaneTestingGrounds with GroundsMode. GroundsPC projects mouse coordinates through the viewport, rejects panel input and delegates to Walker or Arcana. Walker follows complete Recast paths, checks swept dodge clearance and fades only tagged visual components. Dynamic navigation must be regenerated after editing the map. Collision remains distinct from the visuals.

The following describes the shipped practice fixture only. [Magic Resource Revision v1.0](MagicSystem.md) replaces the assumption of universal spending and cooldowns for future authorised implementation. The six tuning rows do not define the approved catalogue.

Arcana owns one practice loadout, key assignments, life, mana, corruption and a cast transaction. Instant casts release immediately. Other modes track elapsed time and revalidate targets on release. Channel callbacks receive continuous contact time. A successful release spends once and starts a cooldown indexed by spell, independent of equipment position. PoseableMesh copies a locomotion source and adds an upper-body casting pose. The HUD reads state and performs no damage calculations.

TrialRange is a standalone practice fixture spawned by the authoritative hero. It grants only the eight starter entries, checks the profile allowlist independently of the equipped slots, and resolves the six spells. No campaign save or legacy input system is present. Switching a practice profile discards its encounter. The profile button is not a campaign rebinding operation. No actual equipment or save imports are present.

PracticeUnit uses archived animation clips for beasts and forward motion with two-segment leg placement for ossuary pieces. Recast points guide melee pursuit. An attack has a windup and checks distance and static obstructions again on contact. Corpses are temporary eligible targets. Debris uses simple Chaos proxies with mass overrides and an excluded fixed stone. Niagara and transient lighting are cosmetic. The character and level should be reviewed as a greybox with a lighting study.

## Reversible decisions

DefaultGame.ini TrialRange holds the tuning rows in stable order Void Bolt, Gravitational Pull, Soul Strike, Raise the Dead, Shadow Lash and Blood Lance. Each row is mana, seconds of cooldown, range in cm, seconds to prepare, then base damage or gravitational impulse scale. Keep exactly six. Corruption 70, extra Blood cost 6 HP, physical masses, service capacity 2 and every other numerical value are trials. No unlock order, balance, enemy taxonomy or canon geography follows from them. Introductory progression is represented by pre-granted test kits.

High corruption amplifies or spreads secondary hits and pulls, can turn a stronger servant against its owner, and costs extra life for Blood. The range lacks civilians, puzzle scripts, spectral enemy types, formal factions and persistent consequences. The protected stone demonstrates target filtering only. Damage effects and servant actions have no campaign effect. New multiplayer functionality and later design stages remain outside scope.

## Valemere environment

The separate /Game/Valemere/L_ValemereStudy uses the same controller, fixed isometric camera, HUD, spell library and player. ATrialRange detects this map, stores the spawn point, skips court population and uses the spawn as the reset destination. F6 projects candidate positions onto local navigation. Practising a different bond resets the route. The six existing abilities and provisional resources are unchanged.

Scripts/Valemere.py exports original geometry and Layout.json in Unreal axes from a repeatable Blender seed. Each swatch and shade is encoded in UV0 and local surface coordinates in UV1. ValePaint.py builds M_Track for terrain and M_Pigment for local colour, grain, stone variation, warm glass and visibility dithering. The road equations in both scripts must match. Visible cobbles follow the ground. Continuous terrain collision, simplified building and trunk blockers, and a dynamically built Recast mesh keep paths independent of fine detail. Do not serialize the transient Recast actor when generating this map.

A building or tree tagged Sight fades when its bounds cross the line to the player. The crypt has projecting steps. Exclude its approach apron when both camera and player are in front of the facade. Collision stays active when faded. Small vegetation has no shadows and culls at 31 m. Large natural pieces cull at 52 m. Nineteen local lamps have finite 5.37 m radii and no shadow maps. One directional source casts shadows, the second fills. These are study settings, not regional budgets.

### Valemere surface pass

Use Scripts/ValeRefresh.py for mesh and material changes with identical site and collision data. This commandlet reimports the Valemere library and regenerates materials without opening the level for editing. It checks the .umap bytes at exit. Scripts/ValeMap.py remains guarded against replacing an unverified level. Commit editable changes before any regeneration.

The hall dormer, brackets, firewood, door fittings, hanging vines, lantern hooks and crypt tracery are built into the source meshes. Roadside leaf drifts and threshold stones are batched with the Cartway mesh and follow the triangle diagonals sampled by Fold. Their local random stream is restored before subsequent generation so adding leaves cannot relocate trees or blockers. M_Track derives soil shading and roughness from the track, dampness and the five oriented building footprints in Layout.json. Regenerate after moving buildings. The footprint loop is suitable for this small study. Reassess the approach before applying it to larger settlements. M_Pigment adds broken moss and age to roof, paving, stone and plaster surfaces.

### Valemere roadside placement

ValeTerrain.py shares the study surface and path maths across generators. ValeDressing.py samples the triangulated Fold under each prop, checks the route and existing blocker clearance, then uses the existing Sight and TallBlock conventions for three movable-in-editor set pieces. The three vegetation and soil groups use study coordinates at the world origin. They add no collision or dynamic shadows. No new runtime code or lights.

The import script is a one-time addition against the recorded base map hash. A second run on the dressed map checks tagged actors only. Do not overwrite the current level with a base rebuild. Work on a copy for future reauthoring and revalidate the route after any terrain change.

### Walkable crypt threshold

ValeThreshold.py reads the original Blender library and replaces only the four floating tread blocks in a separate variant. The approach uses a 2.62 m wide, 34.51° hidden collision surface tagged Fold. Its upper face crosses each visible tread centre. Movement and ground picks use a continuous slope, so visual foot alignment can differ by roughly half the 17.9 cm riser at the lip. Keep the original TallBlock door closed. The three yard props have separate blockers and Sight tags. ValeMeshImport.py checks dimensions, minimum bounds and the shared material assignment for both the roadside and approach scripts. ValeApproach.py only applies to the recorded roadside level hash. A repeat visit checks the saved placement without writing it.

### Valemere well court and footpath

ValeGreenLayout.py records the overrides to the original Layout.json. ValeGreenStones.py fits chipped flags and low fragments to Fold. ValeGreen.py checks the input map hash, loads the five assets, retains Sight tags and the existing point light, and moves the fence together with its hidden blocker. Seven sedge clumps move clear of the paving and door. Repeating on a tagged map checks the placement without saving. Use ValeSurvey.py --green to draw the current plan. The older plan represents the roadside milestone.

The optional -ValeDetails argument extends -ValeCheck with a separate route. Runtime assertions check the physical ground across the former fence position and the character's actual walkable floor on the crypt slope. Preserve the original route for timing comparisons.
