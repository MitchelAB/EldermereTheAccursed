# Playable Demo v0.1 · Windows Development

The [approved contract](GameDesign/playable_demo_v0.1/DemoScope.md) authorises the Farmer of Briarhaven with the Unbound Void only. This is a prototype. Keep the other combinations, final village identity, production art and voice, multiplayer, Stage 7 and later campaign work outside this build.

## Build and regressions

Use a clean checkout and the [root build instructions](../README.md#build-from-a-fresh-checkout). Avoid reusing binaries or user settings from the old first-person project. The acceptance builds use the installed UE 5.9 template subset locally. Build both maps together with `./Scripts/Build.ps1 -Valemere -Package`. Run [the seven practice checks](../README.md#test-the-staged-game) from the same checkout. Generated logs and screenshots stay local. Review [limitations](../README.md#practice-scope-and-known-issues) separately from the story tests.

## Milestone evidence

M1 integrates the two practice environments and their historical test records. Launch them using the [practice commands](../README.md#launch). Neither practice launcher creates a campaign. Use the [acceptance criteria](GameDesign/playable_demo_v0.1/AcceptanceTests.md) for the separate story route.

### M1 · Merged range and Valemere

D01 passed on a fresh Windows checkout. All seven practice checks passed. No campaign changes were included in this baseline. The old checkout contains a stale first-person module manifest, so use a clean checkout for packaging.
