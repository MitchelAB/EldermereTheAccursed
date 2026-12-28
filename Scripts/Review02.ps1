# Collect approved review outputs only. Do not copy profiles, machine logs or reference art.
param(
    [Parameter(Mandatory)][string]$Frames,
    [Parameter(Mandatory)][string]$Native,
    [Parameter(Mandatory)][string]$TSR,
    [switch]$Interface,
    [string]$StandardFrames,
    [string]$Output=(Join-Path (Split-Path $PSScriptRoot) 'Saved/Demo-0.2/Review')
)
$ErrorActionPreference='Stop'
$photos=[ordered]@{
    '29'='Catacombs · normal'; '27'='Catacombs · near'; '28'='Catacombs · far'; '23'='First fight · Void Bolt'
    '00'='Character selection'; '01'='Black Dawn'; '36'='A black sun'; '02'='Briarhaven'
    '03'='The well'; '04'='Escort'; '05'='Awakening'; '06'='Flight'; '07'='The fall'
    '08'='Breach'; '22'='Burial antechamber'; '09'='First spell'; '10'='After the first encounter'
    '24'='Optional ossuary'; '26'='The violet seal'; '25'='Side vault'; '11'='Opened passage'
    '30'='Funeral gallery'; '12'='Threshold'; '13'='Antler sweep'; '33'='Charge'; '34'='Stomp'
    '35'='Rupture'; '14'='Victory'; '31'='Ascent'; '32'='Daylight'; '15'='Valemere'
    '20'='Countryside'; '21'='Road'; '16'='Settlement'
}
if($Interface){
    $photos=[ordered]@{
        '29'='Crypt HUD';'38'='Equipped conduit and tooltip';'39'='Conduit removed'
        '40'='Grimoire and spell assignment';'41'='Rebinding';'42'='Pause';'43'='Settings'
        '00'='Character creation';'45'='Saved character';'36'='Historical opening'
        '03'='Interaction';'05'='Awakening';'09'='First spell';'26'='Seal'
        '13'='Stag';'33'='Charge';'44'='Checkpoint recovery';'37'='Inventory before escape'
        '15'='Countryside';'16'='Settlement'
    }
}
$sets=foreach($path in @($Native,$TSR)){
    $lines=Get-Content -LiteralPath $path
    if(!($lines -match 'PASS .*consistent autosaves')){throw "Incomplete run in $path"}
    $stats=[ordered]@{}
    foreach($line in $lines){
        if($line -match 'SECTION (\w+) n=\d+ fps=([\d.]+) ms=([\d.]+) p95=([\d.]+)'){
            $stats[$Matches[1]]="$($Matches[2]) / $($Matches[3]) / $($Matches[4])"
        }
    }
    if($stats.Count -ne 8){throw 'Expected eight measured sections'}
    $stats
}
if(!(($sets[0].Keys -join ',') -eq ($sets[1].Keys -join ','))){throw 'Section mismatch'}
$rows=foreach($area in $sets[0].Keys){
    "<tr><td>$area</td><td>$($sets[0][$area])</td><td>$($sets[1][$area])</td></tr>"
}
if(Test-Path -LiteralPath $Output){throw 'Choose a new directory to preserve earlier reviews'}
$figures=foreach($key in $photos.Keys){
    $name="Journey$key.png"
    if(!(Test-Path -LiteralPath (Join-Path $Frames $name) -PathType Leaf)){throw "Missing $name"}
    $title=$photos[$key]
    $other=if($StandardFrames -and (Test-Path -LiteralPath (Join-Path $StandardFrames $name) -PathType Leaf)){" &nbsp; <a href='HD-$name'>1920 × 1080</a>"}else{''}
    "<figure><a href='$name'><img loading='lazy' alt='$title' src='$name'></a><figcaption>$title &nbsp; <a href='$name'>3440 × 1440</a>$other</figcaption></figure>"
}
[IO.Directory]::CreateDirectory($Output)|Out-Null
foreach($key in $photos.Keys){Copy-Item -LiteralPath (Join-Path $Frames "Journey$key.png") -Destination $Output}
if($StandardFrames){
    foreach($key in $photos.Keys){
        $source=Join-Path $StandardFrames "Journey$key.png"
        if(Test-Path -LiteralPath $source -PathType Leaf){Copy-Item -LiteralPath $source -Destination (Join-Path $Output "HD-Journey$key.png")}
    }
}
$label=if($Interface){'0.2 UI'}else{'0.2'}
$file=if($Interface){'Play Demo 0.2 UI.cmd'}else{'Play Demo 0.2.cmd'}
$intro=if($Interface){'The first frames compare the gameplay HUD, inventory and grimoire. Equipment, spell and settings changes are driven through the game controls. Review readability, contrast, navigation and motion. Visual approval is pending.'}else{'The first three views compare camera distances in the catacombs. Visual approval is pending.'}
$html=@"
<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Eldermere · v$label review</title>
<style>body{background:#141719;color:#e3dacc;font:17px/1.55 'Segoe UI',sans-serif;max-width:1300px;margin:auto;padding:3vw}h1,h2{font:normal 2em Georgia,serif;color:#f6d5a0;margin-bottom:.4em}h1{font-size:clamp(36px,5vw,66px)}b,small,a,figcaption{color:#dbb57a}section{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(460px,100%),1fr));gap:1.6em}figure{margin:0}figure:first-child{grid-column:1/-1}img{width:100%;border:1px solid #4d4034}small{letter-spacing:.19em}table{border-collapse:collapse;font-variant-numeric:tabular-nums}th,td{padding:.4em 1em;border-bottom:1px solid #464741;text-align:left}article{overflow:auto}p{max-width:85ch}</style>
<small>WINDOWS &nbsp; / &nbsp; DEVELOPMENT &nbsp; / &nbsp; v$label</small><h1>Eldermere The Accursed</h1>
<p>Open <b>Scripts → $file</b>. Type a name in an empty slot and press Enter. F12 continues the selected character. Esc pauses. F9 toggles local diagnostics.</p>
<p>The Farmer travels from Briarhaven to a nine-area crypt. Two side chambers hold optional offerings. The first conversation after escape ends the demo. Profiles for this installation are separate from the earlier releases.</p>
<h2>Packaged route</h2><p>Each cell shows average FPS / mean frame time in ms / 95th percentile in ms. These are separate uncapped 3440 × 1440 runs. The launcher caps play at 120 FPS.</p>
<article><table><tr><th>Section</th><th>Native</th><th>75% TSR</th></tr>$($rows -join '')</table></article>
<h2>Visual review</h2><p>$intro Select any frame for the full image. These are in-engine captures at 75% TSR. Some frames include notices from the input checks. Frame timings exclude the screenshot runs.</p>
<section>$($figures -join '')</section></html>
"@
[IO.File]::WriteAllText((Join-Path $Output 'DemoReview.html'),$html)
"Review contains $($photos.Count) captures in $Output"
