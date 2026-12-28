# Build a local playtest gallery from packaged game captures, excluding all profiles.
param([string]$TerrainFrames,[string]$Atlas,[switch]$Crimson,[Parameter(Mandatory)][string]$Frames,[string]$Output=(Join-Path (Split-Path $PSScriptRoot) 'Saved/Demo-0.2.1/Review'))
$ErrorActionPreference='Stop'
$shots=[ordered]@{
    '02'='The first objective';'46'='Journal';'56'='Speak at the well';'55'='Escort and minimap'
    '00'='Character selection';'01'='Hearth · Everlight';'36'='Black sun';'52'='Daybreak'
    '47'='Defence';'48'='Strike';'49'='Threat';'50'='Recoil';'05'='Awakening';'51'='Aftermath'
    '06'='Flight';'07'='Collapse';'08'='Recovery';'53'='Evasion';'54'='Breach';'22'='Whisper chamber'
    '23'='Void Bolt';'29'='Catacombs';'27'='Near zoom';'28'='Far zoom';'24'='Ossuary';'25'='Vault'
    '57'='Seal';'30'='Gallery';'12'='Vigil';'13'='Stag';'44'='Defeat';'33'='Charge';'14'='Reward'
    '37'='Conduit';'31'='Ascent';'32'='Exit';'15'='Valemere';'38'='Equipment';'40'='Spell assignment'
    '42'='Pause';'43'='Visibility settings';'20'='Road';'21'='Settlement approach';'16'='Resident';'45'='Reload'
}
$title='Finding the way'
$version='0.2.1'
$video=''
if($Crimson){
    $title='The Crimson Sovereign'
    $version='0.2.2'
    $shots.Remove('23')
    $shots=[ordered]@{'59'='Sanguine Drain · corrupted stag';'23'='First contact';'58'='Living seal';'60'='Gallery'} + $shots
    if(!$PSBoundParameters.ContainsKey('Output')){$Output=Join-Path (Split-Path $PSScriptRoot) 'Saved/Demo-0.2.2/Review'}
}
$Output=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if(Test-Path -LiteralPath $Output){throw 'Choose a new review folder'}
foreach($key in $shots.Keys){
    $path=Join-Path $Frames "Journey$key.png"
    if(!(Test-Path -LiteralPath $path)){throw "Missing $path"}
}
[IO.Directory]::CreateDirectory($Output)|Out-Null
if($Crimson -and (Test-Path -LiteralPath (Join-Path $Frames 'SanguineDrain.mp4'))){
    Copy-Item -LiteralPath (Join-Path $Frames 'SanguineDrain.mp4') -Destination $Output
    $video="<p>Stag encounter · fixed simulation step · silent capture</p><video style='width:100%' controls preload='metadata' poster='Journey59.png' src='SanguineDrain.mp4'></video>"
}
$walk=''
if($TerrainFrames){
    $sections=foreach($f in Get-ChildItem -LiteralPath $TerrainFrames -Filter 'March???.png' | Sort-Object Name){
        Copy-Item -LiteralPath $f.FullName -Destination $Output
        "<a href='$($f.Name)'><img loading='lazy' src='$($f.Name)' alt='Valemere'><span>Valemere · stop $($f.BaseName.Substring(5))</span></a>"
    }
    $walk="<h2>Crossing the river</h2><main>$($sections -join [Environment]::NewLine)</main>"
}
if($Atlas){
    Copy-Item -LiteralPath $Atlas -Destination (Join-Path $Output 'Valemere.svg')
    $walk="<h2>Survey of Valemere</h2><a href='Valemere.svg'><img style='aspect-ratio:auto;max-width:900px' src='Valemere.svg' alt='Terrain overview'></a>"+$walk
}
$cards=foreach($key in $shots.Keys){
    $file="Journey$key.png"
    Copy-Item -LiteralPath (Join-Path $Frames $file) -Destination $Output
    $caption=$shots[$key]
    "<a href='$file'><img loading='lazy' src='$file' alt='$caption'><span>$caption</span></a>"
}
@"
<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Eldermere · $title</title><style>
body{background:#101317;color:#ede3cf;max-width:1650px;margin:4vw auto;padding:0 4vw;font:18px/1.5 Georgia}
header{letter-spacing:.18em;color:#dcb776;font:14px system-ui}h1{font-size:clamp(32px,4vw,64px);font-weight:400;margin:.25em 0}
main{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,540px),1fr));gap:25px;margin-top:35px}
a{color:inherit;text-decoration:none;border:1px solid #66543c;background:#191d22}
a:hover,a:focus{color:#ffe0a1;border-color:#ffe0a1}img{width:100%;aspect-ratio:43/18;display:block}span{display:block;padding:12px 20px}
</style><header>ELDERMERE &nbsp; / &nbsp; THE ACCURSED &nbsp; • &nbsp; $version</header>
<h1>$title</h1>Packaged Unreal Engine captures · 3440 × 1440 · Select a frame for the original PNG. Includes story spoilers and checkpoint retries.
$walk
$video
<h2>From Briarhaven to the settlement</h2>
<main>$($cards -join [Environment]::NewLine)</main></html>
"@ | Set-Content -LiteralPath (Join-Path $Output 'Review.html') -Encoding utf8
"Collected $($cards.Count) original captures in $Output"
