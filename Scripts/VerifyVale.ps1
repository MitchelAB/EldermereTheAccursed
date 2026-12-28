param([string]$Label='Valemere',[switch]$RangeOnly)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
if($RangeOnly){
    foreach($case in 'Action','Walk','Cast','Bond'){
        $name=$Label+$case
        ./Scripts/Smoke.ps1 -Valemere -Name $name -Width 1720 -Height 720 -Extra @("-${case}Check",'-benchmark','-fps=60','-benchmarkseconds=90')
        Select-String -Path "Saved/Logs/$name.log" -Pattern 'TRIAL PASS '|ForEach-Object Line
    }
    return
}
foreach($mode in 'Images','Native','TSR'){
    $name=$Label+$mode
    $scale=if($mode -eq 'TSR'){75}else{100}
    $flags=@('-ValeCheck')
    if($mode -eq 'Images'){$flags+=@("-ReviewDir=$PWD/Saved/Review",'-benchmark','-fps=35','-benchmarkseconds=100')}
    ./Scripts/Smoke.ps1 -Valemere -Name $name -Width 3440 -Height 1440 -Scale $scale -Extra $flags
    Select-String -Path "Saved/Logs/$name.log" -Pattern 'TRIAL PASS |TRIAL Vale perf'|ForEach-Object Line
}
