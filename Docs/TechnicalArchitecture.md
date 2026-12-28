# Isolated ARPG prototype

The Windows Development target loads L_ArcaneTestingGrounds with GroundsMode. GroundsPC projects mouse coordinates through the viewport, rejects panel input and delegates to Walker or Arcana. Walker follows complete Recast paths, checks swept dodge clearance and fades only tagged visual components. Dynamic navigation must be regenerated after editing the map. Collision remains distinct from the visuals.

Arcana owns one practice loadout, key assignments, life, mana, corruption and a cast transaction. Instant casts release immediately. Other modes track elapsed time and revalidate targets on release. Channel callbacks receive continuous contact time. A successful release spends once and starts a cooldown indexed by spell, independent of equipment position. PoseableMesh copies a locomotion source and adds an upper-body casting pose. The HUD reads state and performs no damage calculations.

TrialRange is a standalone practice fixture spawned by the authoritative hero. It grants only the eight starter entries, checks the profile allowlist independently of the equipped slots, and resolves the six spells. No campaign save or legacy input system is present. Switching a practice profile discards its encounter. The profile button is not a campaign rebinding operation. No actual equipment or save imports are present.

PracticeUnit uses archived animation clips for beasts and forward motion with two-segment leg placement for ossuary pieces. Recast points guide melee pursuit. An attack has a windup and checks distance and static obstructions again on contact. Corpses are temporary eligible targets. Debris uses simple Chaos proxies with mass overrides and an excluded fixed stone. Niagara and transient lighting are cosmetic. The character and level should be reviewed as a greybox with a lighting study.

## Reversible decisions

DefaultGame.ini TrialRange holds the tuning rows in stable order Void Bolt, Gravitational Pull, Soul Strike, Raise the Dead, Shadow Lash and Blood Lance. Each row is mana, seconds of cooldown, range in cm, seconds to prepare, then base damage or gravitational impulse scale. Keep exactly six. Corruption 70, extra Blood cost 6 HP, physical masses, service capacity 2 and every other numerical value are trials. No unlock order, balance, enemy taxonomy or canon geography follows from them. Introductory progression is represented by pre-granted test kits.

High corruption amplifies or spreads secondary hits and pulls, can turn a stronger servant against its owner, and costs extra life for Blood. The range lacks civilians, puzzle scripts, spectral enemy types, formal factions and persistent consequences. The protected stone demonstrates target filtering only. Damage effects and servant actions have no campaign effect. New multiplayer functionality and later design stages remain outside scope.
