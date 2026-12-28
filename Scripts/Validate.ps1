param([string]$Label='Windows',[switch]$SkipBench,[switch]$SkipReel)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
$capture=(Resolve-Path Saved/Review).Path
$fixed=@('-benchmark','-fps=60','-benchmarkseconds=90')
function Invoke-RangeRun([string]$suffix,[string[]]$flags,[int]$width=1720,[int]$height=720,[int]$scale=100){
    $job=$Label+$suffix
    ./Scripts/Smoke.ps1 -Name $job -Width $width -Height $height -Scale $scale -Extra $flags
    (Select-String -LiteralPath "Saved/Logs/$job.log" -Pattern 'TRIAL PASS'|Select-Object -Last 1).Line
}
Invoke-RangeRun 'Bonds' (@('-BondCheck',"-ReviewDir=$capture")+$fixed)
if(!$SkipBench){
    Invoke-RangeRun 'Native' @('-PerfCheck') 3440 1440 100
    Invoke-RangeRun 'TSR' @('-PerfCheck') 3440 1440 75
}
Invoke-RangeRun 'Traverse' (@('-WalkCheck',"-ReviewDir=$capture")+$fixed)
Invoke-RangeRun 'Cast' (@('-CastCheck')+$fixed)
Invoke-RangeRun 'Restart' (@('-CastCheck','-ReadKeys')+$fixed)
if(!$SkipReel){
    $folder="$capture/Reel-$Label"
    [IO.Directory]::CreateDirectory($folder)|Out-Null
    Invoke-RangeRun 'Reel' @('-BondCheck',"-ReelDir=$folder",'-benchmark','-fps=30','-benchmarkseconds=60') 1280 536
    $blender='C:/Program Files/Blender Foundation/Blender 5.3/blender.exe'
    if(Test-Path $blender){
        & $blender --background --factory-startup --python-exit-code 1 --python "$PWD/Scripts/Reel.py" -- $folder *> "Saved/Logs/$Label-Encode.log"
        if($LASTEXITCODE){throw 'See the Blender encode log'}
        Get-Item "$capture/Range.mp4"|Select-Object Name,Length
    }
}
