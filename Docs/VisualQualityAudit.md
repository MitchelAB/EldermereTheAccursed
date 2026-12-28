# Visual quality audit

The approved target is defined in [ArtDirection.md](ArtDirection.md). This review covers relevant art families and visible runtime systems. It uses the first-person Arcane courtyard capture, the existing in-game Gravity hold capture, the staging and storyboard previews, mesh and material authoring sources, and the player's native camera and placeholder code. Assessments apply to the representative assets named here. They do not certify the entire content inventory or approve the new benchmark.

In the [untouched Arcane courtyard](../Saved/Artifacts/VisualBenchmarkBefore.png), the right wall and floor clip toward white, the left wall has an intense violet cast, and two primitive targets and a nearly uniform paving grid dominate the view. The [Gravity hold capture](../Saved/GravityNiagaraHold.png) makes the contrast problem especially clear: clean cyan rings, an angular stone with broad flat facets, and similarly lit rectangular masonry. These are observed issues in rendered views.

| Assets or family inspected | Classification | Findings |
| --- | --- | --- |
| Late medieval proportions, timeworn materials, regional identities and a restrained palette | Approved visual direction | These are the agreed requirements, independent of the acceptance status of any existing mesh. |
| Movement Gym primitives, proxy HUD and debug signs; Campaign Setup flat stage and markers; co-op admission and escape fixtures | Functional placeholder | Shapes, open layouts and labels serve automated tests. Do not propagate the layout, untextured furniture or debug text into campaign art. |
| Arcane floor, walls, ruined wall, pillars and ogive | Requires visual refinement | The stone grid repeats with near-identical joints, smooth faces and strongly repeated edges. Scale can be reused from proven collision and opening dimensions. Surface breakup, construction variation, chipped detail and set dressing need further work. |
| Arcane stone and iron materials, timber, canvas, bone, blood, runes | Requires visual refinement | Initial constant colours and mask-only triplanar passes gave little surface relief. Existing material macros seldom distinguish worn contact points, weathering and metallic response. The hold capture shows regular bevels and bright fill flattening material variation. |
| Courtyard, ritual chamber, and dungeon lighting | Requires visual refinement | The hallways and courtyard read as repetitive test lanes. Strong cool or saturated emissive accents over evenly filled walls can make the surfaces look clean and plastic. Use motivated key light, local contrast and restrained fill to preserve forms. |
| Practice beast, undead servant, blood construct, straw and armoured dummies, low-sided rocks and primitive props | Functional placeholder | The beast's rounded silhouette, oversized hands and static pose and the minion's blocky limbs are useful ability references. Production versions require replacement geometry, proportion review, rigging and animation. The faceted rocks in the live Gravity shot amplify the stylised effect. |
| Player full-body proxy, first-person mesh, weapon and casting presentation | Requires replacement | The body is assembled from sphere primitives and hides its components from the owner. First-person hands, animation, grip and casting silhouettes are missing. The existing movement capsule and camera are appropriate scale references for the audit. |
| Staging pedestal, corruption reliquary, hand conduit, practice gate, escape portal and co-op beacon | Requires visual refinement | Keep usable gothic construction and footprints. Before wider use, check bevel scale, edge wear, shadow contacts, material breakup and proportions under matched Unreal lighting. |
| Arcane Void, Gravity, Necromancy, Blood, Shadow and Soul effects, ultimates and fallback tracers | Requires visual refinement | Several are simple sprite shapes with high-chroma rings, uniform outlines or bright tracer fallbacks. The live Gravity capture shows a clean cyan ring against overbright masonry. In production these need layered silhouettes, asymmetry, localised emissive response, darker internal structure and credible impact or aftermath. Existing mechanics remain independently testable. |
| Black Dawn opening | Real-time presentation prototype | The historical storyboard assets are retained as reference. The opening now stages the approved chronology with a live camera and a reused gothic kit. Final environment art, character models and story reveals remain subject to review. |
| Dressed-stone map set and damaged oak benchmark door | Requires visual refinement | Original, realistic-scale candidates for isolated review. Inspect PBR response and repetitive joints in Unreal. Blender verification confirms source quality and scale without approving the assembled scene. |

## Isolated benchmark

`L_VisualBenchmark` is a standalone development-only view on an original gothic passage. It uses the normal first-person character, a measured 2.22 m damaged oak door, a stone arch and lantern, dedicated stone, oak and iron materials, raking sky light, local warm light, and restrained haze. It has three original Niagara studies: a moving Void Bolt presentation sample, a sustained rupture, and an area-style shock and aftermath. These samples leave existing spell assets and balance intact. The repository currently calls the entity's gameplay prototype `Fixture Void Projectile`; the benchmark uses the owner's requested Void Bolt label for the visual study.

Open `/Game/WarlockStory/Dev/VisualBenchmark/L_VisualBenchmark` in standalone to walk the passage. Use the [original Arcane courtyard](../Saved/Artifacts/VisualBenchmarkBefore.png) as a baseline reference and inspect the [isolated benchmark](../Saved/Artifacts/VisualBenchmarkAfter.png) for the new look. These are different scenes and camera framings. The [first benchmark pass](../Saved/Artifacts/VisualBenchmarkFirstPass.png) documents the clipped result that drove the lighting iterations.

The final capture shows the joints and roughness variation on the masonry, vertical grain and dark strap hinges on the measured door, and warm pools of light separated from the cool arch. Exposure and bloom were reduced across successive captures, and Unreal's Python color channels were set explicitly after the early pass showed the intended amber as blue. The visible structure still reads as a blockout. The slab edges and repeated masonry need irregularity, and the area effect still reads as a clean ring. The Void effects need deeper layering, a distortion pass and readable environmental impact before production integration.

| 1920 × 1080 standalone camera sample | Frames | Mean frame time | p95 frame time |
| --- | ---: | ---: | ---: |
| Existing Arcane courtyard | 561 | 8.92 ms | 9.01 ms |
| Isolated benchmark | 505 | 9.90 ms | 10.11 ms |

Both samples use a five-second offscreen Development Editor viewport, 100% screen percentage and VSync disabled. They measure frame spacing at these views on the development machine. They do not establish GPU-only cost, production performance, or a controlled optimisation comparison. Reports are under `Saved/Automation/VisualBenchmarkBefore` and `Saved/Automation/VisualBenchmarkWarm`.

Original review request covered the following checks. Inspect the after capture for material scale, convincing architectural depth and restrained supernatural readability, then approve or adjust the benchmark before a wider rollout. Remaining production work includes anatomically credible first-person hands, actual per-spell impact integration, richer VFX depth and distortion, environment dressing, lighting budgets and representative performance profiling.

## First-person Void study · 2026-12-27

Run Preview Void Study.cmd for the standalone L_VisualBenchmark. The moving Void Bolt, stationary rupture and existing area effect are separate looping samples. The violet bounce is a stationary point light. The two new Niagara effects use animated translucent sprite materials. No real scene refraction, collision response or campaign casting changes are included. The regular paving, ceiling courses, grille and static debris are review placeholders.

Run Scripts/AuthorVoidStudy.py through UnrealEditor-Cmd -run=pythonscript -NullRHI on the existing benchmark after the regular layout generator. Check material compilation separately in the rendered test. WarlockStory.VisualBenchmark.FirstPerson passed in Saved/Automation/DawnVisualBenchmarkFirstPersonVigil3 with 431 frames over five seconds at 1920 × 1080, 100% screen percentage, VSync off, standalone offscreen. Mean frame interval 11.59 ms, p95 11.61 ms. This measures a single scene without combat. Compare Saved/Artifacts/BeforeVoidStudy.png with Saved/Artifacts/VoidStudy.png. Owner approved this Void direction on 2026-12-27.

## School review

The owner accepted the Void study as the reference for every Void effect. Use [Preview Magic Schools](../Preview%20Magic%20Schools.cmd) for the comparative studies. Left and right step through six Accursed presentations, seven conventional presentations and six isolated Accursed contacts. The same room, camera start and materials remain in place. Only the sample and its local bounce change. [Preview Void Study](../Preview%20Void%20Study.cmd) preserves the original moving composition.

Inspect edge clipping from the side, contrast against the target and light thresholds under movement. The study uses camera-facing animated materials. Illusion simulates optical displacement inside its sprite. Actual scene refraction, full volumetric depth, pose-driven hand animation and a dedicated accessibility pass remain open.


### Rain arch review

Launch [Preview Rain Arch](../Preview%20Rain%20Arch.cmd) for the isolated first-person study. Start with Void, hold right mouse to inspect, click left to cast and use wheel or arrows to change schools. Compare the five PNGs under Saved/Artifacts/RainArch at native size. Inspect hand highlights, visibility of the target through the arch, lantern mounting and the return to ambient light. This is an original non-canon environment. Owner review precedes wider use.

The first capture clipped the arch tip and the lamps obscured stone detail. The second moved the camera back 180 cm, reduced the lamp power and fitted a pierced stone lancet to the far target. Wet paving edges, tree silhouettes, water highlights and hand detail need review in motion.


### Village expressions

Scripts/ReviewCastMotion.py creates an unsaved PIE study in Briarhaven, with the companion on the left and attacker on the right. Three stills isolate the neutral, closed-eye and reaction states from the campaign camera. These are staged head-and-shoulder checks with fixed poses. In-game movement uses the encounter clock and player position. The first study showed the attacker's irises obscured during neutral gaze. Re-measured the rendered openings and verified that both eyes now open and shut. The hood silhouette, mouth motion and eyelid seams still need production polish.
