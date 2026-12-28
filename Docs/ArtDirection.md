# WarlockStory art direction

WarlockStory uses gothic semi-realism for a first-person dark fantasy RPG. The production target is materially believable late medieval environments, mature supernatural horror, grounded human proportions and animation, and cinematic depth with clear player-scale cues. Diablo IV informs gothic mood and materials, Lords of the Fallen (2023) informs architecture and environmental scale, Dark Souls III informs ruins and restraint, and A Plague Tale: Requiem informs natural materials and medieval lighting. Use these for study and create original designs, assets and compositions.

## Production visual standards

- Use realistic human anatomy, correct contact and construction, and dimensions consistent with the first-person camera. Establish architectural scale with traversable doors, stone courses, treads, hand-sized props and credible supports.
- Use physically based shading. Author base colour, roughness variation and normal detail where the surface warrants it. Add metallic response only for appropriate materials. Keep weathering tied to rain exposure, handling, joints, wear and gravity. Use material scale, ambient occlusion, geometry and LODs appropriate to each asset.
- Work in subdued, natural palettes with local colour accents. Preserve visible midtones, plausible key and fill light, atmospheric separation, and calm spaces that contrast with horror. Review lighting at gameplay exposure and camera height.
- Reject production designs with caricatured anatomy, toy-like proportions or surfaces, oversized bevels, flat plastic shading, generic low-poly silhouettes, oversaturation, broad neon glows or cartoon VFX. Label simple development proxies as functional placeholders and keep their gameplay collision and cues where useful.

## Regional character

| Region | Visual direction |
| --- | --- |
| Valemere | Weathered trading settlements, medieval farmsteads, ancient forests and natural countryside. |
| Gravenwald | Heavy stone fortifications, rugged mountain terrain, fortified passes and imposing military construction. |
| Aethermoor | Elegant gothic buildings, coastal landscapes, enchanted woodlands and controlled anomalies. |
| Caelrath | Abandoned grandeur, overgrown ruins, structural damage and unsettling supernatural aftermath. |

## Magic

Magic should read as dangerous and supernatural through layered Niagara motion, local distortion, trails, subdued particulate or smoke, impact and environmental response where appropriate. Use short and localised lighting and preserve gameplay readability. The Unbound Void uses purple-black ruptures, spatial cracks and apparent light loss. The Withered King uses skeletal, decaying and resurrection motifs, ancient runes and crimson corruption. The Crimson Sovereign uses fluid supernatural blood, crimson and gold accents, elegant runes, oppressive auras and constructs. These are presentation profiles. Approved affinities, spell behaviour, balance and corruption rules remain in their existing design references.

## Review and rollout

Review entirely within Unreal at an actual first-person camera height under representative lighting. Validate surface scale, material response, anatomy, silhouettes, exposure, effect visibility, motion and readability. Record 1080p performance when available and preserve scalability. Original Blender sources, import settings and provenance belong in the asset register. Use the isolated benchmark to agree on a production quality bar before applying changes across other maps or asset families. [Visual audit](VisualQualityAudit.md)

## Dungeon asset queue

Continue making small, reusable Blender candidates beside the standalone dungeon blockout. Start with human-scale dressed-stone treads and doorways, then use the blockout to identify actual wall ends, supports and junctions needed. Keep editable sources, generation scripts, and verified exports together. Validate aperture and scale in Blender before Unreal import. The Void sign-off covers magic direction. Dungeon meshes still need their own first-person review. Apply accepted assets to the game after their Unreal lighting and gameplay review. Use the same 2.4 m material tile convention across adjacent masonry modules to keep their apparent stone scale consistent.

## Approved Void study · 2026-12-27

The owner reiterated Diablo IV as the main reference for the weight of the world and magic. Keep designs original. The current visual experiment pairs broken stone, a localized fire source, cold depth, and water-darkened joints with supernatural effects that interrupt the light. Review silhouette, timing and surface response together at gameplay distance.

- Void Bolt should retain its concentrated dark center in motion. Keep the rim thin and let the wake separate into strands. The upright fissure beside it in the benchmark is an independent sustained visual sample. The small rupture on Void Bolt impact remains a corruption-specific requirement.
- Blood Lance needs a different silhouette and motion. Test a narrow, cohesive crimson spear with stretched liquid breaks, sparse gold glints and a short wet trail. Keep damaging fragments specific to its approved corruption behavior.
- Before campaign adoption, test each school in motion against both light and dark backdrops. Compare casting, impact and aftermath with the same spell in its corrupted state and retain readable targets. Void is approved as a style reference. Other school studies are provisional.

## School presentation standard

The owner approved the [Void benchmark](VisualQualityAudit.md) as the visual reference for all Void effects. Retain a purple-black occluding core, narrow discontinuous fracture edges, branching motion and a restrained local light response. Use a wake on moving bolts and a vertical fracture only where a rupture is specified. The approved look carries across Void effects. Individual remaining spell implementations and the other schools are still subject to review.

Apply the same material quality and restraint to the remaining schools. Preserve the silhouette, motion and colours of each approved school. Review ordinary casts and corruption variants separately. Never imply an extra damaging hit, unintended fragment or summoned entity through the ordinary contact accent. See [school studies](MagicSystem.md).


### Owner reference — Warlock: Dungeons & Dragons

Use the Game Awards reveal as a close tonal reference alongside the existing gothic direction. [Official announcement](https://newsroom.hasbro.com/news-releases/news-release-details/wizards-coast-and-invoke-unveil-warlock-original-dark-fantasy). Preserve Eldermere’s first-person perspective, distinct regional palettes, spell identities and original architecture, costumes and silhouettes. No reference assets, characters or shot recreations.

Proposed next visual test in the Arcane Testing Grounds. Frame a wet ruined arch against layers of dark foliage and pale mist. At rest, keep the stone grain, stitched leather and tarnished fastenings legible. During a Void cast, let the light travel over the fingers and reflect in shallow water before the impact lights the arch. Return to shadow as the effect dissipates. Compare idle, charge, release and aftermath from one gameplay camera. Preserve the open, luminous Valemere reveal. Review this isolated study before broader changes.
