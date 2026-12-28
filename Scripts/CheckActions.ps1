param([switch]$ActionPatch,[string]$Label='Actions')
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
$tags=@('-benchmark','-benchmarkseconds=90','-fps=60')
foreach ($test in 'Action','Cast','Bond','Walk'){
    $job=$Label+$test
    $flags=@("-${test}Check")+$tags
    if($test -in 'Action','Bond'){$flags+="-ReviewDir=$PWD/Saved/Review"}
    if($test -eq 'Bond'){
        $folder="$PWD/Saved/Review/Reel-$Label"
        [IO.Directory]::CreateDirectory($folder)|Out-Null
        $flags=@('-BondCheck',"-ReelDir=$folder",'-benchmark','-benchmarkseconds=90','-fps=30')
        ./Scripts/Smoke.ps1 -ActionPatch:$ActionPatch -Name $job -Width 1280 -Height 536 -Extra $flags
    }else{
        ./Scripts/Smoke.ps1 -ActionPatch:$ActionPatch -Name $job -Width 1720 -Height 720 -Extra $flags
    }
    (Select-String -Path "Saved/Logs/$job.log" -Pattern 'TRIAL PASS ' | Select-Object -Last 1).Line
}
if($ActionPatch){Set-Content Saved/ActiveBuild.txt -Encoding ascii -Value 'ActionBuild'}
