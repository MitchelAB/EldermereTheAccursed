---
title: Eldermere The Accursed — Art Direction Specification
project: WarlockStory
version: '1.0'
date: '2026-12-28'
status: Approved visual direction; technical guidance provisional
scope: ARPG environment art and current solo prototype
precedence: Replaces conflicting earlier visual-style requirements only
---

# Art Direction Specification

## 1. Authority and primary reference

**Painterly gothic dark fantasy with grounded proportions and atmospheric realism.** The user-selected image below is the primary environment style benchmark. Diablo IV and Path of Exile 2 are secondary references for ARPG presentation and readability, not blanket approval of their art styles. Preserve original IP. Moderate, restrained stylisation is acceptable; photorealism is not required, but heavily cartoon-like assets are not the target.

![User-approved environment mood reference](references/approved_environment.webp)

This is a user-supplied visual reference, not a screenshot of the project or a licensed production asset. Its original source and usage rights are unverified. Keep it in internal design documentation; do not ship, trace or reproduce its distinctive layout or artwork. Use its palette, materials, atmosphere and visual hierarchy as inspiration.

This document supersedes earlier strict realism and broad cartoon-stylisation guidance where conflicting. Preserve the ARPG Conversion Framework v1.0, existing lore, regional identities, spell mechanics, solo-first priority and approved performance target. Update the active art direction documentation and AGENTS.md references without rewriting the archived first-person branch.

## 2. Visual pillars

- **Grounded medieval gothic:** lived-in architecture, practical structures, weathered stone, timber and roof materials; subtle asymmetry and pointed silhouettes.
- **Painterly presentation:** intentional texture variation, coherent shapes and controlled detail rather than photographic noise or flat toy-like surfaces.
- **Atmospheric depth:** cool ambient lighting, selective warm lanterns, mist, soft shadow transitions and restrained supernatural details.
- **Organic terrain:** winding roads, irregular settlement clusters, elevation changes, erosion-inspired contours and plausible vegetation placement.
- **ARPG readability:** clear traversable surfaces, recognisable entrances, silhouettes, interactables and combat warnings at both zoom limits.

## 3. Palette and lighting

Use charcoal, stone grey, faded brown, dark earth, muted moss green, desaturated blue, aged ivory and dull iron. Warm amber windows and lanterns contrast with cooler ambient light. Reserve stronger colours for deliberate focal points, magic and meaningful interaction cues. Avoid global saturation, crushed blacks that hide routes, blown highlights and neon wash. Dusk or overcast lighting is suitable for the representative environment; do not require perpetual darkness across Eldermere. Preserve dynamic day/night and weather requirements.

## 4. Terrain and landscape — current priority

Shape a convincing landscape before placing decorative assets. Use rolling ground, slopes, depressions, exposed rock, trail cuts, natural boundaries and varied elevation without blocking click-to-move navigation. Blend grass, dirt, mud, cobbles, exposed stone, moss, forest floor and wetland soils where appropriate. Roads should appear worn by travel, not painted as uniform ribbons. Use irregular edges and layered surface variation to avoid obvious tiling, abrupt seams and flat empty expanses. Verify collision and navmesh coverage on slopes, stairs, crossings and doorway thresholds.

## 5. Architecture and composition

Use irregular medieval cottages, timber framing, aged plaster, weathered roof tiles or shingles, rough stone, worn metal fittings and restrained gothic ornamentation. Rooflines may be crooked and façades asymmetric while maintaining plausible scale and structural logic. Arrange buildings around natural routes, terrain, livelihoods and gathering points, not a demonstration grid. Use framed paths, landmarks, open spaces and layers of foreground/background detail. Crypt entrances should feel embedded in the landscape. Ruins should show believable collapse and ageing.

## 6. Vegetation and natural assets

Use twisted trees, dead branches, woodland trees, bushes, grass, roots, moss, vines, rocks and regional wetland vegetation. Keep foliage grounded in scale, with restrained colour and varied silhouettes. Distribute according to terrain, moisture and exposure; avoid repeated identical clusters, oversized cartoon leaves and foliage that obscures navigation. Dead trees and sparse vegetation are appropriate for the reference mood, not mandatory throughout the world.

## 7. Materials and props

Develop cohesive reusable material families for cobbles, timber, plaster, roofing, soil, mossy rock, brick, iron, cloth and carved stone. Use believable roughness, weathering, edge wear, dampness and dirt accumulation. Painterly surface treatments may complement PBR materials; avoid plastic sheen and sterile uniformity. Props include barrels, crates, carts, fences, lanterns, wells, signs, grave markers, wood piles, shrines and farming remnants. Place props according to their purpose and local history, not as an asset dump.

## 8. Regional variation

Maintain the approved geographical and narrative distinctions: Valemere's rural and commercial settlements; Gravenwald's rocky highlands and military fortifications; Aethermoor's beautiful coast and enchanted forests; Caelrath's ruined grandeur. The reference establishes a common artistic language, not a uniform biome, weather condition or degree of decay. Do not change approved settlement layouts, stories or geography to match the image.

## 9. Characters, creatures and magical effects

Use grounded proportions, readable silhouettes, layered medieval clothing, believable materials and convincing movement. Restrained stylisation is acceptable; avoid caricature or exaggerated heroic anatomy. Creature designs remain subject to the later bestiary stage. Keep approved magic palettes, entity variants, corruption appearance and conventional magic's subtler presentation. Effects must read from the isometric camera without obscuring telegraphs. Preserve reduced-flashing, motion and gore settings. This document does not authorise changes to spell functionality.

## 10. Camera, atmosphere and readability

Review environments through the approved fixed isometric camera with adjustable zoom. Automatically fade objects obscuring the player or important combat areas without changing collision or targeting. Use fog, mist, smoke, dust, embers and subtle foliage movement selectively. Keep paths, enemies and interactables visible in dark scenes. Validate both zoom extremes and ultrawide UI presentation; screenshots from a free editor camera are supplementary, not acceptance evidence.

## 11. Current environmental vertical slice

Create a development-only representative Valemere environment (proposed test location, not a final Briarhaven layout). Prioritise a small settlement cluster, winding cobbled/dirt trail, varied countryside, woodland, slopes, rocks, fences, ruined stonework, crypt entrance and a clearing for basic spell tests. A playable coherent location is more valuable at this stage than a large asset gallery or a complete spell catalogue.

Work in this order: safe migration and backup validation; functional camera and navigation; terrain sculpting and materials; modular architecture; vegetation and props; composition and lighting; collision and obstruction testing; performance and standalone playtest. Preserve already working basic combat. Defer advanced magic expansion, final village layouts, campaign construction, procedural dungeon production, multiplayer and Phase 2 Stage 7. Do not expand existing authorisation or migrate the archive wholesale.

## 12. Asset production guidance

Reuse compatible assets selectively after dependency verification; preserve source art and the first-person archive. New Blender assets should use consistent scale, pivots, UVs, appropriate collision, reusable materials and scalable detail/LODs where practical. Keep editable source files and provenance records. Verify package references in the new runtime module before accepting migration. Do not introduce paid dependencies without approval. Mark all placeholders and distinguish prototype functionality from production visual quality.

## 13. Performance and review

Target 3440 × 1440 output at 60 FPS or higher on Ryzen 7 5700X, RTX 5060, 32 GB RAM, Windows 11. This is a target, not a verified result. Measure actual traversal at native resolution and 75% TSR where practical, documenting internal resolution, presets, frame times, FPS and stalls. Use scalable foliage, lighting, shadows, material complexity, culling and effects while preserving gameplay readability. Revisit combat performance when representative combat exists.

For review, supply actual in-engine gameplay screenshots at both zoom limits, terrain and material examples, asset previews, a standalone launch method, controls, build/cook/test results, measured performance, Git commits, known issues and a list of temporary assets. Obtain user visual approval before broad production rollout.

## 14. Visual rejection criteria

Reject overly cartoon-like or mobile-game aesthetics, chunky toy architecture, bright oversaturation, plastic-looking surfaces, generic flat terrain with scattered props, overly tidy theme-park layouts, repeated visible tiling, and effects or fog that obscure navigation. Do not mistake photorealism for quality: the target is painterly, moody and grounded.

## 15. Open production decisions

Exact palette values, texture resolutions, landscape dimensions, asset counts, lighting presets, camera zoom limits, foliage budgets and individual LOD settings remain provisional engineering or production choices. Final village layouts, creature designs and broader campaign content remain on hold. Generator/spender combat changes are a separate proposed design review and are not approved by this art specification.
