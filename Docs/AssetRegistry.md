# Prototype asset register

Initial proof from archive baed84a. Project-authored Assets/ArcanePrototype/ArcanePrototype.blend, FBX/SM_ArcaneFloor.fbx and original stone surface, with Scripts/GenerateArcanePrototype.py and TextureArcanePrototype.py as historical source. Keep the original /Game/WarlockStory/Dev/ArcaneKit path for mesh and material dependencies. Authoring scripts are reference copies, not part of the build. Do not run legacy generators against the original project. No campaign actors in the new map.

Traversal kit from baed84a includes project ArcaneKit paving, wall, ruined wall, altar, ogive, pillar, other modular FBX examples and their stone and iron surfaces. Scripts/DressGrounds.py creates the new trial dressing and masked copies Fade_M_Arcane* with a Sight parameter driving the engine's temporal dither. Weathered gothic blockout only. Scripts/RefreshNavigation.py discards generated Recast cache in this new trial map only.

The visible temporary player uses SKM_Manny_Simple and unarmed animations from the owner's local UE 5.9 TemplateResources/High/Characters installation. Scripts/PrepareRig.ps1 copies and verifies 26 template dependencies under Content/Characters, ignored from Git. Keep under Epic terms. Run this script before a fresh build or cook. No purchased assets. The mannequin is a motion and scale reference, pending bespoke character art.

## Three bonds

Selected from the owner's baed84a archive, keeping dependency paths intact. Assets/TarnBeastMotion and Assets/BeastRevision provide the Blender source, FBX, generators and pose studies for the four animated beast sequences. Assets/GraveServant/Ossuary provides the articulated servant and build script. The range animates these original pieces in C++ with provisional gait, windup and knee placement. Includes GraveBone, GraveShadow and WornGraveBone material dependencies.

The six schools use selected NS_Vigil and M_Vigil Niagara packages under Dev/Effects/Niagara. The corresponding shader studies and authoring references are in Scripts/AccursedVigil.py, AuthorVoidStudy.py and BuildFlightEffects.py. These archived scripts are reference material and should not be executed against production content. No campaign blueprints or map dependencies. The ArcaneKit target and debris use simple interaction proxies. No new third-party art.
