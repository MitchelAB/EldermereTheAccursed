# Create the local release overview only from successful isolated run logs and captures.
param(
    [string]$Review=(Join-Path (Split-Path $PSScriptRoot) 'Saved/Demo-0.2.2/Review'),
    [Parameter(Mandatory)][string]$Logs,
    [string]$Long='Basin2',
    [string]$Timing='MarchTiming'
)
$ErrorActionPreference='Stop'
function Read-CompletedMarch([string]$Name){
    $log=Get-Content -LiteralPath (Join-Path $Logs "$Name.log") -Raw
    if($log -notmatch 'JOURNEY PASS march return' -or $log -match 'JOURNEY FAIL|Ensure condition failed'){throw "Incomplete run $Name"}
    if(!(Select-String -Path (Join-Path $Logs "${Name}Run.txt") -Pattern "^PASS $Name," -Quiet)){throw "Missing record validation for $Name"}
    $log
}
$survey=Read-CompletedMarch $Long
$run=Read-CompletedMarch $Timing
if($survey -notmatch 'MARCH return ([\d.]+)m in ([\d.]+)s orders=(\d+) reachable=(\d+)/(\d+)'){throw 'Missing walk data'}
$length=$Matches[1]
$seconds=$Matches[2]
$orders=$Matches[3]
$hits=$Matches[4]
$checks=$Matches[5]
if($run -notmatch 'JOURNEY perf (\d+x\d+) scale (\d+) AA 4'){throw 'TSR settings missing'}
$size=$Matches[1]
$scale=$Matches[2]
$rows=foreach($m in [regex]::Matches($run,'SECTION (\w+) n=(\d+) fps=([\d.]+) ms=([\d.]+) p95=([\d.]+)')){
    "<tr><td>$($m.Groups[1])</td><td>$($m.Groups[2])</td><td>$($m.Groups[3])</td><td>$($m.Groups[4])</td><td>$($m.Groups[5])</td></tr>"
}
if($run -notmatch 'MARCH rendered n=(\d+) fps=([\d.]+) mean=([\d.]+) p95=([\d.]+) worst=([\d.]+) over50=(\d+) peakProcessMB=(\d+)'){throw 'Missing traversal profile'}
foreach($f in 'March009.png','March003.png','Journey00.png','Journey58.png','Journey59.png','SanguineDrain.mp4','Valemere.svg','Review.html'){
    if(!(Test-Path -LiteralPath (Join-Path $Review $f))){throw "Missing $f"}
}
@"
<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Valemere · Eldermere v0.2.2</title>
<style>
*{box-sizing:border-box}body{background:#101515;color:#e9e1cc;font:18px/1.56 Georgia,serif;margin:0 auto;max-width:1340px;padding:4vw}
header{padding:11vh 5% 4%;background:linear-gradient(80deg,#080c0cf2,#0f15154d),url(March009.png) center/cover;border:1px solid #685837}
h1,h2{font-weight:normal;line-height:1.15;color:#ffe3ac}h1{font-size:clamp(39px,6vw,82px);margin:14px 0}h2{font-size:34px;margin:1.5em 0 .55em}
label,nav,small{font:14px/1.65 system-ui;letter-spacing:.06em;color:#d2c49e}nav{display:flex;gap:22px;flex-wrap:wrap;margin-top:2em}
a{color:#efd29a;text-underline-offset:5px}a:hover,a:focus{color:white}img,video{width:100%;display:block;border:1px solid #6e5835}
section{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,380px),1fr));gap:28px;align-items:center}
table{width:100%;border-collapse:collapse;text-align:right;font:16px/1.7 system-ui;font-variant-numeric:tabular-nums}td,th{border-bottom:1px solid #564b37;padding:9px 1vw}td:first-child,th:first-child{text-align:left}th,tfoot{color:#e3be7e}article{overflow:auto}code{color:#f8d899}p{max-width:83ch}
</style>
<header><label>ELDERMERE &nbsp; / &nbsp; THE ACCURSED &nbsp; · &nbsp; 0.2.2 &nbsp; · &nbsp; WINDOWS</label>
<h1>Beyond the crypt</h1>Two bonds. A single road into Valemere.
<nav><a href="#play">Start a character</a><a href="#blood">Watch Sanguine Drain</a><a href="Valemere.svg">Open the map</a><a href="Review.html">Gameplay gallery</a><a href="#timing">Performance</a></nav></header>
<section id="play"><div><h2>Choose your bond</h2>
Open <code>Scripts/Play Demo 0.2.2.cmd</code> in the project. Type a name, choose an empty slot and a bond, then press Enter. Use separate slots for Void and Crimson. F10 saves outside combat. F11 loads a manual record and F12 resumes the latest autosave from character selection.</div>
<a href="Journey00.png"><img src="Journey00.png" alt="Crimson Sovereign selected"></a></section>
<h2 id="blood">Sanguine Drain</h2>
Hold right mouse on a creature. Move within sight of it, then release to break contact. Save your dodge for the stag's charge. At the gate, drain the beating growth without releasing.
<video style="margin-top:20px" controls preload="none" poster="Journey59.png" src="SanguineDrain.mp4"></video>
<small>Packaged Unreal gameplay · five seconds · silent, fixed-step review · story spoilers in the full gallery</small>
<section><div><h2>Follow the cart tracks</h2>
<p>Speak to the resident, then walk north past the crypt for the tower and bridge. The small house on the compass points back to the settlement. Hold left mouse to steer. E interacts, F opens the journal and the wheel controls zoom.</p>
<p>Within the 1 km square, the automated walk covered $length m in $seconds simulated seconds at normal walking speed. $orders ground orders included outbound and return legs. $hits of $checks nearby grid probes projected onto navigation. The dots show sampled stops. These measurements do not certify every slope or side trail.</p>
<a href="March003.png"><img src="March003.png" loading="lazy" alt="Road beside a ruined tower"></a></div>
<a href="Valemere.svg"><img src="Valemere.svg" loading="lazy" alt="North-up terrain and route diagram"></a></section>
<h2 id="timing">One measured playthrough</h2><p>$size · $scale% TSR · no capture writes · offscreen Windows Development build. The longer walk above used accelerated simulation and contributes no performance data.</p>
<article><table><thead><tr><th>Section</th><th>Frames</th><th>FPS</th><th>Mean ms</th><th>95th ms</th></tr></thead><tbody>
$($rows -join [Environment]::NewLine)</tbody>
<tfoot><tr><td>River round trip</td><td>$($Matches[1])</td><td>$($Matches[2])</td><td>$($Matches[3])</td><td>$($Matches[4])</td></tr></tfoot></table></article>
<p>Worst traversal frame $($Matches[5]) ms. Frames over 50 ms numbered $($Matches[6]). Peak sampled process working set $($Matches[7]) MiB. The intentional reload gap is excluded. Check the release notes for limitations and test conditions.</p>
<h2>What remains open</h2><p>The outer farms and towers are scenery. There are no new missions, interiors or encounters outside the introduction. The map, numeric tuning and spoken-text replacements are provisional. Review the feel of the drain, camera sightlines, river glare, road readability and visible scenery transitions.</p>
<a href="Review.html">Browse the full-resolution captures</a></html>
"@ | Set-Content -LiteralPath (Join-Path $Review 'Playtest.html') -Encoding utf8
