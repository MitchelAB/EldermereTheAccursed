# Local co-op admission fixture

`L_CoopAdmissionFixture` is a development map under `/Game/WarlockStory/Dev/CoopAdmission`. Its record asset contains synthetic characters. The host selects one of those records when launching the map. A client requests a fixture profile by ID. The server uses its own record when checking escape completion, comparing provisional chapter IDs, and assigning the permanent entity binding. The fixture does not open real campaign saves. Production identity verification, campaign compatibility, session discovery, and invitations remain open.

## Fixture profiles

| Profile | Escape | Chapter | Entity |
| --- | --- | --- | --- |
| ReadyHost | Complete | A | Unbound Void |
| ReadyPeer | Complete | A | Withered King |
| EarlyPeer | Pending | A | Crimson Sovereign |
| OtherChapter | Complete | B | Crimson Sovereign |

The map defaults to `ReadyHost`. Open it in standalone with `?HostProfile=EarlyPeer` to walk the map before escape. For the listen fixture, append `?listen?HostProfile=ReadyHost` to the map URL. From a second Unreal game process on the same machine, run `open 127.0.0.1:<port>?PeerProfile=ReadyPeer`, replacing `<port>` with the listen port. Refusing a peer does not prevent the local host from playing solo.

The fixture compares chapter IDs for equality to prove both acceptance and rejection. This is provisional fixture logic. It reads only the requested profile ID from the client. Client-supplied chapter, entity, and escape options do not determine admission. The admitted entity is publicly replicated using the usual Player State rules. Story gates remain owner-only.

## Verification

- Run `WarlockStory.CoopAdmission.StandaloneEarly` with `?HostProfile=EarlyPeer` and `WarlockStory.CoopAdmission.StandaloneReady` with `?HostProfile=ReadyHost`. Each test verifies the local pawn exists, the entity binds, and the synthetic eligibility rules behave as expected.
- Run `Scripts/TestCoopAdmission.ps1 -Port 17878`. It uses consecutive loopback ports and one client process at a time. It checks a locked host, a locked peer attempting to supply override options, an incompatible chapter, an unknown profile, and actual entry by a compatible peer. On successful admission, both processes test the replicated entities and owner-only story progress.
- Recreate the map, data asset and original waystation import with `Scripts/CreateCoopAdmissionFixture.py` via the Unreal Python commandlet. [Waystation preview](../Saved/Artifacts/CoopWaystation.png)
