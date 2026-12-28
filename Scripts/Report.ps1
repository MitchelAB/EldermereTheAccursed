param([Parameter(Mandatory)][string]$Status)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
function Escape-ReportText([string]$value) {[Net.WebUtility]::HtmlEncode($value)}
$commits=(git log af2a9b5..HEAD --format='%h  %s' | ForEach-Object {"<li>$(Escape-ReportText $_)</li>"}) -join ""
$gallery=(Get-ChildItem Saved/Review -Filter *.png -ErrorAction SilentlyContinue | Sort-Object Name | ForEach-Object {
    "<figure><a href='Saved/Review/$($_.Name)'><img width='100%' src='Saved/Review/$($_.Name)'></a><figcaption>$(Escape-ReportText $_.BaseName)</figcaption></figure>"
}) -join ""
$body=(ConvertFrom-Markdown -LiteralPath Docs/Prototype.md).Html
$clip=if(Test-Path 'Saved/Review/Motion.mp4'){'Motion'}else{'Range'}
$video=if(Test-Path "Saved/Review/$clip.mp4"){
    "<h2>Recorded combat check</h2><video controls preload='metadata' style='width:100%' src='Saved/Review/$clip.mp4'></video><p>Packaged game · 1280 × 536 · 15 captured frames per simulated second · silent. The automation deliberately switches profiles and relocates the hero to check doorway pursuit.</p>"
}
$page=@"
<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Eldermere The Accursed | Solo prototype</title><style>
body{background:#10141c;color:#d3dbe1;font:16px/1.58 'Segoe UI',sans-serif;max-width:1100px;margin:auto;padding:5%}h1,h2{color:#eed6a4;font:normal 2rem Georgia,serif}h1{font-size:clamp(36px,5vw,64px);margin:.25em 0}h2{border-top:1px solid #51473c;padding-top:24px;margin-top:44px}strong,b,a{color:#e9c387}small{color:#b6c3d0;letter-spacing:.14em}header{border-left:3px solid #a6c2b4;padding:16px 22px;margin:28px 0;background:#1b2830}td,th{padding:12px;border-bottom:1px solid #343e4b;text-align:left;vertical-align:top}th{color:#e9c387}table{border-collapse:collapse;width:100%}figure{margin:0}section{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(410px,100%),1fr));gap:1.3rem}code{color:#b2dfd6;overflow-wrap:anywhere}figcaption{color:#b9c4ce}li{margin:.5rem 0}
</style><small>DEVELOPMENT JOURNAL &nbsp; / &nbsp; UE 5.9 &nbsp; / &nbsp; SOLO</small><h1>Eldermere The Accursed</h1>
<header>$(Escape-ReportText $Status)<br><small>LOCAL · $(Get-Date -Format 'yyyy-MM-dd HH:mm') · ARPG/SOLO-PROTOTYPE</small></header>
$body
$video
<h2>Unreal captures</h2><section>$gallery</section>
<h2>Local commits</h2><ul>$commits</ul>
<p><a href="Docs/DevelopmentLog.md">Development record</a> · <a href="Docs/Testing.md">Test procedure</a> · <a href="Docs/TechnicalArchitecture.md">Architecture</a> · <a href="Docs/AssetRegistry.md">Asset provenance</a></p></html>
"@
Set-Content -LiteralPath Development.html -Value $page -Encoding utf8
