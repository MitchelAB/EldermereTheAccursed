param([Parameter(Mandatory)][string]$Status)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
function Escape-ReportText([string]$value) {[Net.WebUtility]::HtmlEncode($value)}
$commits=(git log af2a9b5..HEAD --format='%h  %s' | ForEach-Object {"<li>$(Escape-ReportText $_)</li>"}) -join ""
function New-ReviewGallery([string]$dir,[string]$pattern,[string]$skip) {
    (Get-ChildItem $dir -Filter $pattern -File -ErrorAction SilentlyContinue |
        Where-Object Name -NotLike $skip | Sort-Object Name | ForEach-Object {
            $path="$dir/$($_.Name)"
            $caption=Escape-ReportText ($_.BaseName -replace '^Vale(\d+)-','$1  /  ' -creplace '([a-z])([A-Z])','$1 $2')
            "<figure><a href='$path'><img alt='$caption' loading='lazy' width='100%' src='$path'></a><figcaption>$caption</figcaption></figure>"
        }) -join ""
}
$gallery=New-ReviewGallery 'Saved/Review' '*.png' 'Vale*'
$trail=New-ReviewGallery 'Saved/Review' 'Vale*.png' 'Vale09-*'
$kit=New-ReviewGallery 'Saved/Review/Kit' '*.png' ''
$study=(ConvertFrom-Markdown -LiteralPath Docs/Valemere.md).Html
$hero=New-ReviewGallery 'Saved/Review' 'Vale09-*.png' ''
$green=if(Test-Path 'Saved/Review/Green/Plan.svg'){
    $pieces=New-ReviewGallery 'Saved/Review/Green' '*.svg' 'Plan.svg'
@"
<h2 id="green">The village well and the southern footpath</h2>
<p>The well has a shingled canopy, rope and winding drum. Its masonry extends into the slope. The adjacent lantern uses the existing light. A woven fence now runs beside the southern cottage approach, leaving the route to the door open.</p>
<figure><a href="Saved/Review/Green/Plan.svg"><img alt="Plan showing the relocated fence, well, lantern and measured walk stops" src="Saved/Review/Green/Plan.svg" width="100%"></a><figcaption>Mint dots mark 29 Unreal character stops. Return stops can overlap. Contours are spaced 0.5 m apart.</figcaption></figure>
<h3>Walking the route</h3>
<p>The extended walk crossed the former fence line, circled the well and reached the crypt slope. Unreal confirmed 25 walkable ground samples and three character contacts on the stairs. The run covered 8.60 m of elevation with graphics disabled. Lighting, foot placement and performance still need a rendered check.</p>
<h3>Five new meshes</h3>
<p>These drawings show Blender geometry with approximate material colours. The Windows launchers still use the previous package.</p>
<section class="kit">$pieces</section>
"@
}
$approach=if(Test-Path 'Saved/Review/Approach/Stairs.svg'){
    $pieces=New-ReviewGallery 'Saved/Review/Approach' '*.svg' 'Stairs.svg'
@"
<h2 id="approach">Crypt steps and cottage workyards</h2>
<p>The original bottom step left 62 cm of air beneath its centre. Nine worn stone courses now follow the hillside, with masonry below the pillars and low mossy edges. The mint line shows the smooth collision slope beneath the character.</p>
<figure><a href="Saved/Review/Approach/Stairs.svg"><img width="100%" alt="Cross sections comparing the original and fitted steps with the terrain" src="Saved/Review/Approach/Stairs.svg"></a><figcaption>Centre line through the crypt threshold · terrain and model dimensions in profile</figcaption></figure>
<p>Unreal confirmed the closed door and 27 collision checks across nine steps after a fresh load. The original route turns around below the steps. The 29-stop walk tests the ascent and descent. Visual checks remain pending.</p>
<h3>Blender geometry studies</h3>
<p>Look under the western byre eaves for the rain tub. The timber stack and chopping block sit together at the byre beyond the hall. These drawings project real mesh faces with approximate colours. The playable package and rendered gallery still show the earlier build.</p>
<section class="kit">$pieces</section>
"@
}
$roadside=if(Test-Path 'Saved/Review/Roadside/Plan.svg'){
    $plates=New-ReviewGallery 'Saved/Review/Roadside' '*.svg' 'Plan.svg'
@"
<h2 id="roadside">Roadside study · earlier placement plan</h2>
<p>Six new meshes are in the development map. Follow the cart off the approach lane, the waypost at the junction and the broken wheel by the ruined wall. Six exposed banks, 110 ferns and 14 root runs break up the roadside and woodland. Three new blockers keep the route around solid objects.</p>
<figure><a href="Saved/Review/Roadside/Plan.svg"><img width="100%" alt="Overhead trail diagram with numbered props and measured route stops" src="Saved/Review/Roadside/Plan.svg"></a><figcaption>Site plan from terrain and collision data. Mint dots mark the 21 stops logged by Unreal. Multiple stops overlap on the return trip.</figcaption></figure>
<h3>Prop drawings</h3><p>Orthographic projections of Blender mesh faces with approximate colours. Sizes are length × width × height. In-engine appearance awaits visual review.</p>
<section class="kit">$plates</section>
<h3>Headless traversal passed</h3><p>Unreal loaded the updated study using NullRHI and reached all 21 stops across 7.06 m of elevation. The test exercised zoom and automatic fading logic with graphics disabled. It supplies no FPS or lighting evidence. The Windows package below is still the earlier version.</p>
"@
}
$body=(ConvertFrom-Markdown -LiteralPath Docs/Prototype.md).Html
$clip=if(Test-Path 'Saved/Review/Motion.mp4'){'Motion'}else{'Range'}
$video=if(Test-Path "Saved/Review/$clip.mp4"){
    "<h2>Recorded combat check</h2><video controls preload='metadata' style='width:100%' src='Saved/Review/$clip.mp4'></video><p>Packaged game · 1280 × 536 · 15 captured frames per simulated second · silent. The automation deliberately switches profiles and relocates the hero to check doorway pursuit.</p>"
}
$comparison=if(Test-Path Saved/Review/BeforeCraft/Vale09-Settlement.png){
@'
<h2>Compare the settlement</h2>
<p>Slide to compare the same gameplay camera before and after the material and architecture pass. Look at the cottage entrance, weathering on the left roof and soil along the road.</p>
<style>
#split{position:relative;--divider:47%}#split img{width:100%}#split .old{position:absolute;inset:0;clip-path:inset(0 calc(100% - var(--divider)) 0 0)}
#split::after{content:"";position:absolute;left:var(--divider);top:0;bottom:0;width:2px;background:#ffe4ae}
.craft-range{display:flex;align-items:center;gap:18px;color:#ebd6ac;margin-top:.6rem}.craft-range input{flex:1;min-width:70px;accent-color:#d5ad71}
</style>
<div id="split"><img src="Saved/Review/Vale09-Settlement.png" alt="Revised settlement"><img class="old" src="Saved/Review/BeforeCraft/Vale09-Settlement.png" alt="Previous settlement"></div>
<div class="craft-range">Earlier<input type="range" aria-label="Width of previous image" value="47" min="0" max="100" oninput="document.getElementById('split').style.setProperty('--divider', this.value+'%')">Current</div>
'@
}
$page=@"
<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Eldermere The Accursed | Solo prototype</title><style>
body{background:#10141c;color:#d3dbe1;font:16px/1.58 'Segoe UI',sans-serif;max-width:1100px;margin:auto;padding:5%}h1,h2{color:#eed6a4;font:normal 2rem Georgia,serif}h1{font-size:clamp(36px,5vw,64px);margin:.25em 0}h2{border-top:1px solid #51473c;padding-top:24px;margin-top:44px}strong,b,a{color:#e9c387}small{color:#b6c3d0;letter-spacing:.14em}header{border-left:3px solid #a6c2b4;padding:16px 22px;margin:28px 0;background:#1b2830}td,th{padding:12px;border-bottom:1px solid #343e4b;text-align:left;vertical-align:top}th{color:#e9c387}table{border-collapse:collapse;width:100%}figure{margin:0}section{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(410px,100%),1fr));gap:1.3rem}code{color:#b2dfd6;overflow-wrap:anywhere}figcaption{color:#b9c4ce}li{margin:.5rem 0}
</style><small>DEVELOPMENT JOURNAL &nbsp; / &nbsp; UE 5.9 &nbsp; / &nbsp; SOLO</small><h1>Eldermere The Accursed</h1>
<header>$(Escape-ReportText $Status)<br><small>LOCAL · $(Get-Date -Format 'yyyy-MM-dd HH:mm') · ARPG/SOLO-PROTOTYPE</small></header>
<style>body{background:#121715}header{background:#1d2826;border-color:#c8a071}nav{display:flex;gap:24px;flex-wrap:wrap;margin-bottom:24px}img{display:block}figcaption{padding:5px 0;font-size:14px}section.kit{grid-template-columns:repeat(auto-fit,minmax(min(242px,100%),1fr))}summary{font:24px Georgia;color:#eed6a4;cursor:pointer;margin-top:44px}table{display:block;overflow:auto}h3{color:#d6c4a1}</style>
<nav><a href="#green">Village well</a><a href="#approach">Crypt steps</a><a href="#roadside">Roadside study</a><a href="#walk">Explore</a><a href="#trail">Unreal views</a><a href="#kit">Blender studies</a><a href="#range">Combat range</a><a href="#changes">Commits</a></nav>
$green
$approach
$roadside
<h2>Previous packaged build · cottage and lane pass</h2>
$hero
<article id="walk">$study</article>
$comparison
<details><summary>Practice range and design status</summary>
<p>The practice kit remains unchanged. The main branch records Magic Resource Revision v1.1. One learned spell per introductory dungeon is approved. Individual starter choices are recommendations.</p>
<p>See Docs/GameDesign/magic_resource_revision on main for the current specification.</p></details>
<h2 id="trail">Unreal captures · previous package</h2><p>Select a frame to inspect the original capture. The HUD, camera fades and temporary hero are left visible.</p><section>$trail</section>
<h2 id="kit">The Valemere kit</h2><p>Isolated Cycles renders from the editable Blender library. These show geometry and material groups. The game adds surface weathering, light and fog.</p><section class="kit">$kit</section>
<details id="range"><summary>Combat range · Stages 0–3 and playtest fixes</summary>
$body
$video
<h2>Combat range captures</h2><section>$gallery</section></details>
<h2 id="changes">Local commits</h2><ul>$commits</ul>
<p><a href="Docs/DevelopmentLog.md">Development record</a> · <a href="Docs/Testing.md">Test procedure</a> · <a href="Docs/TechnicalArchitecture.md">Architecture</a> · <a href="Docs/AssetRegistry.md">Asset provenance</a></p></html>
"@
Set-Content -LiteralPath Development.html -Value $page -Encoding utf8
